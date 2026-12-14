/*
 * Severalnines Tools
 * Copyright (C) 2016-2018 Severalnines AB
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
#include "s9srsakey.h"
#include "s9srsakey_p.h"
#include "s9sfile.h"
#include <fcntl.h>
#include <memory>
#include <openssl/pem.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef __APPLE__
#include <cerrno>
#include <sys/acl.h>

namespace
{
    bool privateKeyAcl(int fd)
    {
        // On Darwin even mode 0600 can have additional read grants.
        // An open file without an extended ACL returns ENOENT.
        acl_t acl = acl_get_fd_np(fd, ACL_TYPE_EXTENDED);
        if (!acl)
            return errno == ENOENT;
        std::unique_ptr<void, decltype(&acl_free)> cleanup(acl, acl_free);
        if (acl_valid(acl) != 0)
            return false;

        acl_entry_t entry;
        int         next = ACL_FIRST_ENTRY;
        while (acl_get_entry(acl, next, &entry) == 0)
        {
            acl_tag_t     tag;
            acl_permset_t permissions;
            if (acl_get_tag_type(entry, &tag) != 0
                || acl_get_permset(entry, &permissions) != 0
                || (tag == ACL_EXTENDED_ALLOW
                    && acl_get_perm_np(permissions, ACL_READ_DATA) != 0))
                return false;
            next = ACL_NEXT_ENTRY;
        }
        // Darwin signals the end of an ACL with EINVAL.
        return errno == EINVAL;
    }
} // namespace
#endif

S9sRsaKey::S9sRsaKey() :
    m_priv(new S9sRsaKeyPrivate)
{
}

S9sRsaKey::S9sRsaKey(
        const S9sRsaKey &orig) :
    m_priv(orig.m_priv)
{
    if (m_priv)
        m_priv->ref();
    else
        m_priv = new S9sRsaKeyPrivate;
}

S9sRsaKey::~S9sRsaKey()
{
    if (m_priv && m_priv->unRef() == 0)
    {
        delete m_priv;
        m_priv = 0;
    }
}

/**
 * Assignment operator that utilises the implicit sharing this class uses.
 */
S9sRsaKey &
S9sRsaKey::operator= (
        const S9sRsaKey &rhs)
{
    if (this == &rhs)
        return *this;

    if (m_priv && m_priv->unRef() == 0)
    {
        delete m_priv;
        m_priv = 0;
    }

    m_priv = rhs.m_priv;
    if (m_priv) 
    {
        m_priv->ref ();
    }

    return *this;
}

/**
 * Returns true if the class holds a valid RSA keypair
 */
bool
S9sRsaKey::isValid() const
{
    if (m_priv)
        return m_priv->isValid();

    return false;
}

bool
S9sRsaKey::signRsaSha256(
        const S9sString     &input,
        S9sString           &signature)
{
    return m_priv->signRsaSha256(input, signature);
}

bool
S9sRsaKey::loadKeyFromFile(
        const S9sString     &path)
{
    S9sFile file(path);
    return m_priv->loadFromFile (file.path());
}

bool
S9sRsaKey::loadUnencryptedKey(const S9sString &path)
{
    // Use the exact object we validate, even if the pathname is replaced.
    // Do not block on a FIFO or let PEM prompt on the database password pipe.
    m_priv->release();
    int fd = open(STR(path), O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0)
        return false;
    std::unique_ptr<BIO, decltype(&BIO_free)> bio(
            BIO_new_fd(fd, BIO_CLOSE),
            BIO_free);
    if (!bio)
    {
        close(fd);
        return false;
    }
    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_uid != geteuid()
        || (static_cast<unsigned>(st.st_mode) & 0077u) != 0)
        return false;
#ifdef __APPLE__
    if (!privateKeyAcl(fd))
        return false;
#endif
    pem_password_cb *reject = [](char *, int, int, void *) { return -1; };
    m_priv->m_rsa
            = PEM_read_bio_RSAPrivateKey(bio.get(), nullptr, reject, nullptr);
    return m_priv->isValid();
}

bool
S9sRsaKey::generateKeyPair()
{
    return m_priv->generateKeyPair();
}

bool
S9sRsaKey::saveKeys(
        const S9sString &privateKeyPath,
        const S9sString &publicKeyPath,
        S9sString       &errorString)
{
    S9sFile privFile(privateKeyPath);
    S9sFile pubFile(publicKeyPath);

    if (!m_priv->saveKeys(privFile.path(), pubFile.path()))
    {
        errorString = m_priv->m_errorString;
        return false;
    }

    privFile.chmod(0600);
    pubFile.chmod(0600);
    return true;
}

