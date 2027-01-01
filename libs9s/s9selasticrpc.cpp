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
#include "s9srpcclient_p.h"
#include "s9soptions.h"
#include "s9srsakey.h"
#include "s9sdatetime.h"

#include <climits>
#include <cstring>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <memory>

namespace
{
    // The legacy JSON reader accepts comments, unquoted names and duplicate
    // members. Never let a later duplicate turn a refused write into success.
    class ReplyReader
    {
            const char *p;

            void space()
            {
                while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
                    ++p;
            }

            bool take(char c)
            {
                space();
                if (*p != c)
                    return false;
                ++p;
                return true;
            }

            bool hex(unsigned &n)
            {
                n = 0;
                for (int i = 0; i < 4; ++i)
                {
                    unsigned char c = *p;
                    if (!std::isxdigit(c))
                        return false;
                    n = 16 * n
                            + (c <= '9' ? c - '0' : std::tolower(c) - 'a' + 10);
                    ++p;
                }
                return true;
            }

            bool unicode(S9sString &out)
            {
                unsigned n;
                if (!hex(n) || (n >= 0xdc00 && n <= 0xdfff))
                    return false;
                if (n >= 0xd800 && n < 0xdc00)
                {
                    unsigned low;
                    if (p[0] != '\\' || p[1] != 'u')
                        return false;
                    p += 2;
                    if (!hex(low) || low < 0xdc00 || low > 0xdfff)
                        return false;
                    n = 0x10000 + ((n - 0xd800u) << 10u) + (low - 0xdc00);
                }
                unsigned char utf8[4];
                int           bytes = UTF8_putc(utf8, sizeof(utf8), n);
                if (bytes <= 0)
                    return false;
                out.append(
                        reinterpret_cast<const char *>(utf8),
                        static_cast<size_t>(bytes));
                return true;
            }

            bool string(S9sString &out)
            {
                if (!take('"'))
                    return false;
                while (*p != '"')
                {
                    if (static_cast<unsigned char>(*p) < 32)
                        return false;
                    if (*p != '\\')
                    {
                        out.push_back(*p++);
                        continue;
                    }
                    ++p;
                    switch (*p++)
                    {
                    case '\\':
                    case '"':
                    case '/':
                        out.push_back(p[-1]);
                        break;
                    case 'b':
                        out.push_back('\b');
                        break;
                    case 'f':
                        out.push_back('\f');
                        break;
                    case 'n':
                        out.push_back('\n');
                        break;
                    case 'r':
                        out.push_back('\r');
                        break;
                    case 't':
                        out.push_back('\t');
                        break;
                    case 'u':
                        if (!unicode(out))
                            return false;
                        break;
                    default:
                        return false;
                    }
                }
                ++p;
                return true;
            }

            bool digits()
            {
                const char *start = p;
                while (*p >= '0' && *p <= '9')
                    ++p;
                return p != start;
            }

            bool number(S9sVariant &out)
            {
                const char *start = p;
                if (*p == '-')
                    ++p;
                if (*p == '0')
                    ++p;
                else if (!digits())
                    return false;
                if (*p == '.')
                {
                    ++p;
                    if (!digits())
                        return false;
                }
                if (*p == 'e' || *p == 'E')
                {
                    ++p;
                    if (*p == '-' || *p == '+')
                        ++p;
                    if (!digits())
                        return false;
                }
                char *end = nullptr;
                auto  n   = std::strtoll(start, &end, 10);
                if (end == p && n >= INT_MIN && n <= INT_MAX)
                    out = static_cast<int>(n);
                else
                {
                    double value = std::strtod(start, &end);
                    if (end != p || !std::isfinite(value))
                        return false;
                    out = value;
                }
                return true;
            }

