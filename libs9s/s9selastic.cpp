/*
 * Severalnines Tools
 * Copyright (C) 2016-present Severalnines AB
 *
 * This file is part of s9s-tools.
 *
 * s9s-tools is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * s9s-tools is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with s9s-tools. If not, see <http://www.gnu.org/licenses/>.
 */
#include "s9sbusinesslogic.h"
#include "s9soptions.h"
#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <unistd.h>
#include <openssl/asn1.h>

namespace
{
    struct Command
    {
            const char *flag;
            const char *rpc;
            const char *arguments;
    };

    const Command commands[] = {
        { "--list-users", "getElasticSecurityUsers", "[--name=USER]" },
        { "--list-roles", "getElasticSecurityRoles", "[--name=ROLE]" },
        { "--list-privileges",
          "getElasticSecurityCatalog",
          "[--name=PRIVILEGE]" },
        { "--create-user",
          "createElasticSecurityUser",
          "--name=USER --roles=LIST --password-stdin" },
        { "--delete-user", "deleteElasticSecurityUser", "--name=USER" },
        { "--reset-password",
          "resetElasticSecurityUserPassword",
          "--name=USER --password-stdin" },
        { "--change-roles",
          "changeElasticSecurityUserRoles",
          "--name=USER --roles=LIST --expected-roles=LIST" },
        { "--enable-user", "setElasticSecurityUserEnabled", "--name=USER" },
        { "--disable-user", "setElasticSecurityUserEnabled", "--name=USER" },
        { "--create-role",
          "createElasticSecurityRole",
          "--name=ROLE --index=PATTERNS:PRIVILEGES "
          "[--cluster-permissions=LIST]" },
        { "--update-role",
          "updateElasticSecurityRole",
          "--name=ROLE --revision=REV --index=PATTERNS:PRIVILEGES "
          "--cluster-permissions=LIST" },
        { "--delete-role", "deleteElasticSecurityRole", "--name=ROLE" }
    };

    void usage()
    {
        puts("s9s elastic ACTION --cluster-id=ID "
             "--controller=https://HOST:PORT\n"
             "  --controller-cert-sha256=HEX --user=CMON_USER --key-file=PATH "
             "[--json]\n"
             "Manage Elasticsearch and OpenSearch accounts or OpenSearch "
             "administrator certificates. Choose "
             "one action:");
        for (const auto &command : commands)
            printf("  %-19s %s\n", command.flag, command.arguments);
        puts("  --vendor=opensearch --admin-cert=enable|check|renew|remove\n"
             "    Use the explicit controller, pin, user, key and cluster ID "
             "above.\n"
             "    Cluster write access is required even for check.\n"
             "    enable and renew take --expire-days=N (7 to 3650, default "
             "3650).\n"
             "    Changes need --force to allow rolling restarts. Renewal and\n"
             "    removal restart every member. Use --wait to verify "
             "completion.\n"
             "    check infers acceptance from aggregate success and a stable\n"
             "    membership snapshot. A partial response can leave nodes "
             "unknown.\n"
             "    s9s elastic --vendor=opensearch --admin-cert=enable --force "
             "--wait \\\n"
             "      --cluster-id=ID --controller=https://HOST:PORT "
             "--user=USER \\\n"
             "      --key-file=PATH --controller-cert-sha256=HEX");
        puts("Lists are comma-separated. Use --roles= for none. Repeat --index "
             "for additional groups.\n"
             "Supply a single LF-terminated password via a pipe or redirected "
             "file. Never pass it in argv.\n"
             "Use a trusted SHA-256 leaf certificate fingerprint (64 hex "
             "digits) and an RSA key.\n"
             "Account and role writes require a direct CMON endpoint "
             "advertising "
             "verified_security_writes.\n"
             "Example action: --create-role --name=reader "
             "--index=orders-*:read\n"
             "Exit 7 means an unverified write. Inspect before retrying. See "
             "s9s-elastic(1).");
    }

    bool textValue(const std::string &s)
    {
        if (s.empty() || s.size() > 4096)
            return false;
        for (size_t pos = 0; pos < s.size();)
        {
            unsigned long codepoint;
            int           width = UTF8_getc(
                    reinterpret_cast<const unsigned char *>(s.data() + pos),
                    static_cast<int>(s.size() - pos),
                    &codepoint);
            if (width <= 0 || codepoint > 0x10ffff
                || (codepoint >= 0xd800 && codepoint <= 0xdfff))
                return false;
            pos += width;
        }
        return std::none_of(
                s.begin(),
                s.end(),
                [](unsigned char c) { return c < 32 || c == 127; });
    }

    int positiveId(const std::string &s)
    {
        if (s.empty() || s.size() > 10 || s[0] == '0'
            || s.find_first_not_of("0123456789") != std::string::npos)
            return 0;
        long long id = std::strtoll(s.c_str(), nullptr, 10);
        return id <= INT_MAX ? static_cast<int>(id) : 0;
    }

    bool parseList(const std::string &s, S9sVariantList &list)
    {
        if (s.empty())
            return true;
        std::set<std::string> seen;
        size_t                begin = 0;
        for (;;)
        {
            size_t end  = s.find(',', begin);
            auto   item = s.substr(begin, end - begin);
            if (!textValue(item) || item.front() == ' ' || item.back() == ' '
                || !seen.insert(item).second)
                return false;
            list.push_back(item);
            if (end == std::string::npos)
                return true;
            begin = end + 1;
        }
    }

    bool addGroup(const std::string &arg, S9sVariantList &groups)
    {
        S9sVariantList patterns, privileges;
        size_t         sep = arg.find(':');
        if (sep == std::string::npos || !parseList(arg.substr(0, sep), patterns)
            || !parseList(arg.substr(sep + 1), privileges) || patterns.empty()
            || privileges.empty())
            return false;
        S9sVariantMap group;
        group["patterns"]   = patterns;
        group["privileges"] = privileges;
        groups.push_back(group);
        return true;
    }

    const S9sVariant &field(const S9sVariantMap &map, const S9sString &key)
    {
        static const S9sVariant missing;
        auto                    found = map.find(key);
        return found == map.end() ? missing : found->second;
    }

