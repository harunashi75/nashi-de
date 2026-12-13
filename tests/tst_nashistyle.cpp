#include <KColorScheme>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStyleFactory>
#include <QStyleOption>
#include <QTabWidget>
#include <QTest>

using namespace Qt::StringLiterals;

// Le style est chargé comme dans la session : plugin « Nashi » trouvé
// dans build/plugins/styles
class TestNashiStyle : public QObject
{
    Q_OBJECT

    QStyle *style = nullptr;

    static bool contains(const QImage &image, const QColor &wanted)
    {
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x)
                if (image.pixelColor(x, y).rgb() == wanted.rgb())
                    return true;
        return false;
    }

private slots:
    void initTestCase()
    {
        QVERIFY2(QStyleFactory::keys().contains(u"Nashi"_s, Qt::CaseInsensitive),
                 qPrintable(QStyleFactory::keys().join(u", "_s)));
        style = QStyleFactory::create(u"Nashi"_s);
        QVERIFY(style);
        QApplication::setStyle(style);
        QCOMPARE(QApplication::style()->name().toLower(), u"nashi"_s);
    }

    void metrics()
    {
        QCOMPARE(style->pixelMetric(QStyle::PM_ScrollBarExtent), 10);
        QPushButton button(u"OK"_s);
        QVERIFY(button.sizeHint().height() >= 34);
        QVERIFY(button.sizeHint().width() >= 80);
        QLineEdit edit;
        QVERIFY(edit.sizeHint().height() >= 34);
        // Kirigami demande la taille d'une barre sans contenu
        QStyleOptionProgressBar bar;
        bar.state = QStyle::State_Horizontal;
        QVERIFY(style->sizeFromContents(QStyle::CT_ProgressBar, &bar, QSize(200, 0)).height() >= 8);
    }

    void scrollBarHasNoArrows()
    {
        QScrollBar bar(Qt::Vertical);
        bar.setRange(0, 100);
        bar.setPageStep(50);
        bar.resize(12, 300);
        QStyleOptionSlider option;
        option.initFrom(&bar);
        option.orientation = Qt::Vertical;
        option.minimum = 0;
        option.maximum = 100;
        option.pageStep = 50;
        option.sliderPosition = 100;
        option.rect = QRect(0, 0, 12, 300);
        QVERIFY(style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarAddLine).isEmpty());
        const QRect handle = style->subControlRect(QStyle::CC_ScrollBar, &option, QStyle::SC_ScrollBarSlider);
        QCOMPARE(handle.height(), 100);
        QCOMPARE(handle.bottom(), 299);
    }

    void drawsWithSchemes_data()
    {
        QTest::addColumn<QString>("scheme");
        QTest::newRow("dark") << u"NashiDark"_s;
        QTest::newRow("light") << u"NashiLight"_s;
    }

    void drawsWithSchemes()
    {
        QFETCH(QString, scheme);
        const QPalette palette = KColorScheme::createApplicationPalette(
            KSharedConfig::openConfig(QStringLiteral(NASHI_SOURCE_DIR "/data/color-schemes/%1.colors").arg(scheme)));
        QApplication::setPalette(palette);

        QWidget window;
        auto *grid = new QGridLayout(&window);
        auto *primary = new QPushButton(u"Valider"_s);
        primary->setDefault(true);
        grid->addWidget(primary, 0, 0);
        grid->addWidget(new QPushButton(u"Annuler"_s), 0, 1);
        grid->addWidget(new QLineEdit(u"Texte"_s), 1, 0);
        auto *combo = new QComboBox;
        combo->addItems({u"Lilas"_s, u"Menthe"_s});
        grid->addWidget(combo, 1, 1);
        grid->addWidget(new QSpinBox, 2, 0);
        auto *progress = new QProgressBar;
        progress->setValue(50);
        grid->addWidget(progress, 2, 1);
        auto *check = new QCheckBox(u"Coché"_s);
        check->setChecked(true);
        grid->addWidget(check, 3, 0);
        auto *slider = new QSlider(Qt::Horizontal);
        slider->setValue(50);
        grid->addWidget(slider, 3, 1);
        auto *tabs = new QTabWidget;
        tabs->addTab(new QWidget, u"Un"_s);
        tabs->addTab(new QWidget, u"Deux"_s);
        grid->addWidget(tabs, 4, 0);
        auto *list = new QListWidget;
        for (int i = 0; i < 30; ++i)
            list->addItem(QString::number(i));
        list->setCurrentRow(0);
        grid->addWidget(list, 4, 1);
        window.resize(500, 400);
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));

        // Calme : le bouton par défaut est cerclé de lumière (couleur des liens)
        const QImage image = primary->grab().toImage();
        QVERIFY(contains(image, palette.color(QPalette::Link)));
        QVERIFY(!window.grab().isNull());

        QMenu menu;
        menu.addAction(u"Ouvrir"_s);
        menu.addSeparator();
        menu.addAction(u"Quitter"_s);
        menu.ensurePolished();
        QVERIFY(menu.testAttribute(Qt::WA_TranslucentBackground));
        QVERIFY(!menu.grab().isNull());
    }
};

QTEST_MAIN(TestNashiStyle)
#include "tst_nashistyle.moc"