            bool value(S9sVariant &out, int depth)
            {
                if (depth > 32)
                    return false;
                space();
                if (*p == '"')
                {
                    S9sString s;
                    if (!string(s))
                        return false;
                    out = s;
                }
                else if (take('{'))
                {
                    S9sVariantMap map;
                    if (!take('}'))
                    {
                        do
                        {
                            S9sString key;
                            if (!string(key) || map.contains(key) || !take(':')
                                || !value(map[key], depth + 1))
                                return false;
                        } while (take(','));
                        if (!take('}'))
                            return false;
                    }
                    out = map;
                }
                else if (take('['))
                {
                    S9sVariantList list;
                    if (!take(']'))
                    {
                        do
                        {
                            S9sVariant v;
                            if (!value(v, depth + 1))
                                return false;
                            list.push_back(v);
                        } while (take(','));
                        if (!take(']'))
                            return false;
                    }
                    out = list;
                }
                else if (!strncmp(p, "true", 4))
                {
                    p += 4;
                    out = true;
                }
                else if (!strncmp(p, "false", 5))
                {
                    p += 5;
                    out = false;
                }
                else if (!strncmp(p, "null", 4))
                    p += 4;
                else
                    return number(out);
                return true;
            }

        public:
            explicit ReplyReader(const char *body)
                : p(body)
            {
            }
            bool object(S9sVariantMap &reply)
            {
                S9sVariant result;
                if (!value(result, 0) || !result.isVariantMap())
                    return false;
                space();
                if (*p)
                    return false;
                reply = result.toVariantMap();
                return true;
            }
            bool parse(S9sRpcReply &reply)
            {
                return object(reply) && reply.contains("request_status")
                        && reply.at("request_status").isString()
                        && !reply.contains("requestStatus");
            }
    };

    bool certificateMatches(SSL *ssl, const S9sString &pin)
    {
        if (!ssl || pin.size() != 64)
            return false;
        std::unique_ptr<X509, decltype(&X509_free)> cert(
                SSL_get_peer_certificate(ssl),
                X509_free);
        unsigned char digest[EVP_MAX_MD_SIZE];
        unsigned int  length = 0;
        if (!cert || !X509_digest(cert.get(), EVP_sha256(), digest, &length)
            || length != 32)
            return false;
        const char hex[] = "0123456789abcdef";
        S9sString  actual;
        for (unsigned int i = 0; i < length; ++i)
        {
            actual.push_back(hex[static_cast<unsigned>(digest[i]) >> 4u]);
            actual.push_back(hex[static_cast<unsigned>(digest[i]) & 15u]);
        }
        return actual == pin;
    }

    bool parseResponse(
            const S9sString &response,
            S9sRpcReply     &reply,
            S9sVariantMap   &cookies)
    {
        size_t split = response.find("\r\n\r\n");
        if (split == std::string::npos || split > 65536
            || response.find('\0') != std::string::npos
            || (response.compare(0, 13, "HTTP/1.1 200 ")
                && response.compare(0, 13, "HTTP/1.0 200 ")))
            return false;

        bool lengthSeen = false;
        for (size_t start = response.find("\r\n") + 2; start < split;)
        {
            size_t    end  = response.find("\r\n", start);
            S9sString line = response.substr(start, end - start);
            start          = end + 2;
            size_t sep     = line.find(':');
            if (!sep || sep == std::string::npos
                || line.find_first_of("\r\n") != std::string::npos
                || line.find_first_of(" \t") < sep)
                return false;
            S9sString key   = S9sString(line.substr(0, sep)).toLower();
            auto      first = line.find_first_not_of(" \t", sep + 1);
            auto      val   = first == std::string::npos ? std::string()
                                                         : line.substr(first);
            if (key == "transfer-encoding" || key == "content-encoding")
                return false;
            if (key == "content-length")
            {
                if (lengthSeen
                    || val != std::to_string(response.size() - split - 4))
                    return false;
                lengthSeen = true;
            }
            if (key == "set-cookie")
            {
                auto cookie = val.substr(0, val.find(';'));
                auto eq     = cookie.find('=');
                if (!eq || eq == std::string::npos
                    || cookie.find_first_of(" \t") != std::string::npos)
                    return false;
                cookies[cookie.substr(0, eq)] = cookie.substr(eq + 1);
            }
        }
        return lengthSeen
                && ReplyReader(response.c_str() + split + 4).parse(reply);
    }
} // namespace

