#pragma once

#include "terminalsettings.h"

#include <QCoreApplication>

class QColor;
class QWidget;

// La fenêtre « Réglages du terminal »
class TerminalSettingsDialog
{
    Q_DECLARE_TR_FUNCTIONS(TerminalSettingsDialog)

public:
    // Modifie « settings » si l'on enregistre ; false si l'on annule
    static bool edit(QWidget *parent, TerminalSettings &settings, const QColor &accent, bool dark);
};
