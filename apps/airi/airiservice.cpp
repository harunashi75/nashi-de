#include "airiservice.h"

AiriService::AiriService(Assistant *assistant, QObject *parent)
    : QObject(parent)
    , m_assistant(assistant)
{
}

QVariantMap AiriService::Ask(const QString &text)
{
    return m_assistant->ask(text);
}

void AiriService::Show()
{
    emit showRequested();
}