bool
S9sRpcClient::parseJobObject(const S9sString &json, S9sVariantMap &out)
{
    return json.size() == std::strlen(json.c_str())
            && ReplyReader(json.c_str()).object(out);
}

// Login and Elastic calls use one pinned endpoint. Do not enter the generic
// redirect, request recording, verbose output or stream parsing paths.
bool
S9sRpcClient::pinnedRequest(
        const S9sString &uri, S9sVariantMap request, bool *started)
{
    m_priv->m_reply.clear();
    if (!m_priv->m_useTls || !m_priv->connectOnce(S9s::DenyRedirect))
        return false;
    if (!certificateMatches(m_priv->m_ssl, m_priv->m_elasticPin))
    {
        m_priv->close();
        return false;
    }
    request["request_created"] = S9sDateTime::currentDateTime().toString(
            S9sDateTime::TzDateTimeFormat);
    request["request_id"] = ++m_priv->m_requestId;
    S9sString payload     = request.toString();
    S9sString message;
    message.sprintf(
            "POST %s HTTP/1.0\r\nHost: %s:%d\r\nConnection: close\r\n"
            "%sContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n",
            STR(uri),
            STR(m_priv->m_hostName),
            m_priv->m_port,
            STR(m_priv->cookieHeaders()),
            payload.size());
    message += payload;
    // Even a failed write may have sent part of the request.
    if (started)
        *started = true;
    bool sent = m_priv->write(message.data(), message.size())
            == static_cast<ssize_t>(message.size());
    S9sString response;
    char      chunk[8192];
    while (sent)
    {
        auto n = m_priv->read(chunk, sizeof(chunk));
        if (n <= 0)
            break;
        response.append(chunk, n);
        if (response.size() > size_t(16) * 1024 * 1024)
            sent = false;
    }
    m_priv->close();
    if (!sent || !parseResponse(response, m_priv->m_reply, m_priv->m_cookies))
        return false;
    return reply().contains("request_id")
            && (reply().at("request_id").isInt()
                && reply().at("request_id").toULongLong()
                        == m_priv->m_requestId);
}

bool
S9sRpcClient::authenticateElastic(const S9sString &pin)
{
    m_priv->m_elasticPin    = pin;
    m_priv->m_authenticated = false;
    auto      options       = S9sOptions::instance();
    S9sRsaKey key;
    if (!key.loadUnencryptedKey(options->privateKeyPath()))
    {
        m_priv->m_errorString = "Cannot load private key";
        return false;
    }
    S9sVariantMap request;
    request["operation"] = "authenticate";
    request["username"]  = options->userName();
    if (!pinnedRequest("/v2/auth", request) || !reply().isOk()
        || m_priv->m_cookies.empty() || !reply().contains("challenge")
        || !reply().at("challenge").isString())
        return false;
    S9sString signature;
    auto      challenge = reply().at("challenge").toString();
    if (challenge.empty() || !key.signRsaSha256(challenge, signature)
        || signature.empty())
        return false;
    request.clear();
    request["operation"] = "authenticateResponse";
    request["signature"] = signature;
    if (!pinnedRequest("/v2/auth", request) || !reply().isOk())
        return false;
    m_priv->m_authenticated = true;
    return true;
}

bool
S9sRpcClient::elasticRequest(const S9sVariantMap &request, bool *started)
{
    if (started)
        *started = false;
    if (!m_priv->m_authenticated || !request.contains("operation")
        || !request.at("operation").isString())
        return false;
    const auto operation = request.at("operation").toString();
    if (operation == "checkAdminCertificateAccepted")
        return pinnedRequest("/v2/backup/", request, started);
    if (operation == "createJobInstance" || operation == "getJobInstance"
        || operation == "getJobLog")
        return pinnedRequest("/v2/jobs/", request, started);
    return pinnedRequest("/v2/clusters/", request, started);
}
