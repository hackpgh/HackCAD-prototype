#include "rebuild_state.h"

#include "interface_scale.h"
#include "theme.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIconEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <optional>

using Kind = StepMark::Kind;

namespace {

QString text(const char *words) { return QCoreApplication::translate("RebuildState", words); }

/** How bad a mark is: a part shows the worst of its steps. */
int weight(Kind kind) { return kind == Kind::Failed ? 3 : kind == Kind::NotBuilt ? 2 : kind == Kind::Check ? 1 : 0; }

QColor colourOf(Kind kind, const QPalette &palette) {
    if (kind == Kind::Failed)
        return wrongColour(palette);
    if (kind == Kind::Check)
        return checkColour(palette);
    return palette.color(QPalette::Active, QPalette::PlaceholderText);
}

/** Paints the marks with the colours and the size of the moment. */
class MarkEngine : public QIconEngine {
public:
    explicit MarkEngine(Kind kind) : m_kind(kind) {}
    QIconEngine *clone() const override { return new MarkEngine(m_kind); }
    QString key() const override { return QStringLiteral("hackcad-mark"); }
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override {
        QPixmap picture(size);
        picture.fill(Qt::transparent);
        QPainter painter(&picture);
        paint(&painter, picture.rect(), mode, state);
        return picture;
    }
    void paint(QPainter *painter, const QRect &rect, QIcon::Mode, QIcon::State) override {
        const auto palette = QGuiApplication::palette();
        const auto colour = colourOf(m_kind, palette);
        const double size = std::min(rect.width(), rect.height());
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->translate(QRectF(rect).center());
        painter->scale(size / 16, size / 16); // what follows is drawn in a square of 16 around 0
        painter->setPen(QPen(colour, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        switch (m_kind) {
        case Kind::Failed:
            painter->setBrush(colour);
            painter->drawPolygon(QPolygonF{{0, -6}, {6.5, 5.5}, {-6.5, 5.5}});
            break;
        case Kind::Check:
            painter->setBrush(colour);
            painter->drawEllipse(QPointF(), 6.5, 6.5);
            break;
        case Kind::NotBuilt:
            painter->setPen(QPen(colour, 1.5, Qt::CustomDashLine, Qt::FlatCap));
            {
                auto pen = painter->pen();
                pen.setDashPattern({2.4, 2.1});
                painter->setPen(pen);
            }
            painter->drawEllipse(QPointF(), 6, 6);
            break;
        case Kind::Suppressed:
            painter->drawEllipse(QPointF(), 6, 6);
            painter->drawLine(QPointF(-4.2, 4.2), QPointF(4.2, -4.2));
            break;
        case Kind::Off: // a switch that is off: a rounded bar with its knob on the left
            painter->drawRoundedRect(QRectF(-7, -4, 14, 8), 4, 4);
            painter->setBrush(colour);
            painter->drawEllipse(QPointF(-3, 0), 2.2, 2.2);
            break;
        }
        if (m_kind == Kind::Failed || m_kind == Kind::Check) { // an exclamation mark
            const double down = m_kind == Kind::Failed ? 1 : 0;
            painter->setPen(QPen(palette.color(QPalette::Active, QPalette::Base), 1.8, Qt::SolidLine, Qt::RoundCap));
            painter->drawLine(QPointF(0, -3 + down), QPointF(0, 0.5 + down));
            painter->drawPoint(QPointF(0, 3.2 + down));
        }
        painter->restore();
    }

private:
    Kind m_kind;
};

} // namespace

StepMark offMark(const QString &condition) {
    auto spoken = condition;
    spoken.replace(QLatin1String(" = "), text(" is "));
    return {.kind = Kind::Off, .text = text("Off: only when %1").arg(condition), .said = text("off, only when %1").arg(spoken)};
}

RebuildState readRebuildState(const QByteArray &view) {
    RebuildState result;
    const auto mark = [&](const QString &id, Kind kind, const QString &words) {
        const auto at = result.marks.constFind(id);
        if (at == result.marks.constEnd() || weight(at->kind) < weight(kind))
            result.marks.insert(id, {kind, words});
    };
    const auto sentence = [](const QString &words) { return words.isEmpty() || words.endsWith(u'.') ? words : words + u'.'; };
    QList<StepToFix> toCheck;
    const auto check = [&](const QString &part, const StepToFix &step) {
        ++result.toCheck;
        toCheck << step;
        mark(step.id, Kind::Check, text("To check: %1").arg(step.reason));
        mark(part, Kind::Check, text("%1 is to be checked").arg(step.name));
    };
    const auto all = QJsonDocument::fromJson(view).object();
    const auto bodies = all[QLatin1String("bodies")].toArray();
    for (const auto &one : bodies) {
        const auto body = one.toObject();
        const auto part = body[QLatin1String("part")].toString();
        if (!body[QLatin1String("upToDate")].toBool() && !body[QLatin1String("shown")].toBool())
            result.showsLastGood = false;
        for (const auto &entry : body[QLatin1String("steps")].toArray()) {
            const auto step = entry.toObject();
            const auto id = step[QLatin1String("id")].toString(), name = step[QLatin1String("name")].toString();
            result.unnamed += step[QLatin1String("unnamed")].toInt();
            const auto state = step[QLatin1String("state")].toString(), reason = step[QLatin1String("reason")].toString();
            if (state == QLatin1String("failed")) {
                const auto advice = step[QLatin1String("advice")].toString();
                const auto why = sentence(reason); // the advice is a sentence of its own
                if (result.failed.isEmpty()) {
                    result.reason = why;
                    result.advice = advice;
                }
                result.failed << name;
                result.toFix << StepToFix{
                    .id = id, .name = name, .failed = true, .reason = why, .advice = advice, .error = step[QLatin1String("error")].toString()};
                mark(id, Kind::Failed, text("Not built: %1").arg(why) + u' ' + advice);
                mark(part, Kind::Failed, text("%1 needs attention").arg(name));
            } else if (state == QLatin1String("not_built") && step.contains(QLatin1String("because"))) {
                mark(id, Kind::NotBuilt, text("Not built, because %1 is off").arg(step[QLatin1String("because")].toString()));
            } else if (state == QLatin1String("not_built")) {
                mark(id, Kind::NotBuilt, text("Not built: waiting for %1").arg(step[QLatin1String("waitsFor")].toString()));
            } else if (state == QLatin1String("suppressed") && step.contains(QLatin1String("off"))) {
                result.marks.insert(id, offMark(step[QLatin1String("off")].toString()));
            } else if (state == QLatin1String("check")) {
                check(part, {.id = id, .name = name, .reason = sentence(reason), .advice = {}, .error = {}});
            } else if (state == QLatin1String("suppressed")) {
                mark(id, Kind::Suppressed, text("Suppressed · right-click to switch on"));
            }
        }
    }
    for (const auto &entry : all[QLatin1String("sketches")].toArray()) { // they have no body, and go on with what they knew last
        const auto sketch = entry.toObject();
        check(sketch[QLatin1String("part")].toString(), {.id = sketch[QLatin1String("id")].toString(), .name = sketch[QLatin1String("name")].toString(),
                                                         .reason = sentence(sketch[QLatin1String("reason")].toString()), .advice = {}, .error = {}});
    }
    result.toFix += toCheck;
    return result;
}

QIcon markIcon(Kind kind) { return QIcon(new MarkEngine(kind)); }

StepButton::StepButton(const QString &name, const QString &description) : m_description(description) {
    setText(name);
    setToolTip(description);
    setAutoRaise(true);
    setCheckable(true);
    whenScaled(*this, [this] {
        setMinimumHeight(scaled(24));
        setIconSize(scaled(QSize(14, 14)));
    });
}

void StepButton::setMark(const std::optional<StepMark> &mark) {
    if (m_mark == mark)
        return;
    m_mark = mark;
    setIcon(mark ? markIcon(mark->kind) : QIcon());
    setToolButtonStyle(mark ? Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly); // without an icon that one shows the text
    setToolTip(mark ? m_description + u'\n' + mark->text : m_description);
    setAccessibleDescription(mark ? mark->text : QString());
    auto letters = font();
    letters.setStrikeOut(mark && mark->kind == Kind::Suppressed);
    setFont(letters);
    if (mark && mark->kind == Kind::Off) { // off by its condition: the name in grey, not struck out (R-PRM-013 C4, C7)
        auto colours = palette();
        colours.setColor(QPalette::ButtonText, colours.color(QPalette::PlaceholderText));
        colours.setColor(QPalette::Text, colours.color(QPalette::PlaceholderText));
        setPalette(colours);
    } else {
        setPalette(QPalette()); // the colours of the window again, which follow the theme
    }
    update();
}

void StepButton::paintEvent(QPaintEvent *event) {
    QToolButton::paintEvent(event);
    QPainter painter(this);
    paintMarkFrame(painter);
}

void StepButton::paintMarkFrame(QPainter &painter) const {
    if (!m_mark || (m_mark->kind != Kind::Failed && m_mark->kind != Kind::NotBuilt))
        return;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    const double width = scaled(1.5);
    painter.setPen(QPen(colourOf(m_mark->kind, palette()), width, m_mark->kind == Kind::Failed ? Qt::SolidLine : Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(rect()).adjusted(width / 2, width / 2, -width / 2, -width / 2), scaled(3.0), scaled(3.0));
    painter.restore();
}
