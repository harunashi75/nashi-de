#pragma once

#include <QColor>
#include <QPointF>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

#include <vector>

// Les étoiles de Nashi Flow. Chacune tient à sa place par un ressort : la
// souris l'écarte, le trou noir l'aspire, puis elle revient.
class StarField : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QColor tint READ tint WRITE setTint NOTIFY appearanceChanged)
    // Ciel clair : étoiles foncées
    Q_PROPERTY(bool light READ light WRITE setLight NOTIFY appearanceChanged)
    // Éclat des étoiles, de 0 à 1 (le jour les efface)
    Q_PROPERTY(qreal brightness READ brightness WRITE setBrightness NOTIFY appearanceChanged)
    Q_PROPERTY(QPointF pointer READ pointer WRITE setPointer NOTIFY pointerChanged)
    Q_PROPERTY(bool hovering READ hovering WRITE setHovering NOTIFY pointerChanged)
    // Clic maintenu : le trou noir grandit
    Q_PROPERTY(bool holding READ holding WRITE setHolding NOTIFY pointerChanged)
    // Où le regard s'est tourné, de -0,5 à 0,5 : la nébuleuse suit
    Q_PROPERTY(QPointF look READ look NOTIFY advanced)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    explicit StarField(QQuickItem *parent = nullptr);

    QColor tint() const { return m_tint; }
    void setTint(const QColor &tint);
    bool light() const { return m_light; }
    void setLight(bool light);
    qreal brightness() const { return m_brightness; }
    void setBrightness(qreal brightness);
    QPointF pointer() const { return m_pointer; }
    void setPointer(const QPointF &pointer);
    bool hovering() const { return m_hovering; }
    void setHovering(bool hovering);
    bool holding() const { return m_holding; }
    void setHolding(bool holding);
    QPointF look() const { return m_look; }
    int count() const { return int(m_stars.size()); }

    // Fait passer le temps
    Q_INVOKABLE void advance(qreal seconds);
    // Position à l'écran, et écart à la place d'origine
    Q_INVOKABLE QPointF starAt(int index) const;
    Q_INVOKABLE QPointF offsetAt(int index) const;

signals:
    void appearanceChanged();
    void pointerChanged();
    void advanced();
    void countChanged();

protected:
    void geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry) override;
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *data) override;

private:
    struct Star {
        qreal x, y;     // place
        qreal z;        // proximité, de 0 à 1
        qreal radius;
        qreal phase;    // scintillement
        bool tinted;
        QPointF offset;
        QPointF speed;
    };

    void scatter();
    void step();
    QPointF home(const Star &star) const;

    std::vector<Star> m_stars;
    QColor m_tint { 0xb7, 0xa8, 0xff };
    bool m_light = false;
    qreal m_brightness = 1;
    QPointF m_pointer;
    bool m_hovering = false;
    bool m_holding = false;
    qreal m_hole = 0;
    qreal m_time = 0;
    qreal m_pending = 0;
    QPointF m_look;
};
