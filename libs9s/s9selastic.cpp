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
             "Manage Elasticsearch and OpenSearch database accounts. Choose "
             "one action:");
        for (const auto &command : commands)
            printf("  %-19s %s\n", command.flag, command.arguments);
        puts("Lists are comma-separated. Use --roles= for none. Repeat --index "
             "for additional groups.\n"
             "Supply a single LF-terminated password via a pipe or redirected "
             "file. Never pass it in argv.\n"
             "Use a trusted SHA-256 leaf certificate fingerprint (64 hex "
             "digits) and an RSA key.\n"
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
        if (end == std::string::npos && arg != "--json"
            && arg != "--password-stdin")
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
                (end == std::string::npos)
                        != (key == "--json" || key == "--password-stdin")
                || !args.emplace(
                                key,
                                end == std::string::npos ? ""
                                                         : arg.substr(end + 1))
                            .second)
            return false;
    }
    if (!selected)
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
    std::string   action   = selected->flag;
    bool          read     = action.find("--list-") == 0;
    bool          create   = action == "--create-user";
    bool          change   = action == "--change-roles";
    bool          edit     = action == "--update-role";
    bool          role     = edit || action == "--create-role";
    bool          password = create || action == "--reset-password";
    if (password != bool(args.count("--password-stdin"))
        || role != !groups.empty())
        return false;

    request["operation"]  = selected->rpc;
    request["cluster_id"] = id;
    if (!read || args.count("--name"))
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

    bool sameStrings(const S9sVariant &a, const S9sVariant &b)
    {
        if (!stringList(a) || !stringList(b))
            return false;
        std::multiset<std::string> first, second;
        for (const auto &v : a.toVariantList())
            first.insert(v.toString());
        for (const auto &v : b.toVariantList())
            second.insert(v.toString());
        return first == second;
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
        const auto &wanted = request.at("index_permissions").toVariantList();
        const auto &found  = role.at("index_permissions").toVariantList();
        if (found.size() != wanted.size())
            return false;
        for (size_t i = 0; i < wanted.size(); ++i)
        {
            const auto &left  = wanted[i].toVariantMap();
            const auto &right = found[i].toVariantMap();
            for (auto key : { "patterns", "privileges" })
                if (!sameStrings(left.at(key), right.at(key)))
                    return false;
        }
        return true;
    }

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
            || field(record.toVariantMap(), "name") != request.at("name"))
            return false;
        if (user)
            return sameStrings(
                    field(record.toVariantMap(), "roles"),
                    request.at("roles"));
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
        if (status == "ObjectNotFound")
            return S9sOptions::NotFound;
        if (status == "InvalidRequest"
            || (status == "TryAgain" && result.contains("refusal")))
            return S9sOptions::Failed;
        return S9sOptions::UnverifiedWrite;
    }

    bool validSources(const Map &record, bool users)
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
            if (status == "ObjectNotFound")
                return S9sOptions::NotFound;
            return S9sOptions::Failed;
        }
        auto vendor   = stringField(reply, "vendor");
        bool complete = vendorKnown(reply)
                && stringField(reply, "security_state") == "enabled";
        for (auto key : { "vendor",
                          "security_state",
                          "capabilities",
                          "role_mappings_state" })
            if (reply.contains(key))
                result[key] = reply.at(key);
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
                if (!templates.isVariantList())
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
                        || !validSources(record, users)
                        || !(users ? stringList(field(record, "roles"))
                                   : validRole(record, false)))
                        complete = false;
                    if (filter.empty() || name == filter)
                    {
                        visible.push_back(record);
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
        query["cluster_id"] = request.at("cluster_id");
        query["operation"]  = "getElasticSecurityRoles";
        if (!client.elasticRequest(query))
            return S9sOptions::ConnectionError;
        auto code = inventory(
                client.reply(),
                "getElasticSecurityRoles",
                selection,
                stringField(request, "name"));
        if (code != S9sOptions::ExitOk)
            return code;
        const auto &role
                = selection.at("roles").toVariantList().front().toVariantMap();
        if (!validRole(role, true))
        {
            result["refusal"] = "protected_or_restricted";
            return S9sOptions::AccessDenied;
        }
        if (field(role, "revision") != request.at("revision"))
        {
            result["refusal"] = "changed";
            return S9sOptions::Failed;
        }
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
            return S9sOptions::AccessDenied;
        auto op = stringField(request, "operation");
        if (op == "updateElasticSecurityRole")
        {
            auto code = preflight(client, request, result);
            if (code != S9sOptions::ExitOk)
                return code;
        }
        if (!client.elasticRequest(request))
            return read ? S9sOptions::ConnectionError
                        : S9sOptions::UnverifiedWrite;
        if (read)
            return inventory(
                    client.reply(),
                    op,
                    result,
                    stringField(args, "filter"));
        return writeResult(request, client.reply(), result);
    }

    const char *outcome(Code code)
    {
        switch (code)
        {
        case S9sOptions::ExitOk:
            return "ok";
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
        puts(STR(result.toString()));
        return;
    }
    printf("Elastic security: %s\n", outcome(code));
    for (const auto &entry : result)
    {
        auto label = entry.first;
        if (label == "users" || label == "roles")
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
                               STR(attribute.second.toJsonString(
                                       0,
                                       S9sFormatNormal)));
            }
        }
        else
            printf("%s: %s\n",
                   STR(label),
                   STR(entry.second.toJsonString(0, S9sFormatNormal)));
    }
}