    S9sString stringField(const S9sVariantMap &map, const char *key)
    {
        const auto &v = field(map, key);
        return v.isString() ? v.toString() : S9sString();
    }

    bool certificateOptions(
            std::map<std::string, std::string> &args, S9sVariantMap &options)
    {
        const auto action = args.at("--admin-cert");
        const bool check  = action == "check";
        if (args["--vendor"] != "opensearch"
            || (!check && action != "enable" && action != "renew"
                && action != "remove")
            || (check && (args.count("--force") || args.count("--wait"))))
            return false;
        if (args.count("--expire-days"))
        {
            int days = positiveId(args.at("--expire-days"));
            if (check || action == "remove" || days < 7 || days > 3650)
                return false;
            options["expire_days"] = days;
        }
        options["admin_cert"] = action;
        options["force"]      = bool(args.count("--force"));
        options["wait"]       = bool(args.count("--wait"));
        for (auto option : { "--admin-cert",
                             "--vendor",
                             "--expire-days",
                             "--force",
                             "--wait" })
            args.erase(option);
        return true;
    }
} // namespace

// Parse exact spellings here, without getopt abbreviations or inherited
// targets.
bool
S9sOptions::readElasticOptions(int argc, char *argv[])
{
    m_exitStatus   = BadOptions;
    m_errorMessage = "Invalid elastic options.";
    m_options.clear();
    if (argc == 3 && S9sString(argv[2]) == "--help")
    {
        m_options["elastic"] = S9sVariantMap();
        m_options["help"]    = true;
        m_exitStatus         = ExitOk;
        return true;
    }
    const Command                     *selected = nullptr;
    std::map<std::string, std::string> args;
    S9sVariantList                     groups;
    for (int i = 2; i < argc; i++)
    {
        std::string arg = argv[i];
        if (!textValue(arg))
            return false;
        auto end = arg.find('=');
        auto key = arg.substr(0, end);
        const bool flag = key == "--json" || key == "--password-stdin"
                || key == "--wait" || key == "--force";
        if (end == std::string::npos && !flag)
        {
            if (selected)
                return false;
            for (const auto &candidate : commands)
                if (arg == candidate.flag)
                    selected = &candidate;
            if (!selected)
                return false;
        }
        else if (key == "--index")
        {
            if (!addGroup(arg.substr(end + 1), groups))
                return false;
        }
        else if (
                (end == std::string::npos) != flag
                || !args.emplace(
                                key,
                                end == std::string::npos ? ""
                                                         : arg.substr(end + 1))
                            .second)
            return false;
    }
    const bool admin = args.count("--admin-cert");
    if (admin == bool(selected))
        return false;

    const auto &url   = args["--controller"];
    auto        colon = url.rfind(':');
    if (url.compare(0, 8, "https://") != 0 || colon <= 8)
        return false;
    auto      host = url.substr(8, colon - 8);
    int       port = positiveId(url.substr(colon + 1));
    int       id   = positiveId(args["--cluster-id"]);
    S9sString pin  = args["--controller-cert-sha256"];
    if (port < 1 || port > 65535 || host.size() > 253
        || host.find_first_not_of(
                   "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456"
                   "789.-_")
                != std::string::npos
        || !id || pin.size() != 64
        || pin.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos
        || !textValue(args["--user"]) || !textValue(args["--key-file"]))
        return false;

    S9sVariantMap request, options;
    if (admin && !certificateOptions(args, options))
        return false;
    std::string   action   = admin ? "" : selected->flag;
    bool          read     = action.find("--list-") == 0;
    bool          create   = action == "--create-user";
    bool          change   = action == "--change-roles";
    bool          edit     = action == "--update-role";
    bool          role     = edit || action == "--create-role";
    bool          password = create || action == "--reset-password";
    if (password != bool(args.count("--password-stdin"))
        || role != !groups.empty())
        return false;

    if (!admin)
        request["operation"] = selected->rpc;
    request["cluster_id"] = id;
    if (!admin && (!read || args.count("--name")))
    {
        if (!textValue(args["--name"]))
            return false;
        if (read)
            options["filter"] = args["--name"];
        else
            request["name"] = args["--name"];
        args.erase("--name");
    }
    if (create || change)
    {
        S9sVariantList roles, expected;
        if (!args.count("--roles") || !parseList(args["--roles"], roles))
            return false;
        request["roles"] = roles;
        args.erase("--roles");
        if (change)
        {
            if (!args.count("--expected-roles")
                || !parseList(args["--expected-roles"], expected))
                return false;
            request["expected_roles"] = expected;
            args.erase("--expected-roles");
        }
    }
    if (action == "--enable-user" || action == "--disable-user")
        request["enabled"] = action == "--enable-user";
    if (role)
    {
        if (edit)
        {
            if (!textValue(args["--revision"])
                || !args.count("--cluster-permissions"))
                return false;
            request["revision"] = args["--revision"];
            args.erase("--revision");
        }
        S9sVariantList cluster;
        if (!parseList(args["--cluster-permissions"], cluster))
            return false;
        request["cluster_permissions"] = cluster;
        request["index_permissions"]   = groups;
        args.erase("--cluster-permissions");
    }
    m_options["controller_protocol"] = "https";
    m_options["controller"]          = host;
    m_options["controller_port"]     = port;
    m_options["cluster_id"]          = id;
    m_options["private_key_file"]    = args["--key-file"];
    m_options["cmon_user"]           = args["--user"];
    m_options["print_json"]          = bool(args.count("--json"));
    for (auto name : { "--controller",
                       "--cluster-id",
                       "--controller-cert-sha256",
                       "--key-file",
                       "--user",
                       "--json",
                       "--password-stdin" })
        args.erase(name);
    if (!args.empty())
        return false;
    options["pin"]            = pin.toLower();
    options["request"]        = request;
    options["password_stdin"] = password;
    options["read"]           = read;
    m_options["elastic"]      = options;
    m_exitStatus              = ExitOk;
    m_errorMessage.clear();
    return true;
}

namespace
{
    using Code = S9sOptions::ExitCodes;
    using Map  = S9sVariantMap;
    using List = S9sVariantList;

