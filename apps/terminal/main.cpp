#include "thememanager.h"

#include <KParts/PartLoader>
#include <KParts/ReadOnlyPart>
#include <kde_terminal_interface.h>

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QIcon>
#include <QKeyEvent>
#include <QLabel>
#include <QMainWindow>
#include <QPointer>
#include <QPushButton>
#include <QShortcut>
#include <QTabWidget>
#include <QVBoxLayout>
#include <utility>

namespace {
const QString TerminalPart = QStringLiteral("kf6/parts/konsolepart");
const QKeySequence NewTab = QKeySequence::fromString(QStringLiteral("Ctrl+Shift+T"));
const QKeySequence CloseTab = QKeySequence::fromString(QStringLiteral("Ctrl+Shift+W"));
}

class TerminalWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit TerminalWindow(const QString &directory, const QString &argumentError)
    {
        setWindowTitle(QStringLiteral("Nashi Terminal"));
        resize(820, 560);
        setMinimumSize(490, 300);

        auto *body = new QWidget(this);
        auto *layout = new QVBoxLayout(body);
        layout->setContentsMargins(15, 14, 15, 11);
        layout->setSpacing(9);
        setCentralWidget(body);

        auto *toolbar = new QHBoxLayout;
        auto *label = new QLabel(QStringLiteral("Session locale"), body);
        label->setObjectName(QStringLiteral("sessionLabel"));
        toolbar->addWidget(label);
        toolbar->addStretch();

        m_add = new QPushButton(QStringLiteral("+  Nouvel onglet"), body);
        m_add->setToolTip(QStringLiteral("Ctrl+Maj+T"));
        toolbar->addWidget(m_add);
        layout->addLayout(toolbar);

        m_message = new QLabel(argumentError, body);
        m_message->setObjectName(QStringLiteral("message"));
        m_message->setTextFormat(Qt::PlainText);
        m_message->setWordWrap(true);
        m_message->setVisible(!argumentError.isEmpty());
        layout->addWidget(m_message);

        m_tabs = new QTabWidget(body);
        m_tabs->setDocumentMode(true);
        m_tabs->setTabsClosable(true);
        m_tabs->setMovable(true);
        layout->addWidget(m_tabs, 1);

        auto *footer = new QLabel(QStringLiteral("Ctrl+Maj+T  Nouvel onglet    ·    Ctrl+Maj+W  Fermer l’onglet"), body);
        footer->setObjectName(QStringLiteral("footer"));
        layout->addWidget(footer);

        auto create = [this] {
            QString path;
            if (auto *terminal = currentTerminal())
                path = terminal->currentWorkingDirectory();
            addTab(QFileInfo(path).isDir() ? path : QDir::homePath());
        };
        connect(m_add, &QPushButton::clicked, this, create);
        connect(m_tabs, &QTabWidget::tabCloseRequested, this, [this](int index) {
            removeTab(m_tabs->widget(index));
        });
        connect(m_tabs, &QTabWidget::currentChanged, this, [this] {
            if (auto *part = currentPart())
                part->widget()->setFocus();
        });
        new QShortcut(NewTab, this, create);
        new QShortcut(CloseTab, this, [this] { removeTab(m_tabs->currentWidget()); });

        connect(&m_theme, &ThemeManager::darkChanged, this, &TerminalWindow::applyTheme);
        connect(&m_theme, &ThemeManager::paletteChanged, this, &TerminalWindow::applyTheme);
        applyTheme();
        addTab(directory);
    }

    ~TerminalWindow() override
    {
        // Detach the remaining parts while the tab widget is still intact.
        for (const auto &part : std::as_const(m_parts)) {
            if (part)
                disconnect(part, nullptr, this, nullptr);
        }
    }

private slots:
    void checkShortcut(QKeyEvent *event, bool &overrideShortcut)
    {
        const QKeySequence sequence(event->keyCombination());
        if (sequence == NewTab || sequence == CloseTab)
            overrideShortcut = false;
    }

