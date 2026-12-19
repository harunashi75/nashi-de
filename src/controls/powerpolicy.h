#pragma once

#include <QString>

// Énergie sans PowerDevil (installation légère, sans plasma-workspace).
//
// Nashi lit les mêmes réglages que PowerDevil (powerdevilrc, groupes AC,
// Battery et LowBattery) : la page Énergie des Réglages les écrit dans
// les deux cas, et le bureau les applique lui-même quand PowerDevil n'est
// pas installé (services/powerfallback).
namespace PowerPolicy
{
// Valeurs de PowerDevil::PowerButtonAction
enum Action { None = 0, Sleep = 1, Hibernate = 2, Shutdown = 8, Lock = 32, DisplayOff = 64 };

struct Policy
{
    int displayOffSeconds = 0;  // 0 : jamais
    int idleAction = None;
    int idleActionSeconds = 0;  // 0 : jamais
    QString performance;        // mode de power-profiles-daemon, vide : ne pas changer
};

// « AC », « Battery » ou « LowBattery », d'après `powerSupplyDir`
// (/sys/class/power_supply). Sans batterie : « AC ».
QString source(const QString &powerSupplyDir, int lowBatteryPercent = 10);

// Réglages du profil `source` lus dans `config` (un nom comme
// « powerdevilrc », ou un chemin absolu), complétés par les valeurs de
// Nashi quand une clé est absente.
Policy policy(const QString &config, const QString &source);

// Seuil de batterie faible de PowerDevil (BatteryManagement/BatteryLowLevel)
int lowBatteryPercent(const QString &config);

// PowerDevil est-il installé ? NASHI_POWERDEVIL (posé par la session),
// puis les emplacements habituels d'org_kde_powerdevil.
bool powerDevilInstalled();
}
