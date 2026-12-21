#include "sketch_origin.h"

#include "cards.h"
#include "interface_scale.h"
#include "parameters.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "sketch_picks.h"
#include "sketch_rulers.h"
#include "value_dialog.h"
#include "value_field.h"

#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QDialog>
#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QList>
#include <QLabel>
#include <QLineEdit>
#include <QLineF>
#include <QMenu>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <utility>

using render::Vec2;

namespace {

constexpr double SAME = 1e-6; ///< Millimetres between points that are the same.

/** DLG-SKETCH-06: two fields for the point that a sketch counts from. A click elsewhere closes it, as Esc does, and changes nothing. */
class OriginDialog : public QDialog {
    Q_DECLARE_TR_FUNCTIONS(OriginDialog)
public:
    /** Takes the two values, and says why the project does not; a value that nobody changed comes as a number of millimetres. */
    using Apply = std::function<QString(const QJsonValue &x, const QJsonValue &y, const QJsonArray &create)>;

    OriginDialog(Project &project, const SketchState &sketch, Apply apply, const std::function<void()> &reset, QWidget &parent)
        : QDialog(&parent), m_apply(std::move(apply)), m_was{sketch.originAt().x, sketch.originAt().y} {
        nameScreenPart(*this, QLatin1StringView("DLG-SKETCH-06"), tr("Sketch origin"));
        setWindowTitle(tr("Sketch origin"));
        setAttribute(Qt::WA_DeleteOnClose);
        auto *layout = new QVBoxLayout(this);
        setScaledMargins(*layout, 14);
        setScaledSpacing(*layout, 10);
        auto *title = new QLabel(tr("Sketch origin"));
        auto bold = title->font();
        bold.setBold(true);
        title->setFont(bold);
        layout->addWidget(title);
        auto *caption = quietLabel(tr("Counts from the plane's 0,0 until you set one"));
        caption->setWordWrap(true);
        layout->addWidget(caption);
        auto *rows = new QGridLayout;
        setScaledSpacing(*rows, 8);
        rows->setColumnStretch(1, 1);
        for (std::size_t axis = 0; axis < 2; ++axis) {
            const auto name = axisName(sketch.place, axis);
            auto *field = m_fields[axis] = new ValueField(project);
            field->setObjectName(axis == 0 ? QLatin1StringView("DLG-SKETCH-06.E1") : QLatin1StringView("DLG-SKETCH-06.E2"));
            field->setLabel(tr("origin %1").arg(name));
            field->line()->setAccessibleName(name);
            field->setFormula(project.show(m_was[axis]).text);
            m_shown[axis] = field->formula();
            auto *label = new QLabel(name);
            label->setBuddy(field->line());
            rows->addWidget(label, int(axis), 0, Qt::AlignTop);
            rows->addWidget(field, int(axis), 1);
            connect(field, &ValueField::entered, this, &OriginDialog::finish);
        }
        layout->addLayout(rows);
        auto *putBack = new QPushButton(tr("Reset")), *done = new QPushButton(tr("Done"));
        nameScreenPart(*putBack, QLatin1StringView("DLG-SKETCH-06.E3"), tr("Reset the origin to the plane's 0,0"));
        nameScreenPart(*done, QLatin1StringView("DLG-SKETCH-06.E4"), tr("Done"));
        putBack->setAutoDefault(false);
        putBack->setEnabled(sketch.origin.has_value());
        done->setDefault(true);
        auto *row = new QHBoxLayout;
        row->addWidget(putBack);
        row->addStretch();
        row->addWidget(done);
        layout->addLayout(row);
        setScaledMinimumWidth(*this, 300);
        makeRoomToHit(*this);
        fitWhenScaled(*this, [this] { return naturalSize(*this); });
        for (auto *field : m_fields)
            closeOnEscape(*this, *field);
        connect(done, &QPushButton::clicked, this, &OriginDialog::finish);
        connect(putBack, &QPushButton::clicked, this, [this, reset] {
            reject();
            reset(); // it is deleted only later
        });
        m_fields[0]->setFocus();
        m_fields[0]->line()->selectAll();
    }

    void reject() override {
        for (auto *field : m_fields)
            field->blockSignals(true); // what was typed is not used when a line loses the focus
        QDialog::reject();
    }

