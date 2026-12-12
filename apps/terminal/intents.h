#pragma once

#include <QString>

// La commande que Nashi proposerait pour une demande dite avec ses mots, ou
// vide. Elle n'est jamais lancée sans accord.
QString proposeCommand(const QString &request);
