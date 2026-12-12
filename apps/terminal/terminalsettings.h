#pragma once

#include <QString>

// Les réglages du terminal, tels qu'enregistrés dans QSettings. Les valeurs
// par défaut sont celles du bouton « Par défaut » des réglages.
struct TerminalSettings
{
    static constexpr int MinimumFontSize = 8;
    static constexpr int MaximumFontSize = 32;
    static constexpr int MaximumHistory = 100000;
    static constexpr int MaximumLineSpacing = 12;

    // Vide : le shell de $SHELL
    QString shell;
    // Vide : la police à chasse fixe du système
    QString fontFamily;
    int fontSize = 13;
    int lineSpacing = 2;
    // 0 : selon le programme, 1 : bloc, 2 : souligné, 3 : barre
    int cursorStyle = 0;
    bool cursorBlink = false;
    bool copyOnSelect = false;
    bool middlePaste = true;
    int historyLimit = 10000;
    bool notifications = true;

    static TerminalSettings load();
    void save() const;
};