    /** Goes up so far that all of it is on the screen, with the title bar that a system gives it once it is there. */
    void keepOnScreen() {
        const auto room = screen()->availableGeometry();
        if (const int below = frameGeometry().bottom() - room.bottom(); below > 0)
            move(x(), std::max(room.top(), y() - below));
    }

protected:
    bool event(QEvent *event) override {
        const bool isDone = QDialog::event(event);
        if (event->type() == QEvent::WindowDeactivate && isVisible() && !QApplication::activeModalWidget() && !QApplication::activePopupWidget())
            reject(); // but not for the question about a new name, or the menu of a field
        if (event->type() == QEvent::LayoutRequest && isVisible())
            if (const auto wanted = naturalSize(*this); wanted.height() > height()) { // a field says what its formula comes to below it
                resize(std::max(width(), wanted.width()), wanted.height());
                keepOnScreen();
            }
        return isDone;
    }

private:
    /** Uses what is in both fields, as one step; stays when one of them has no value, or the project takes none. */
    void finish() {
        for (auto *field : m_fields)
            if (!field->enter()) {
                field->line()->setFocus();
                return;
            }
        std::array<QJsonValue, 2> values;
        QList<NewParameter> create;
        std::array<bool, 2> isOther{};
        for (std::size_t axis = 0; axis < 2; ++axis) {
            const auto &formula = m_fields[axis]->formula();
            isOther[axis] = formula != m_shown[axis];
            values[axis] = isOther[axis] ? QJsonValue(bare(formula)) : QJsonValue(m_was[axis]); // the line may have fewer places
            for (const auto &one : m_fields[axis]->create())
                if (std::none_of(create.begin(), create.end(), [&](const NewParameter &known) { return known.name == one.name; }))
                    create << one;
        }
        if (!isOther[0] && !isOther[1])
            return reject();
        if (const auto why = m_apply(values[0], values[1], createArgument(create)); !why.isEmpty())
            m_fields[isOther[0] ? 0 : 1]->refuse(why);
        else
            reject();
    }

    Apply m_apply;
    std::array<double, 2> m_was;
    std::array<QString, 2> m_shown;
    std::array<ValueField *, 2> m_fields{};
};

} // namespace

SketchOrigin::SketchOrigin(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent)
    : QObject(parent), m_project(project), m_picks(picks), m_viewport(viewport) {}

SketchOrigin::~SketchOrigin() { delete m_dialog; }

void SketchOrigin::setSketch(const std::optional<SketchState> &sketch) {
    const bool isOther = !sketch || !m_sketch || sketch->id != m_sketch->id || sketch->origin != m_sketch->origin || sketch->place != m_sketch->place;
    m_sketch = sketch;
    if (m_dialog && isOther)
        m_dialog->reject();
}

SketchSight SketchOrigin::sight() const {
    return {m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place};
}

bool SketchOrigin::isOnMark(const QPointF &at) const { return QLineF(sight().seen(m_sketch->originAt()), at).length() <= scaled(REACH); }

/** The point that a click means: that of a shape, the origin, or the nearest crossing of the grid; nothing when the plane is seen from the side. */
std::optional<Vec2> SketchOrigin::pointAt(const QPointF &at) const {
    if (const auto item = m_picks.itemAt(at); item && !item->at.isEmpty())
        if (const auto place = placeOf(m_sketch->entities, item->entity, item->at))
            return place;
    const auto point = sight().under(at);
    if (!point)
        return {};
    return isOnMark(at) ? m_sketch->originAt() : m_crossingNear ? m_crossingNear(*point) : *point;
}

void SketchOrigin::addTo(QMenu &menu, const QPointF &at, const QPoint &point) {
    if (!m_sketch)
        return;
    const auto item = m_picks.itemAt(at);
    if (item && item->at.isEmpty() && !isOnMark(at))
        return; // a line or a curve, which is no point
    const auto place = pointAt(at);
    const auto now = m_sketch->originAt();
    menu.addSeparator();
    auto *here = menu.addAction(tr("Set origin here"), this, [this, place] {
        if (place)
            set(*place);
    });
    here->setObjectName(QStringLiteral("setOriginHere"));
    if (!place) {
        here->setText(tr("Set origin here · Turn the view to the sketch first"));
        here->setEnabled(false);
    } else if (std::hypot(place->x - now.x, place->y - now.y) < SAME) {
        here->setText(tr("Set origin here · It is here already"));
        here->setEnabled(false);
    }
    menu.addAction(tr("Set origin…"), this, [this, point] { ask(point); })->setObjectName(QStringLiteral("setOrigin"));
    if (m_sketch->origin && isOnMark(at))
        menu.addAction(tr("Reset origin"), this, &SketchOrigin::reset)->setObjectName(QStringLiteral("resetOrigin"));
}

void SketchOrigin::ask(const QPoint &point) {
    if (!m_sketch)
        return;
    delete m_dialog;
    auto *dialog = new OriginDialog(
        m_project, *m_sketch,
        [this](const QJsonValue &x, const QJsonValue &y, const QJsonArray &create) { return sendPoint(x, y, create) ? QString() : m_project.problem(); },
        [this] { reset(); }, m_viewport);
    m_dialog = dialog;
    showBeside(*dialog, point);
    dialog->keepOnScreen();
    dialog->activateWindow();
}

bool SketchOrigin::sendPoint(const QJsonValue &x, const QJsonValue &y, const QJsonArray &create) {
    QJsonObject args{{QStringLiteral("x"), x}, {QStringLiteral("y"), y}};
    if (!create.isEmpty())
        args.insert(QStringLiteral("create"), create);
    return send(args);
}

bool SketchOrigin::send(const QJsonObject &args) {
    if (!m_sketch)
        return false;
    auto all = args;
    all.insert(QStringLiteral("feature"), m_sketch->id);
    return m_project.execute(commandText(QStringLiteral("set_origin"), all, newId()));
}

void SketchOrigin::set(const Vec2 &point) {
    if (!sendPoint(point.x, point.y, {}))
        emit said(m_project.problem());
}

void SketchOrigin::reset() {
    if (!send({}))
        emit said(m_project.problem());
}
