#pragma once

#include <QString>

namespace Nashi {

// Mot de passe chiffré pour /etc/shadow (préfixe et sel choisis par
// libxcrypt : yescrypt sur Arch). Vide si le mot de passe l'est, ou en
// cas d'échec.
QString hashPassword(const QString &password);

}
