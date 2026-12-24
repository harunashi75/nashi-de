#pragma once

#include <QElapsedTimer>
#include <QString>
#include <QWidget>

class OutputView;
class PtySession;

// Un onglet : sa session et ce qu'elle a écrit
class TerminalPage final : public QWidget
{
public:
    using QWidget::QWidget;

    PtySession *session = nullptr;
    OutputView *view = nullptr;
    QString title;
    bool hasBell = false;
    QElapsedTimer lastNotification;
};
