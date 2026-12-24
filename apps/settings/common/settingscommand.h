#pragma once

#include <QByteArray>
#include <QStringList>

#include <functional>

class QObject;

namespace SettingsCommand
{
struct Result
{
    int code = -1;
    QByteArray output;
    QByteArray error;
    bool ok() const { return code == 0; }
};

void run(QObject *owner, const QString &program, const QStringList &arguments,
         std::function<void(Result)> finished, int timeout = 5000);
}