    bool passwordLine(S9sString &password)
    {
        if (isatty(STDIN_FILENO))
            return false;
        for (;;)
        {
            int c = getchar();
            if (c == '\n')
                return textValue(password) && getchar() == EOF
                        && !ferror(stdin);
            if (c < 32 || c == 127 || password.size() >= 4096)
                return false;
            password.push_back(static_cast<char>(c));
        }
    }

    bool stringList(const S9sVariant &v)
    {
        if (!v.isVariantList())
            return false;
        for (const auto &entry : v.toVariantList())
            if (!entry.isString() || !textValue(entry.toString()))
                return false;
        return true;
    }

    using Names            = std::set<S9sString>;
    using PermissionGroups = std::set<std::pair<Names, Names>>;

    Names namesIn(const S9sVariant &list)
    {
        Names names;
        for (const auto &entry : list.toVariantList())
            names.insert(entry.toString());
        return names;
    }

    bool sameStrings(const S9sVariant &a, const S9sVariant &b)
    {
        return stringList(a) && stringList(b) && namesIn(a) == namesIn(b);
    }

    // CMON ignores order and repetition, but preserves which privileges
    // belong to which set of index patterns.
    PermissionGroups groupsIn(const Map &role)
    {
        PermissionGroups groups;
        for (const auto &item : role.at("index_permissions").toVariantList())
        {
            const auto &group = item.toVariantMap();
            groups.emplace(
                    namesIn(group.at("patterns")),
                    namesIn(group.at("privileges")));
        }
        return groups;
    }

    bool validRole(const Map &role, bool editable)
    {
        if (!stringList(field(role, "cluster_permissions"))
            || !field(role, "index_permissions").isVariantList())
            return false;
        for (const auto &item : role.at("index_permissions").toVariantList())
        {
            if (!item.isVariantMap())
                return false;
            const auto &group = item.toVariantMap();
            const auto &restricted
                    = field(group, "has_field_or_document_security");
            if (!stringList(field(group, "patterns"))
                || !stringList(field(group, "privileges"))
                || !restricted.isBoolean()
                || (editable && restricted.toBoolean()))
                return false;
            if (group.contains("allow_restricted_indices")
                && (!group.at("allow_restricted_indices").isBoolean()
                    || (editable
                        && group.at("allow_restricted_indices").toBoolean())))
                return false;
        }
        return !editable
                || (field(role, "is_built_in") == false
                    && !role.contains("write_protection")
                    && !role.contains("update_protection"));
    }

    bool roleMatches(const Map &role, const Map &request)
    {
        if (!validRole(role, true)
            || !sameStrings(
                    role.at("cluster_permissions"),
                    request.at("cluster_permissions")))
            return false;
        return groupsIn(role) == groupsIn(request);
    }

    bool validSources(const Map &record, bool users, bool openSearch);

    bool confirmed(const Map &request, const Map &reply)
    {
        auto op = stringField(request, "operation");
        if (op == "deleteElasticSecurityUser")
            return field(reply, "user_deleted") == true;
        if (op == "deleteElasticSecurityRole")
            return field(reply, "role_deleted") == true;
        if (op == "resetElasticSecurityUserPassword")
            return field(reply, "password_changed") == true;
        if (op == "setElasticSecurityUserEnabled")
            return stringField(reply, "vendor") == "elasticsearch"
                    && field(reply, "user_enabled") == request.at("enabled");

        bool        user   = request.contains("roles");
        const auto &record = field(reply, user ? "user" : "role");
        if (!record.isVariantMap()
            || stringField(record.toVariantMap(), "name")
                    != stringField(request, "name"))
            return false;
        if (user)
        {
            const auto &account = record.toVariantMap();
            return sameStrings(field(account, "roles"), request.at("roles"))
                    && (!account.contains("role_grants")
                        || validSources(
                                account,
                                true,
                                stringField(reply, "vendor") == "opensearch"));
        }
        return roleMatches(record.toVariantMap(), request);
    }

    bool vendorKnown(const Map &reply)
    {
        auto vendor = stringField(reply, "vendor");
        return vendor == "elasticsearch" || vendor == "opensearch";
    }

    // Mutation output is constructed from constants and typed effect flags.
    // Never echo engine messages, request objects, or user-controlled values.
    Code writeResult(const Map &request, const Map &reply, Map &result)
    {
        auto status    = stringField(reply, "request_status");
        auto refusal   = stringField(reply, "refusal");
        bool ambiguous = false;
        for (auto key : { "user_replaced", "role_replaced", "role_recreated" })
            if (reply.contains(key) && !(reply.at(key) == false))
                ambiguous = true;
        for (auto key : { "user_replaced",
                          "role_replaced",
                          "role_recreated",
                          "user_deleted",
                          "role_deleted",
                          "user_enabled",
                          "password_changed",
                          "empty_mapping_kept" })
            if (field(reply, key).isBoolean())
                result[key] = reply.at(key);
        for (auto key : { "api_keys_invalidated", "api_keys_already_invalid" })
            if (field(reply, key).isInt() && reply.at(key).toInt() >= 0)
                result[key] = reply.at(key);
        for (auto known : { "Ok",
                            "TryAgain",
                            "AccessDenied",
                            "InvalidRequest",
                            "ObjectNotFound",
                            "ClusterNotFound",
                            "UnknownError",
                            "AuthRequired" })
            if (status == known)
                result["request_status"] = known;
        for (auto reason : { "write_in_progress",
                             "changed",
                             "role_in_use",
                             "name_exists",
                             "value_not_exact" })
            if (refusal == reason)
                result["refusal"] = reason;
        // A success marker for another operation contradicts the reply.
        for (auto key : { "user_deleted",
                          "role_deleted",
                          "user_enabled",
                          "password_changed" })
        {
            if (!reply.contains(key))
                continue;
            auto op = stringField(request, "operation");
            if ((S9sString(key) == "user_deleted"
                 && op != "deleteElasticSecurityUser")
                || (S9sString(key) == "role_deleted"
                    && op != "deleteElasticSecurityRole")
                || (S9sString(key) == "user_enabled"
                    && op != "setElasticSecurityUserEnabled")
                || (S9sString(key) == "password_changed"
                    && op != "resetElasticSecurityUserPassword"))
                ambiguous = true;
        }
        if (!ambiguous && status == "Ok" && !reply.contains("refusal")
            && vendorKnown(reply) && confirmed(request, reply))
            return S9sOptions::ExitOk;
        if (ambiguous || field(reply, "password_changed") == true
            || field(reply, "user_deleted") == true
            || field(reply, "role_deleted") == true
            || reply.contains("user_enabled")
            || field(result, "api_keys_invalidated").toInt() > 0)
            return S9sOptions::UnverifiedWrite;
        if (status == "AccessDenied" || status == "AuthRequired")
            return S9sOptions::AccessDenied;
        if (status == "ObjectNotFound" || status == "ClusterNotFound")
            return S9sOptions::NotFound;
        if (status == "InvalidRequest"
            || (status == "TryAgain" && result.contains("refusal")))
            return S9sOptions::Failed;
        return S9sOptions::UnverifiedWrite;
    }