private:
    KParts::ReadOnlyPart *currentPart() const
    {
        return m_parts.value(m_tabs->currentWidget()).data();
    }

    TerminalInterface *currentTerminal() const
    {
        return qobject_cast<TerminalInterface *>(currentPart());
    }

    void addTab(const QString &directory)
    {
        auto *page = new QWidget(m_tabs);
        const auto result = KParts::PartLoader::instantiatePart<KParts::ReadOnlyPart>(
            KPluginMetaData(TerminalPart), page, page);
        auto *terminal = qobject_cast<TerminalInterface *>(result.plugin);
        if (!terminal || !result.plugin->widget()) {
            delete page;
            m_message->setText(QStringLiteral("Le composant Konsole est requis pour ouvrir une session. Installez Konsole puis relancez Nashi Terminal."));
            m_message->show();
            m_add->setEnabled(false);
            if (!result.errorString.isEmpty())
                qWarning("%s", qPrintable(result.errorString));
            return;
        }

        auto *part = result.plugin;
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(7, 7, 7, 7);
        layout->addWidget(part->widget());
        m_parts.insert(page, part);
        connect(part, &QObject::destroyed, this, [this, page] {
            if (m_parts.contains(page))
                removeTab(page);
        });
        connect(part, SIGNAL(overrideShortcut(QKeyEvent*,bool&)), this, SLOT(checkShortcut(QKeyEvent*,bool&)));

        applyProfile(terminal);
        const int index = m_tabs->addTab(page, QStringLiteral("Terminal %1").arg(m_nextTab++));
        m_tabs->setCurrentIndex(index);
        // Konsole développe les variables dans le chemin transmis. Une
        // variable dédiée conserve les dollars littéraux du nom du dossier.
        constexpr auto workdirVariable = "NASHI_TERMINAL_WORKDIR";
        const QByteArray previousWorkdir = qgetenv(workdirVariable);
        qputenv(workdirVariable, QFile::encodeName(directory));
        terminal->showShellInDir(QStringLiteral("$NASHI_TERMINAL_WORKDIR"));
        if (previousWorkdir.isNull())
            qunsetenv(workdirVariable);
        else
            qputenv(workdirVariable, previousWorkdir);
        part->widget()->setFocus();
    }

    void removeTab(QWidget *page)
    {
        if (!page)
            return;
        m_parts.remove(page);
        m_tabs->removeTab(m_tabs->indexOf(page));
        page->deleteLater();
        if (m_tabs->count() == 0)
            close();
    }

    void applyProfile(TerminalInterface *terminal)
    {
        const QString profile = m_theme.dark() ? QStringLiteral("Nashi Sombre") : QStringLiteral("Nashi Clair");
        if (terminal->currentProfileName() != profile && terminal->availableProfiles().contains(profile))
            terminal->setCurrentProfile(profile);
    }

    void applyTheme()
    {
        const bool dark = m_theme.dark();
        const QString panel = dark ? QStringLiteral("#20212b") : QStringLiteral("#f9f8ff");
        const QString surface = dark ? QStringLiteral("#2c2e3b") : QStringLiteral("#eae8f4");
        const QString text = dark ? QStringLiteral("#e9e9f0") : QStringLiteral("#25243a");
        const QString muted = dark ? QStringLiteral("#a6a8b9") : QStringLiteral("#68677a");
        const QHash<QString, QString> accents {
            { QStringLiteral("lilac"), QStringLiteral("#b7a8ff") },
            { QStringLiteral("mint"), QStringLiteral("#9bd8c3") },
            { QStringLiteral("rose"), QStringLiteral("#ffb5c7") },
            { QStringLiteral("sky"), QStringLiteral("#a8d2ff") },
            { QStringLiteral("sun"), QStringLiteral("#f6d08b") },
        };

        setStyleSheet(QStringLiteral(R"(
            QMainWindow { background: %1; }
            QLabel { color: %3; }
            QLabel#sessionLabel { font-weight: 600; padding-left: 6px; }
            QLabel#footer, QLabel#message { color: %4; padding-left: 6px; }
            QScrollBar:vertical { background: %2; width: 9px; margin: 2px; }
            QScrollBar::handle:vertical { background: %4; border-radius: 3px; min-height: 20px; }
            QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
            QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
            QTabWidget::pane { background: %2; border: 0; border-radius: 17px; }
            QTabBar::tab { background: %2; color: %3; padding: 7px 14px; margin-right: 5px; border-radius: 12px; }
            QTabBar::tab:selected { background: %5; color: #21183d; }
            QPushButton { background: %5; color: #21183d; border-radius: 16px; padding: 8px 14px; }
            QPushButton:focus { border: 2px solid %3; padding: 6px 12px; }
            QPushButton:disabled { background: %2; color: %4; }
        )").arg(panel, surface, text, muted, accents.value(m_theme.palette())));

        for (const auto &part : std::as_const(m_parts)) {
            if (auto *terminal = qobject_cast<TerminalInterface *>(part.data()))
                applyProfile(terminal);
        }
    }

    ThemeManager m_theme;
    QTabWidget *m_tabs = nullptr;
    QLabel *m_message = nullptr;
    QPushButton *m_add = nullptr;
    QHash<QWidget *, QPointer<KParts::ReadOnlyPart>> m_parts;
    int m_nextTab = 1;
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("nashi-terminal"));
    app.setApplicationDisplayName(QStringLiteral("Nashi Terminal"));
    app.setOrganizationName(QStringLiteral("Nashi"));
    app.setDesktopFileName(QStringLiteral("org.nashi.Terminal"));
    app.setWindowIcon(QIcon(QStringLiteral(":/nashi/icons/org.nashi.Terminal.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Terminal de Nashi"));
    parser.addHelpOption();
    const QCommandLineOption workdir(QStringLiteral("workdir"),
        QStringLiteral("Dossier de démarrage de la session."), QStringLiteral("dossier"));
    parser.addOption(workdir);
    parser.process(app);

    QString directory = QDir::homePath();
    QString error;
    if (parser.isSet(workdir)) {
        const QFileInfo requested(parser.value(workdir));
        if (requested.isDir() && requested.isExecutable()) {
            directory = requested.absoluteFilePath();
        } else {
            error = QStringLiteral("Impossible d’ouvrir le dossier « %1 ».").arg(parser.value(workdir));
        }
    }

    TerminalWindow window(directory, error);
    window.show();
    return app.exec();
}

#include "main.moc"
