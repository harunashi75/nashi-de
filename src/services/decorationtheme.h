#pragma once

class QObject;

// Accorde la décoration KWin (claire ou sombre) au thème de Nashi. Sans
// effet hors de la session Nashi, qui définit NASHI_DECORATIONS.
void followDecorationTheme(QObject *parent);
