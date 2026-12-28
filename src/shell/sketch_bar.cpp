#include "sketch_bar.h"

#include "interface_scale.h"
#include "picture_button.h"
#include "screen_part.h"
#include "sketch_rule_kinds.h"
#include "tool_bar.h"

#include <QAction>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QStringList>

#include <algorithm>
#include <iterator>
#include <utility>

namespace {

const char *const PROJECT_USE =
    QT_TRANSLATE_NOOP("SketchBar", "Copies edges of parts into the sketch, where they follow the part. Click an edge, or a face for all its edges.");
const char *const FROM_PART = "project_from_part"; ///< The other way of Project, which has no button of its own.
const char *const FROM_PART_USE = QT_TRANSLATE_NOOP("SketchBar", "Lists the named features of a part, such as its holes, to project them by name.");

/** The tools in their order, by the ID that names them in the app. What has no use is not built yet. */
struct Tool {
    const char *id, *name;
    const char *use = nullptr;
    QList<QKeySequence> keys = {};
};
const Tool TOOLS[] = {
    {"line", QT_TRANSLATE_NOOP("SketchBar", "Line"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws lines one after the other. A drag from the end of one draws an arc."), {Qt::Key_L}},
    {"rectangle", QT_TRANSLATE_NOOP("SketchBar", "Rectangle"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws a rectangle from two corners, or from its centre."), {Qt::Key_R, Qt::Key_Q}},
    {"circle", QT_TRANSLATE_NOOP("SketchBar", "Circle"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws a circle from its centre."), {Qt::Key_C}},
    {"arc", QT_TRANSLATE_NOOP("SketchBar", "Arc"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws an arc through three points, or from its centre."), {Qt::Key_A}},
    {"slot", QT_TRANSLATE_NOOP("SketchBar", "Slot"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws a slot from the centres of its ends."), {}},
    {"polygon", QT_TRANSLATE_NOOP("SketchBar", "Polygon"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws a shape with 3 to 64 equal sides."), {}},
    {"ellipse", QT_TRANSLATE_NOOP("SketchBar", "Ellipse"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws an ellipse from its centre."), {}},
    {"spline", QT_TRANSLATE_NOOP("SketchBar", "Spline"),
     QT_TRANSLATE_NOOP("SketchBar", "Draws a smooth curve through the points that you click."), {}},
    {"text", QT_TRANSLATE_NOOP("SketchBar", "Text"),
     QT_TRANSLATE_NOOP("SketchBar", "Writes a line of text whose outlines features can use."), {}},
    {"project", QT_TRANSLATE_NOOP("SketchBar", "Project"), PROJECT_USE, {}},
    {"offset", QT_TRANSLATE_NOOP("SketchBar", "Offset"),
     QT_TRANSLATE_NOOP("SketchBar", "Copies lines, arcs or a circle at a distance that stays the same."), {Qt::Key_O}},
    {"trim", QT_TRANSLATE_NOOP("SketchBar", "Trim"),
     QT_TRANSLATE_NOOP("SketchBar", "Removes the piece under the pointer. Holding T does the same with any tool; with Shift an end goes on to the next curve."), {}},
    {"fillet", QT_TRANSLATE_NOOP("SketchBar", "Fillet"),
     QT_TRANSLATE_NOOP("SketchBar", "Rounds a corner of two lines or arcs."), {}},
    {"mirror", QT_TRANSLATE_NOOP("SketchBar", "Mirror"),
     QT_TRANSLATE_NOOP("SketchBar", "Copies shapes to the other side of a line, where they follow the originals."), {}},
    {"pattern", QT_TRANSLATE_NOOP("SketchBar", "Sketch pattern")},
    {"construction", QT_TRANSLATE_NOOP("SketchBar", "Construction"),
     QT_TRANSLATE_NOOP("SketchBar", "Makes the selected shapes dashed helpers that bound no area, or normal again."), {Qt::Key_X}},
    {"dimension", QT_TRANSLATE_NOOP("SketchBar", "Dimension"),
     QT_TRANSLATE_NOOP("SketchBar", "Gives what you click its size: a line, a circle, or the distance or angle between two shapes."), {Qt::Key_D}},
    {"constrain", QT_TRANSLATE_NOOP("SketchBar", "Constrain"),
     QT_TRANSLATE_NOOP("SketchBar", "Gives the selected shapes a rule that they keep, such as Parallel. Space in the view lists those that fit."), {}},
};

/** The button that ends a sketch: with a check mark, and a green border that only adds to it. */
class FinishButton : public PictureButton {
public:
    explicit FinishButton(const QString &text) : PictureButton(text, &FinishButton::drawCheck, nullptr) {}

protected:
    void paintEvent(QPaintEvent *event) override {
        PictureButton::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(green(palette()), scaled(2.0)));
        const double inside = scaled(1.0);
        painter.drawRoundedRect(QRectF(rect()).adjusted(inside, inside, -inside, -inside), scaled(3.0), scaled(3.0));
    }

private:
    static QColor green(const QPalette &palette) { return QColor(palette.window().color().lightness() < 128 ? 0x6fd08c : 0x2e7d32); }
    static void drawCheck(QPainter &painter, const QPalette &palette) {
        painter.setPen(QPen(green(palette), 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(QPolygonF{{4, 10.5}, {8.4, 15}, {16, 5.5}});
    }
};

} // namespace

SketchBar::SketchBar(QWidget *parent) : QWidget(parent), m_strip(new ToolStrip), m_finish(new FinishButton(tr("Finish sketch"))) {
    setObjectName(QStringLiteral("sketchBar"));
    nameScreenPart(*m_strip, QLatin1StringView("SCR-SKETCH-01.E1"), tr("Sketch toolbar"));
    nameScreenPart(*m_finish, QLatin1StringView("SCR-SKETCH-01.E2"), tr("Finish sketch"));
    m_finish->setToolTip(tr("Goes back to the model. Enter and Esc in the view do the same."));
    ToolStrip::Section all;
    for (const auto &tool : TOOLS) {
        const auto name = tr(tool.name);
        auto *action = new QAction(QLatin1String(tool.id) == QLatin1String("constrain") ? tr("%1 ▾").arg(name) : name, this);
        action->setObjectName(QLatin1String("sketch-") + QLatin1String(tool.id));
        all.actions << action;
        if (!tool.use) {
            action->setToolTip(tr("%1 comes in a later version").arg(name));
            action->setEnabled(false);
            continue;
        }
        QStringList keys;
        for (const auto &key : tool.keys)
            keys << key.toString(QKeySequence::NativeText);
        action->setToolTip(keys.isEmpty() ? tr("%1\n%2").arg(name, tr(tool.use))
                                          : tr("%1 (%2)\n%3").arg(name, keys.join(tr(" or ")), tr(tool.use)));
        action->setShortcuts(tool.keys);
        addAction(action); // so that its keys work while the button is behind "More"
        const auto id = QString(QLatin1String(tool.id));
        if (id == QLatin1String("construction")) {
            m_construction = action;
            connect(action, &QAction::triggered, this, &SketchBar::constructionWanted);
            continue;
        }
        if (id == QLatin1String("constrain")) {
            makeRules(*action);
            continue;
        }
        action->setCheckable(true);
        m_tools << action;
        connect(action, &QAction::triggered, this, [this, id] { emit toolWanted(id); });
        if (id == QLatin1String("project"))
            makeProjectMenu(*action);
    }
    showTool({}, false);
    m_strip->setTools({all}, nullptr);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 6, 0, 6, 0);
    setScaledSpacing(*layout, 8);
    layout->addWidget(m_strip, 1);
    layout->addWidget(m_finish);
    connect(m_finish, &QPushButton::clicked, this, &SketchBar::finishWanted);
    whenScaled(*this, [this] { useFont(); });
}

/** Makes the menu, and the keys of the rules. These always work, as a rule that does not fit says what it needs (R-SKT-019 C7). */
void SketchBar::makeRules(QAction &constrain) {
    m_rules = new QMenu(this);
    m_rules->setObjectName(QStringLiteral("DLG-SKETCH-02.E2"));
    m_rules->setToolTipsVisible(true);
    constrain.setMenu(m_rules);
    for (const auto &kind : ruleKinds()) {
        const auto want = [this, id = kind.id] { emit ruleWanted(id); };
        const auto key = kind.key.toString(QKeySequence::NativeText);
        auto *entry = m_rules->addAction(key.isEmpty() ? kind.name : kind.name + QLatin1Char('\t') + key, this, want);
        entry->setObjectName(QLatin1String("constrain-") + kind.id);
        if (key.isEmpty())
            continue;
        auto *action = new QAction(kind.name, this);
        action->setObjectName(QLatin1String("rule-key-") + kind.id);
        action->setShortcut(kind.key);
        action->setAutoRepeat(false);
        connect(action, &QAction::triggered, this, want);
        addAction(action);
    }
    showFitting({});
    connect(m_rules, &QMenu::aboutToShow, this, &SketchBar::menuOpens);
}

/**
 * Project ▸ Edges and faces, or ▸ From part (R-SKT-037 C3, DLG-SKETCH-04.I1). A click on the button is still the first; the small arrow
 * beside it opens the menu, and behind "More" the menu is a submenu.
 */
void SketchBar::makeProjectMenu(QAction &project) {
    auto *menu = new QMenu(this);
    menu->setObjectName(QStringLiteral("projectMenu"));
    menu->setToolTipsVisible(true);
    auto *edges = menu->addAction(tr("Edges and faces"), this, [this] { emit toolWanted(QStringLiteral("project")); });
    edges->setObjectName(QStringLiteral("project-edges"));
    edges->setToolTip(tr(PROJECT_USE));
    auto *fromPart = menu->addAction(tr("From part"), this, [this] { emit toolWanted(QLatin1String(FROM_PART)); });
    fromPart->setObjectName(QStringLiteral("project-from-part"));
    fromPart->setToolTip(tr(FROM_PART_USE));
    project.setMenu(menu);
    project.setProperty(ToolStrip::CLICK_TOO, true);
}

void SketchBar::showFitting(const QStringList &rules) {
    QPalette colours; // the app's, with a grey that can be read
    for (const auto role : {QPalette::Text, QPalette::ButtonText, QPalette::WindowText})
        colours.setColor(QPalette::Disabled, role, colours.color(QPalette::Active, QPalette::PlaceholderText));
    m_rules->setPalette(colours);
    for (const auto &kind : ruleKinds()) {
        auto *entry = m_rules->findChild<QAction *>(QLatin1String("constrain-") + kind.id);
        const bool fits = rules.contains(kind.id);
        entry->setEnabled(fits);
        entry->setToolTip(fits ? kind.does : tr("Select %1").arg(kind.needs));
    }
}

QList<SearchEntry> SketchBar::searchEntries(bool isOpen) const {
    QList<SearchEntry> entries;
    const auto add = [&](const QString &id, const QString &name, const QString &line, const QString &key) {
        SearchEntry entry;
        entry.id = id;
        entry.name = isOpen ? name : tr("%1 in a sketch").arg(name); // the model has a Fillet too, which comes first then
        entry.line = line;
        entry.key = key;
        entry.isHere = isOpen;
        if (isOpen)
            entry.place = tr("Sketch");
        else
            entry.reason = tr("Open a sketch first");
        entries << entry;
    };
    for (const auto &tool : TOOLS)
        if (const auto id = QLatin1String(tool.id); tool.use && id != QLatin1String("construction") && id != QLatin1String("constrain"))
            add(QLatin1String("sketch-") + id, tr(tool.name), tr(tool.use), tool.keys.value(0).toString(QKeySequence::NativeText));
    add(QLatin1String("sketch-") + QLatin1String(FROM_PART), tr("Project from part"), tr(FROM_PART_USE), {});
    for (const auto &kind : ruleKinds())
        add(QLatin1String("constrain-") + kind.id, kind.name, kind.does, kind.key.toString(QKeySequence::NativeText));
    return entries;
}

void SketchBar::use(const QString &entry) {
    if (const auto rule = QLatin1String("constrain-"); entry.startsWith(rule))
        emit ruleWanted(entry.mid(rule.size()));
    else
        emit toolWanted(entry.mid(QLatin1String("sketch-").size()));
}

void SketchBar::showTool(const QString &tool, bool isSelected) {
    const auto shown = tool == QLatin1String(FROM_PART) ? QStringLiteral("project") : tool; // one of its two ways
    for (auto *action : std::as_const(m_tools))
        action->setChecked(action->objectName() == QLatin1String("sketch-") + shown);
    const auto &use = *std::find_if(std::begin(TOOLS), std::end(TOOLS), [](const Tool &one) { return QLatin1String(one.id) == QLatin1String("construction"); });
    m_construction->setEnabled(isSelected);
    const auto key = use.keys.first().toString(QKeySequence::NativeText);
    m_construction->setToolTip(tr("%1 (%2)\n%3").arg(tr(use.name), key, isSelected ? tr(use.use) : tr("Select lines or curves first")));
}

void SketchBar::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange)
        useFont();
}

/** Has the letters and the height of the Model toolbar, so that the view stays where it is when one replaces the other. */
void SketchBar::useFont() {
    auto font = m_strip->font();
    font.setPointSizeF(this->font().pointSizeF());
    m_strip->setFont(font);
    setFixedHeight(toolBarHeight(fontMetrics()));
}

LostFaceBanner::LostFaceBanner(QWidget *parent) : QFrame(parent) {
    setObjectName(QStringLiteral("lostFaceBanner")); // SCR-SKETCH-01.S7
    setAccessibleName(tr("This sketch lost its face"));
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    auto *text = new QLabel(tr("This sketch lost its face"));
    text->setObjectName(QStringLiteral("lostFace"));
    text->setWordWrap(true);
    auto bold = text->font();
    bold.setBold(true);
    text->setFont(bold);
    auto *pick = new QPushButton(tr("Pick a new face"));
    pick->setObjectName(QStringLiteral("pickNewFace"));
    pick->setFocusPolicy(Qt::TabFocus);
    pick->setToolTip(tr("Then click a flat face. The sketch moves there as it is."));
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 8, 4, 8, 4);
    setScaledSpacing(*layout, 8);
    layout->addWidget(text, 1);
    layout->addWidget(pick);
    connect(pick, &QPushButton::clicked, this, &LostFaceBanner::pickWanted);
}
