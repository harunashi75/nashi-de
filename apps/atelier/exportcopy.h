#pragma once

#include <QObject>

#include <functional>

// Une copie d'un fichier OpenDocument dans un autre format (« docx », « pdf »,
// « xlsx », « csv »), à côté de l'original et sans rien écraser : LibreOffice
// la fabrique. « done » reçoit le nom du fichier créé, ou la raison de l'échec.
namespace ExportCopy {

void convert(QObject *parent, const QString &path, const QString &suffix,
             const std::function<void(const QString &name, const QString &error)> &done);

}