    // Project each response object before rendering it. Unknown fields can be
    // credentials, and even a familiar field may contain an unexpected object.
    enum class Shape
    {
        User,
        Role,
        Grant,
        Source,
        Mapping,
        Group,
        Capabilities,
        RoleWrites
    };

    Map project(const Map &input, Shape shape, bool &complete)
    {
        Map  result;
        auto copy = [&](std::initializer_list<const char *> keys,
                        bool (*valid)(const S9sVariant &))
        {
            for (auto key : keys)
            {
                if (!input.contains(key))
                    continue;
                if (valid(input.at(key)))
                    result[key] = input.at(key);
                else
                    complete = false;
            }
        };
        auto objects = [&](const char *key, Shape child)
        {
            const auto &values = field(input, key);
            if (!values.isVariantList())
            {
                complete = false;
                return;
            }
            List clean;
            for (const auto &entry : values.toVariantList())
            {
                if (!entry.isVariantMap())
                    complete = false;
                else
                    clean.push_back(
                            project(entry.toVariantMap(), child, complete));
            }
            result[key] = clean;
        };
        auto text = [](const S9sVariant &v) { return v.isString(); };
        auto flag = [](const S9sVariant &v) { return v.isBoolean(); };
        switch (shape)
        {
        case Shape::User:
            copy({ "name",
                   "description",
                   "write_protection",
                   "full_name",
                   "email" },
                 text);
            copy({ "enabled",
                   "is_built_in",
                   "is_clustercontrol_account",
                   "is_bootstrap_admin" },
                 flag);
            copy({ "roles", "backend_roles" }, stringList);
            objects("role_grants", Shape::Grant);
            break;
        case Shape::Role:
            copy({ "name",
                   "description",
                   "write_protection",
                   "update_protection",
                   "update_protection_message" },
                 text);
            // Revision is optional on reads. A missing or invalid value always
            // blocks editing.
            if (textValue(stringField(input, "revision")))
                result["revision"] = input.at("revision");
            copy({ "is_built_in",
                   "grants_security_admin",
                   "has_sections_not_shown" },
                 flag);
            copy({ "cluster_permissions", "sections_not_shown" }, stringList);
            objects("index_permissions", Shape::Group);
            objects("mapped_by", Shape::Mapping);
            break;
        case Shape::Grant:
            copy({ "role" }, text);
            objects("sources", Shape::Source);
            break;
        case Shape::Source:
            copy({ "type", "mapping", "matched_by", "matched_value" }, text);
            break;
        case Shape::Mapping:
            copy({ "mapping", "rule" }, text);
            copy({ "enabled", "is_built_in" }, flag);
            copy({ "users", "backend_roles", "and_backend_roles", "hosts" },
                 stringList);
            break;
        case Shape::Group:
            copy({ "patterns", "privileges" }, stringList);
            copy({ "allow_restricted_indices",
                   "has_field_or_document_security" },
                 flag);
            break;
        case Shape::Capabilities:
            copy({ "http_encrypted",
                   "verified_security_writes",
                   "password_writes",
                   "password_reset",
                   "api_key_invalidation",
                   "user_enable_disable" },
                 flag);
            if (input.contains("role_writes"))
            {
                const auto &writes = input.at("role_writes");
                if (!writes.isVariantMap())
                    complete = false;
                else
                    result["role_writes"] = project(
                            writes.toVariantMap(),
                            Shape::RoleWrites,
                            complete);
            }
            break;
        case Shape::RoleWrites:
            copy({ "create", "update", "delete" }, flag);
            break;
        }
        return result;
    }

    bool validMapping(const Map &entry, bool openSearch)
    {
        if (!field(entry, "enabled").isBoolean()
            || !field(entry, "is_built_in").isBoolean()
            || !field(entry, "rule").isString())
            return false;
        // CMON emits all four holder lists and a rule for both engines.
        // OpenSearch mappings cannot be disabled and have no rule text.
        for (auto key :
             { "users", "backend_roles", "and_backend_roles", "hosts" })
            if (!stringList(field(entry, key))
                || (!openSearch && !entry.at(key).toVariantList().empty()))
                return false;
        const auto rule    = entry.at("rule").toString();
        const bool enabled = entry.at("enabled").toBoolean();
        if (openSearch)
            return enabled && rule.empty();
        return !enabled
                || rule.find_first_not_of(" \t\r\n\v\f") != std::string::npos;
    }

    bool validSources(const Map &record, bool users, bool openSearch)
    {
        const auto &entries
                = field(record, users ? "role_grants" : "mapped_by");
        if (!entries.isVariantList())
            return false;
        List                direct;
        std::set<S9sString> seen;
        for (const auto &item : entries.toVariantList())
        {
            if (!item.isVariantMap())
                return false;
            const auto &entry = item.toVariantMap();
            auto        label = stringField(entry, users ? "role" : "mapping");
            if (!textValue(label) || !seen.insert(label).second)
                return false;
            if (!users && !validMapping(entry, openSearch))
                return false;
            if (users)
            {
                const auto &sources = field(entry, "sources");
                if (!sources.isVariantList() || sources.toVariantList().empty())
                    return false;
                for (const auto &source : sources.toVariantList())
                {
                    auto type = stringField(source.toVariantMap(), "type");
                    if (type == "direct")
                        direct.push_back(label);
                    else if (
                            type != "mapping"
                            || stringField(source.toVariantMap(), "mapping")
                                       .empty())
                        return false;
                }
            }
        }
        return !users || sameStrings(direct, field(record, "roles"));
    }

