#pragma once

#include <QVariantList>

#include <optional>

// Les transferts de Nashi Torrent (D-Bus org.nashi.Torrent), pour
// DeviceCapabilities. Appels directs mais courts (300 ms au plus) : la réponse
// doit être là quand la barre demande. Torrent n'est jamais lancé pour ça.
namespace TorrentClient
{
// { name, state, progress, rate } ; rien : Torrent n'est pas ouvert
std::optional<QVariantList> transfers();
void pause(bool paused);
}
