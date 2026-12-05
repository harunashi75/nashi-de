#pragma once

#include <QSettings>

// Assistant au premier lancement (nashi-settings --welcome). L'état est
// rangé avec les préférences du bureau (Nashi/NashiDesktop), clé
// welcome/done.
namespace WelcomeState
{

// À montrer : jamais terminé, et aucune préférence enregistrée. Un
// utilisateur qui a déjà réglé son bureau avant l'arrivée de l'assistant
// n'est pas dérangé : l'assistant est noté comme vu.
bool shouldShow(QSettings &settings);

void markDone(QSettings &settings);

} // namespace WelcomeState