    Code inventory(
            const Map       &reply,
            const S9sString &op,
            Map             &result,
            const S9sString &filter)
    {
        auto status = stringField(reply, "request_status");
        if (status != "Ok")
        {
            if (status == "AccessDenied" || status == "AuthRequired")
                return S9sOptions::AccessDenied;
            if (status == "ObjectNotFound" || status == "ClusterNotFound")
            {
                result["request_status"] = status;
                return S9sOptions::NotFound;
            }
            return S9sOptions::Failed;
        }
        auto vendor   = stringField(reply, "vendor");
        bool complete = vendorKnown(reply)
                && stringField(reply, "security_state") == "enabled";
        if (vendorKnown(reply))
            result["vendor"] = vendor;
        for (const auto key : { "security_state", "role_mappings_state" })
        {
            if (!reply.contains(key))
                continue;
            auto value = stringField(reply, key);
            for (const auto known : { "enabled",
                                      "disabled",
                                      "not_applicable",
                                      "unreachable",
                                      "not_read",
                                      "refused",
                                      "unknown",
                                      "rejected_credentials" })
                if (value == known)
                    result[key] = known;
        }
        if (reply.contains("capabilities"))
        {
            const auto &caps = reply.at("capabilities");
            if (!caps.isVariantMap())
                complete = false;
            else
                result["capabilities"] = project(
                        caps.toVariantMap(),
                        Shape::Capabilities,
                        complete);
        }
        if (vendor == "opensearch")
            result["visibility"]
                    = "Hidden entries are omitted. Mapped grants show resolved "
                      "sources under default mapping rules only.";
        bool found = false;
        if (op == "getElasticSecurityCatalog")
        {
            for (auto key : { "index_permissions", "cluster_permissions" })
            {
                List visible;
                if (!stringList(field(reply, key)))
                    complete = false;
                else
                    for (const auto &entry : reply.at(key).toVariantList())
                        if (filter.empty() || entry.toString() == filter)
                        {
                            visible.push_back(entry);
                            found = true;
                        }
                result[key] = visible;
            }
        }
        else
        {
            bool        users    = op == "getElasticSecurityUsers";
            const char *key      = users ? "users" : "roles";
            auto        mappings = stringField(reply, "role_mappings_state");
            if (mappings != "enabled"
                && !(users && vendor == "elasticsearch"
                     && mappings == "not_applicable"))
                complete = false;
            if (!users)
            {
                const auto &templates
                        = field(reply, "role_mappings_with_role_templates");
                if (!stringList(templates))
                    complete = false;
                else
                {
                    result["role_mappings_with_role_templates"] = templates;
                    if (!templates.toVariantList().empty())
                        result["template_warning"]
                                = "Role-template holders cannot be resolved.";
                }
            }
            List                visible;
            std::set<S9sString> names;
            if (!field(reply, key).isVariantList())
                complete = false;
            else
            {
                const auto &entries = reply.at(key).toVariantList();
                if (!field(reply, "total").isInt()
                    || reply.at("total").toInt()
                            != static_cast<int>(entries.size()))
                    complete = false;
                for (const auto &item : entries)
                {
                    if (!item.isVariantMap())
                    {
                        complete = false;
                        continue;
                    }
                    const auto &record = item.toVariantMap();
                    auto        name   = stringField(record, "name");
                    if (!textValue(name))
                    {
                        complete = false;
                        continue;
                    }
                    if (!names.insert(name).second
                        || !validSources(record, users, vendor == "opensearch")
                        || !(users ? stringList(field(record, "roles"))
                                   : validRole(record, false)))
                        complete = false;
                    // Filtering changes visibility, not the completeness
                    // guarantees that justify a definitive name miss.
                    auto projected = project(
                            record,
                            users ? Shape::User : Shape::Role,
                            complete);
                    if (filter.empty() || name == filter)
                    {
                        visible.push_back(projected);
                        found = true;
                    }
                }
            }
            result[key]     = visible;
            result["total"] = static_cast<int>(visible.size());
        }
        result["incomplete"] = !complete;
        if (!complete)
            return S9sOptions::IncompleteInventory;
        return !filter.empty() && !found ? S9sOptions::NotFound
                                         : S9sOptions::ExitOk;
    }

    Code preflight(S9sRpcClient &client, const Map &request, Map &result)
    {
        Map query, selection;
        query["cluster_id"]    = request.at("cluster_id");
        const auto  operation  = stringField(request, "operation");
        const bool  edit       = operation == "updateElasticSecurityRole";
        const bool  createRole = operation == "createElasticSecurityRole";
        const bool  createUser = operation == "createElasticSecurityUser";
        const char *probe      = "getElasticSecurityCatalog";
        if (createUser)
            probe = "getElasticSecurityUsers";
        else if (createRole || edit)
            probe = "getElasticSecurityRoles";
        query["operation"] = probe;
        if (!client.elasticRequest(query))
            return S9sOptions::ConnectionError;

        // Never infer support from a version, another cluster, or a prior
        // login. An unqualified controller can apply a write before we see its
        // reply.
        const auto &reply        = client.reply();
        const auto &capabilities = field(reply, "capabilities");
        const auto &verified
                = field(capabilities.toVariantMap(),
                        "verified_security_writes");
        if (stringField(reply, "request_status") == "Ok"
            && (!verified.isBoolean() || !verified.toBoolean()))
        {
            result["refusal"] = "verified_writes_required";
            return S9sOptions::Failed;
        }
        auto code = inventory(
                reply,
                probe,
                selection,
                edit ? stringField(request, "name") : S9sString());
        if (code != S9sOptions::ExitOk)
        {
            if (selection.contains("request_status"))
                result["request_status"] = selection.at("request_status");
            return code;
        }
        if (createUser || createRole)
        {
            // A named lookup can return an ambiguous 404. Corroborate
            // absence in the complete visible inventory before any upsert.
            // A concurrent creator can still race this check.
            const auto &entries = selection.at(createUser ? "users" : "roles")
                                          .toVariantList();
            const auto  name    = stringField(request, "name");
            for (const auto &entry : entries)
            {
                if (stringField(entry.toVariantMap(), "name") == name)
                {
                    result["refusal"] = "name_exists";
                    return S9sOptions::Failed;
                }
            }
        }
        if (!edit)
            return S9sOptions::ExitOk;
        const auto &role
                = selection.at("roles").toVariantList().front().toVariantMap();
        if (!validRole(role, true))
        {
            result["refusal"] = "protected_or_restricted";
            return S9sOptions::AccessDenied;
        }
        if (stringField(role, "revision") != stringField(request, "revision"))
        {
            result["refusal"] = "changed";
            return S9sOptions::Failed;
        }
        return S9sOptions::ExitOk;
    }

