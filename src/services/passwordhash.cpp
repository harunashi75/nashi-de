#include "passwordhash.h"

#include <crypt.h>

#include <memory>

QString Nashi::hashPassword(const QString &password)
{
    if (password.isEmpty())
        return {};

    char salt[CRYPT_GENSALT_OUTPUT_SIZE];
    if (!crypt_gensalt_rn(nullptr, 0, nullptr, 0, salt, sizeof salt))
        return {};

    auto data = std::make_unique<crypt_data>();
    const QByteArray phrase = password.toUtf8();
    const char *hash = crypt_r(phrase.constData(), salt, data.get());
    if (!hash || hash[0] == '*')
        return {};
    return QString::fromLatin1(hash);
}