    // Controller diagnostics can embed remote URLs and credentials. Recognize
    // common refusals but never forward free-form messages or job logs.
    const char *restartGuidance(const S9sString &detail)
    {
        if (detail.contains(
                    "Changing administrator access requires a restart of every "
                    "node."))
        {
            if (detail.contains("No node was changed.")
                && detail.contains("run the job with force"))
                return "Changing administrator access requires a restart of "
                       "every node. "
                       "No node was changed. To allow this, run the job with "
                       "force.";
            return "Changing administrator access requires a restart of every "
                   "node.";
        }
        if (detail.contains("restarts the nodes")
            && detail.contains("No node was changed.")
            && detail.contains("run the job with force"))
            return "Enabling the administrator certificate requires a rolling "
                   "restart. "
                   "No node was changed. Run the job with --force to allow it.";
        return nullptr;
    }

    const char *checkGuidance(const Map &reply)
    {
        auto detail = stringField(reply, "error_string").toLower();
        if (detail.contains("no administrator certificate for this cluster"))
            return "No administrator certificate for this cluster. Use "
                   "--admin-cert=enable with --force.";
        // A server certificate can also expire during the TLS handshake.
        // Only the controller's administrator identity warrants renewal.
        if (detail.startsWith(
                    "the administrator certificate in cmon's "
                    "certificate store expired on "))
            return "Certificate expired. Use --admin-cert=renew with --force.";
        if (detail.startsWith(
                    "the administrator certificate in cmon's "
                    "certificate store is not yet valid"))
            return "The administrator certificate is not yet valid.";
        if (detail.contains("private key is missing or mismatched"))
            return "The administrator private key is missing or mismatched.";
        if (detail.contains("not supported")
            || detail.contains("unknown operation"))
            return "This controller does not support the administrator "
                   "certificate check.";
        return "The controller refused the administrator certificate check.";
    }

    Code certificateReply(const Map &reply, Map &result)
    {
        const auto status = stringField(reply, "request_status");
        if (status == "Ok")
            return S9sOptions::ExitOk;
        if (status == "AccessDenied" || status == "AuthRequired")
            return S9sOptions::AccessDenied;
        if (status == "ObjectNotFound" || status == "ClusterNotFound")
            return S9sOptions::NotFound;
        result["message"]
                = "The controller refused the request. Check support for "
                  "administrator certificates.";
        return S9sOptions::Failed;
    }

    using Members = std::map<S9sString, int>;

    Code registeredCluster(
            S9sRpcClient &client, int id, Map &result, Members *members)
    {
        Map request;
        request["operation"]  = "getClusterInfo";
        request["cluster_id"] = id;
        request["with_hosts"] = members != nullptr;
        request["refresh_now"] = true;
        if (!client.elasticRequest(request))
            return S9sOptions::ConnectionError;
        auto code = certificateReply(client.reply(), result);
        if (code != S9sOptions::ExitOk)
            return code;

        const auto &cluster = field(client.reply(), "cluster").toVariantMap();
        const auto  vendor  = stringField(cluster, "vendor");
        if (!field(cluster, "cluster_id").isInt()
            || field(cluster, "cluster_id").toInt() != id
            || stringField(cluster, "cluster_type").toUpper() != "ELASTIC"
            || (vendor != "elasticsearch" && vendor != "opensearch"))
            return S9sOptions::IncompleteInventory;
        if (vendor != "opensearch")
        {
            result["message"]
                    = "Administrator certificates are for OpenSearch only.";
            return S9sOptions::Failed;
        }
        if (!members)
            return S9sOptions::ExitOk;
        std::set<int> ids;
        for (const auto &item : field(cluster, "hosts").toVariantList())
        {
            const auto &host = item.toVariantMap();
            const auto  type = stringField(host, "class_name");
            if (type.empty())
                return S9sOptions::IncompleteInventory;
            if (type != "CmonElasticHost")
                continue;
            auto name = stringField(host, "hostname");
            const auto &value  = field(host, "hostId");
            int         hostId = value.isInt()
                    ? value.toInt()
                    : positiveId(stringField(host, "hostId"));
            if (!textValue(name) || hostId <= 0 || !ids.insert(hostId).second
                || !members->emplace(name, hostId).second)
                return S9sOptions::IncompleteInventory;
        }
        return members->empty() ? S9sOptions::IncompleteInventory
                                : S9sOptions::ExitOk;
    }

    Code checkCertificate(
            S9sRpcClient &client, int id, Map &result, const Members &before)
    {
        Map request;
        request["operation"]  = "checkAdminCertificateAccepted";
        request["cluster_id"] = id;
        if (!client.elasticRequest(request))
            return S9sOptions::ConnectionError;
        // The next request replaces the client's reply.
        const Map  reply  = client.reply();
        const auto status = stringField(reply, "request_status");
        if (status != "Ok" && status != "InvalidRequest")
            return certificateReply(reply, result);
        if (status == "InvalidRequest")
            result["message"] = checkGuidance(reply);
        Members after;
        Map     inventoryError;
        auto    code = registeredCluster(client, id, inventoryError, &after);
        if (code != S9sOptions::ExitOk || before != after)
        {
            result["inventory_error"]
                    = before != after && code == S9sOptions::ExitOk
                    ? "Cluster membership changed during the check."
                    : "Could not confirm cluster membership after the check.";
            return code == S9sOptions::ExitOk ? S9sOptions::IncompleteInventory
                                              : code;
        }

        // The RPC returns an aggregate OK, or lists exceptions. A TLS error
        // can clear the refusal list, so never infer success by subtraction.
        const bool                        ok = status == "Ok";
        std::map<S9sString, const char *> exceptions;
        for (auto key :
             { "nodes_not_accepting_admin_certificate", "unreachable_nodes" })
        {
            if (!reply.contains(key))
                continue;
            const auto &names = reply.at(key);
            if (!stringList(names))
                return S9sOptions::IncompleteInventory;
            const char *state = S9sString(key) == "unreachable_nodes"
                    ? "unreachable"
                    : "refusing";
            for (const auto &item : names.toVariantList())
            {
                auto name = item.toString();
                if (ok || !before.count(name)
                    || !exceptions.emplace(name, state).second)
                    return S9sOptions::IncompleteInventory;
            }
        }
        if (ok
            && (reply.contains("required_job_command")
                || !stringField(reply, "error_string").empty()))
            return S9sOptions::IncompleteInventory;
        List nodes;
        for (const auto &member : before)
        {
            const auto &name = member.first;
            Map node;
            node["hostname"] = name;
            auto it          = exceptions.find(name);
            node["status"]   = ok            ? "accepted"
                    : it == exceptions.end() ? "unknown"
                                             : it->second;
            nodes.push_back(node);
        }
        result["nodes"] = nodes;
        return ok ? S9sOptions::ExitOk : S9sOptions::Failed;
    }

    int certificateJobId(const Map &job, int id)
    {
        if (!field(job, "cluster_id").isInt()
            || field(job, "cluster_id").toInt() != id
            || !field(job, "job_id").isInt())
            return 0;
        return field(job, "job_id").toInt();
    }

    // CMON can close a failed job with only "Job failed." as status_text.
    // Recover the restart refusal from that job without dumping its full log.
    void restartRefusal(S9sRpcClient &client, int id, int jobId, Map &result)
    {
        Map query;
        query["operation"]  = "getJobLog";
        query["cluster_id"] = id;
        query["job_id"]     = jobId;
        query["limit"]      = 20;
        query["log_level"]  = "FAILED";
        if (!client.elasticRequest(query))
            return;
        const auto &reply = client.reply();
        if (stringField(reply, "request_status") != "Ok"
            || certificateJobId(field(reply, "job").toVariantMap(), id)
                    != jobId)
            return;
        for (const auto &item : field(reply, "messages").toVariantList())
        {
            const auto &entry   = item.toVariantMap();
            auto message = restartGuidance(stringField(entry, "message_text"));
            if (field(entry, "job_id").isInt()
                && field(entry, "job_id").toInt() == jobId && message)
            {
                result["message"] = message;
                return;
            }
        }
    }

    Code
    waitCertificateJob(S9sRpcClient &client, int id, int jobId, Map &result)
    {
        Map poll;
        poll["operation"]  = "getJobInstance";
        poll["cluster_id"] = id;
        poll["job_id"]     = jobId;
        const Names active = { "DEFINED",  "DEQUEUED", "SCHEDULED",  "RUNNING",
                               "RUNNING2", "RUNNING3", "RUNNING_EXT" };
        // Bound polling. The job can outlive this process. A failed poll
        // cannot establish failure of a job already accepted by CMON.
        for (int attempt = 0; attempt < 3600; ++attempt)
        {
            if (attempt)
                sleep(2);
            if (!client.elasticRequest(poll))
                return S9sOptions::UnverifiedWrite;
            const auto &reply = client.reply();
            const auto &job   = field(reply, "job").toVariantMap();
            if (stringField(reply, "request_status") != "Ok"
                || certificateJobId(job, id) != jobId)
            {
                if (certificateReply(reply, result) == S9sOptions::AccessDenied)
                    result["message"]
                            = "Access denied while waiting. Check this job "
                              "before retrying.";
                return S9sOptions::UnverifiedWrite;
            }
            auto status = stringField(job, "status");
            if (active.count(status))
                continue;
            if (status != "FINISHED" && status != "FAILED"
                && status != "ABORTED")
                return S9sOptions::UnverifiedWrite;
            result["status"] = status;
            if (status == "FINISHED")
                return S9sOptions::ExitOk;
            const auto guidance
                    = restartGuidance(stringField(job, "status_text"));
            result["message"] = guidance
                    ? guidance
                    : "Certificate job did not finish successfully. Inspect "
                      "the job on this controller.";
            return S9sOptions::JobFailed;
        }
        return S9sOptions::UnverifiedWrite;
    }

    Code
    adminCertificate(S9sRpcClient &client, int id, const Map &args, Map &result)
    {
        auto       action = stringField(args, "admin_cert");
        Members    members;
        const bool check = action == "check";
        auto       code  = registeredCluster(
                client,
                id,
                result,
                check ? &members : nullptr);
        if (code != S9sOptions::ExitOk)
            return code;
        if (check)
            return checkCertificate(client, id, result, members);

        Map data, spec, job, request;
        data["force"] = args.at("force");
        if (args.contains("expire_days"))
            data["expire_days"] = args.at("expire_days");
        if (action == "enable")
            spec["command"] = "enable_admin_certificate";
        else if (action == "renew")
            spec["command"] = "renew_admin_certificate";
        else if (action == "remove")
            spec["command"] = "remove_admin_certificate";
        else
            return S9sOptions::BadOptions;
        spec["job_data"]     = data;
        job["class_name"]    = "CmonJobInstance";
        job["job_spec"]      = spec;
        job["title"]         = action + " OpenSearch administrator certificate";
        request["class_name"] = "CmonRpcRequest";
        request["operation"]  = "createJobInstance";
        request["cluster_id"] = id;
        request["job"]        = job;
        bool started          = false;
        if (!client.elasticRequest(request, &started))
            return started ? S9sOptions::UnverifiedWrite
                           : S9sOptions::ConnectionError;
        const auto &reply  = client.reply();
        auto        status = stringField(reply, "request_status");
        if (status == "InvalidRequest" || status == "AccessDenied"
            || status == "AuthRequired" || status == "ObjectNotFound"
            || status == "ClusterNotFound")
            return certificateReply(reply, result);
        int jobId = certificateJobId(field(reply, "job").toVariantMap(), id);
        if (status != "Ok" || jobId <= 0)
            return S9sOptions::UnverifiedWrite;
        result["job_id"] = jobId;
        if (args.at("wait").toBoolean())
        {
            fprintf(stderr,
                    "Waiting for job %d on https://%s:%d\n",
                    jobId,
                    STR(client.hostName()),
                    client.port());
            auto code = waitCertificateJob(client, id, jobId, result);
            if (code == S9sOptions::JobFailed && !args.at("force").toBoolean()
                && stringField(result, "status") == "FAILED"
                && !stringField(result, "message").contains("restart"))
                restartRefusal(client, id, jobId, result);
            return code;
        }
        S9sString message;
        message.sprintf(
                "Submitted job %d to https://%s:%d. Verify the serving "
                "controller and use credentials scoped to that controller "
                "to inspect this job.",
                jobId,
                STR(client.hostName()),
                client.port());
        result["status"]  = "SUBMITTED";
        result["message"] = message;
        return S9sOptions::ExitOk;
    }

    Code runElastic(S9sOptions &options, Map &result)
    {
        const auto &args    = options.elasticOptions();
        Map         request = args.at("request").toVariantMap();
        bool        read    = args.at("read").toBoolean();
        if (args.at("password_stdin").toBoolean())
        {
            S9sString password;
            if (!passwordLine(password))
                return S9sOptions::BadOptions;
            request["password"] = password;
        }
        S9sRpcClient client(
                options.controllerHostName(),
                options.controllerPort(),
                "",
                true);
        if (!client.authenticateElastic(stringField(args, "pin")))
        {
            if (client.errorString() == "Cannot load private key")
                result["refusal"] = "invalid_private_key";
            return S9sOptions::AccessDenied;
        }
        if (args.contains("admin_cert"))
            return adminCertificate(
                    client,
                    request.at("cluster_id").toInt(),
                    args,
                    result);
        auto op = stringField(request, "operation");
        if (!read)
        {
            auto code = preflight(client, request, result);
            if (code != S9sOptions::ExitOk)
                return code;
        }
        bool started = false;
        if (!client.elasticRequest(request, &started))
            return read || !started ? S9sOptions::ConnectionError
                                    : S9sOptions::UnverifiedWrite;
        if (read)
            return inventory(
                    client.reply(),
                    op,
                    result,
                    stringField(args, "filter"));
        auto code = writeResult(request, client.reply(), result);
        // A lost acknowledgement cannot establish that a user or role
        // still exists, even if the controller supplied a default false.
        if (code == S9sOptions::UnverifiedWrite)
            for (auto key : { "user_deleted", "role_deleted" })
                if (field(result, key) == false)
                    result.erase(key);
        return code;
    }

    // The legacy JSON formatters escape quotes, backslashes, CR, LF and
    // tab inside strings. Escape remaining controls here for both display
    // modes. Leave the formatter's structural line breaks intact.
    S9sString safeJson(const S9sString &json)
    {
        S9sString safe;
        safe.reserve(json.size());
        for (unsigned char c : json)
        {
            if (c == '\b')
                safe += "\\b";
            else if (c == '\f')
                safe += "\\f";
            else if ((c < 32 && c != '\n') || c == 127)
                safe.aprintf("\\u%04x", static_cast<unsigned>(c));
            else
                safe.push_back(static_cast<char>(c));
        }
        return safe;
    }

    const char *outcome(Code code)
    {
        switch (code)
        {
        case S9sOptions::ExitOk:
            return "ok";
        case S9sOptions::JobFailed:
            return "job failed";
        case S9sOptions::NotFound:
            return "not found in visible inventory";
        case S9sOptions::AccessDenied:
            return "controller pin, login or access check failed";
        case S9sOptions::ConnectionError:
            return "controller communication failed";
        case S9sOptions::UnverifiedWrite:
            return "unverified write; inspect before retrying";
        case S9sOptions::IncompleteInventory:
            return "incomplete inventory";
        case S9sOptions::BadOptions:
            return "invalid password input";
        default:
            return "request refused";
        }
    }
} // namespace

void
S9sBusinessLogic::executeElastic()
{
    auto options = S9sOptions::instance();
    if (options->isHelpRequested())
    {
        usage();
        return;
    }
    S9sVariantMap result;
    Code          code = runElastic(*options, result);
    options->setExitStatus(code);
    if (options->isJsonRequested())
    {
        result["outcome"]   = outcome(code);
        result["exit_code"] = static_cast<int>(code);
        puts(STR(safeJson(result.toString())));
        return;
    }
    printf("Elastic security: %s\n", outcome(code));
    for (const auto &entry : result)
    {
        auto label = entry.first;
        if (label == "nodes")
        {
            for (const auto &item : entry.second.toVariantList())
            {
                const auto &node = item.toVariantMap();
                printf("%s: %s\n",
                       STR(stringField(node, "hostname")),
                       STR(stringField(node, "status")));
            }
        }
        else if (label == "users" || label == "roles")
        {
            for (const auto &item : entry.second.toVariantList())
            {
                const auto &record = item.toVariantMap();
                printf("\n%s\n", STR(stringField(record, "name")));
                for (const auto &attribute : record)
                    if (attribute.first != "name")
                        printf("  %s: %s\n",
                               attribute.first == "roles"
                                       ? "direct roles"
                                       : STR(attribute.first),
                               STR(safeJson(attribute.second.toJsonString(
                                       0,
                                       S9sFormatNormal))));
            }
        }
        else
            printf("%s: %s\n",
                   STR(label),
                   STR(safeJson(
                           entry.second.toJsonString(0, S9sFormatNormal))));
    }
}
