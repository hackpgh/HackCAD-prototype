#include "cutout_panel.h"

#include "length_field.h"
#include "port_rows.h"
#include "project.h"
#include "screen_part.h"
#include "stock_facts.h"
#include "theme.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QScopedValueRollback>
#include <QSignalBlocker>

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;
using operation_panel::addChoice;
using operation_panel::textsIn;

namespace {

constexpr int ID = Qt::UserRole;
constexpr double NEARLY = 0.005; ///< Less than this is level, in mm.
const QString AROUND_CAP = u"0.4 mm"_s, AROUND_PICTURE = u"0 mm"_s; ///< The clearance to start from.

QString degrees(double angle) { return QLocale().toString(angle, 'f', 1); }

/** A text in a colour of its own, or in that of the window for an invalid one. */
void showIn(WrappedLabel &label, const QString &text, const QColor &colour = {}) {
    auto palette = label.parentWidget()->palette();
    if (colour.isValid())
        palette.setColor(QPalette::WindowText, colour);
    label.setPalette(palette);
    label.showText(text);
}

} // namespace

CutoutPanel::CutoutPanel(Project &project, QWidget *parent)
    : StockedPanel(project, parent, false), m_controls(operation_panel::rowList(u"cutoutControls"_s, tr("Controls of the board"))),
      m_cross(new QCheckBox(tr("One cap for the whole D-pad"))), m_tilt(new QDoubleSpinBox), m_all(new QPushButton(tr("Use this size for all round caps without one"))), m_measure(new QPushButton(tr("Measure my display"))),
      m_section(new CapSection), m_ports(new PortRows(project, u"cutoutPorts"_s, this)), m_into(new WrappedLabel), m_none(new WrappedLabel), m_about(new WrappedLabel),
      m_sizes(new WrappedLabel), m_above(new WrappedLabel), m_travel(new WrappedLabel), m_checked(new WrappedLabel) {
    auto &what = addGroup(tr("Openings for"), "DLG-ELEC-04.E7"_L1);
    m_from = addChoice(what, u"cutoutFrom"_s, tr("Openings for"), tr("The buttons, switches and sticks on a board, its ports, or the pictures of its displays"),
                       {{tr("From board"), u"controls"_s}, {tr("Ports"), u"ports"_s}, {tr("Displays"), u"displays"_s}});
    m_board = addChoice(what, u"cutoutBoard"_s, tr("Board"), tr("The board that lies under the shell"), {});
    m_board->setPlaceholderText(tr("Pick a board"));
    m_board->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // neither these words nor a long name widen the panel
    showsWordsFrom(*m_board, WordsFrom::data);
    m_into->setObjectName(u"cutoutShell"_s);
    what.addRow(tr("Shell"), m_into);

    m_controlGroup = &addGroup(tr("Controls of the board"), "DLG-ELEC-04.E1"_L1);
    m_controls->setToolTip(tr("Each ticked row is an opening. Click a row to type its cap and to see the section"));
    m_controlGroup->addRow(m_controls);
    m_none->setObjectName(u"cutoutNone"_s);
    m_controlGroup->addRow(m_none);
    nameScreenPart(*m_measure, "DLG-ELEC-04.E11"_L1, m_measure->text());
    m_measure->setToolTip(tr("For a display that the library does not know: seven readings with a calliper"));
    connect(m_measure, &QPushButton::clicked, this, &CutoutPanel::measureWanted);
    m_controlGroup->addRow(m_measure);
    m_cross->setObjectName(u"cutoutCross"_s);
    m_cross->setToolTip(tr("A D-pad is one cap in the shape of a cross on four switches. Untick this when each switch has a button of its own"));
    m_controlGroup->addRow(m_cross);
    addCapFields();

    auto &clearance = addGroup(tr("Clearance"), "DLG-ELEC-04.E2"_L1);
    lengths().add(clearance, u"clearance"_s, tr("Clearance: cap size +"), tr("clearance of the caps"), tr("How much wider than its cap each opening is, over the full width"));
    m_clearanceName = qobject_cast<QLabel *>(clearance.itemAt(0, QFormLayout::LabelRole)->widget());
    auto &chamfer = addGroup(tr("Chamfer"), "DLG-ELEC-04.E3"_L1);
    lengths().add(chamfer, u"chamfer"_s, tr("Chamfer:"), tr("chamfer of the openings"), tr("A bevel around the outer edge of each opening; 0 for none"));

    m_stackGroup = &addGroup(tr("Stack-up"), "DLG-ELEC-04.E4"_L1);
    m_about->setObjectName(u"cutoutAbout"_s);
    auto bold = m_about->font();
    bold.setBold(true);
    m_about->setFont(bold);
    m_stackGroup->addRow(m_about);
    m_stackGroup->addRow(m_section);
    m_sizes->setObjectName(u"cutoutSizes"_s);
    m_stackGroup->addRow(m_sizes);
    m_above->setObjectName(u"cutoutAbove"_s);
    m_stackGroup->addRow(m_above);
    m_travelGroup = &addGroup(tr("Stick travel"), "DLG-ELEC-04.E5"_L1);
    m_travel->setObjectName(u"cutoutTravel"_s);
    m_travelGroup->addRow(tr("Stick travel:"), m_travel);

    m_portGroup = &addGroup(tr("Openings"), "DLG-ELEC-04.E9"_L1);
    m_portGroup->addRow(&m_ports->list());

    auto &facts = addGroup(tr("What is checked"), "DLG-ELEC-04.E10"_L1);
    m_checked->setObjectName(u"cutoutChecked"_s);
    facts.addRow(m_checked);
    addFoot("cutout"_L1);

    m_ofControls = {m_controlGroup->parentWidget(), m_capGroup->parentWidget(), clearance.parentWidget(), chamfer.parentWidget(), m_stackGroup->parentWidget()};
    connect(m_from, &QComboBox::currentIndexChanged, this, [this] {
        changeKind();
        emit edited();
    });
    connect(m_board, &QComboBox::currentIndexChanged, this, [this] {
        suitKind();
        emit edited();
    });
    connect(m_ports, &PortRows::edited, this, &CutoutPanel::edited);
    connect(m_ports, &PortRows::pointedChanged, this, &CutoutPanel::currentChanged);
    connect(m_controls, &QListWidget::itemChanged, this, [this](const QListWidgetItem *item) {
        if (!m_loads)
            tick(item->data(ID).toString(), item->checkState() == Qt::Checked);
    });
    connect(m_controls, &QListWidget::currentRowChanged, this, [this] {
        if (m_loads)
            return;
        showCap();
        showSection();
        settle();
        emit currentChanged();
    });
    connect(m_cross, &QCheckBox::toggled, this, &CutoutPanel::setCross);
    connect(m_all, &QPushButton::clicked, this, &CutoutPanel::useForAll);
    connect(this, &ToolPanel::edited, this, &CutoutPanel::showSection); // at once, before the core answers
    reset();
}

void CutoutPanel::addCapFields() {
    m_capGroup = &addGroup(tr("Cap"), "DLG-ELEC-04.E8"_L1);
    m_shape = addChoice(*m_capGroup, u"capShape"_s, tr("Cap"), tr("The shape of the opening follows the cap"),
                        {{tr("Round"), u"round"_s}, {tr("Cross"), u"cross"_s}, {tr("Stick"), u"stick"_s}});
    connect(m_shape, &QComboBox::currentIndexChanged, this, [this] { setCap(u"shape"_s, m_shape->currentData().toString()); });
    const auto add = [this](const QString &key, const QString &label, const QString &tip) {
        auto *field = new LengthField(m_project);
        field->setObjectName(u"cap-"_s + key);
        field->setAccessibleName(label);
        field->explain(tip);
        auto *name = new QLabel(label);
        name->setBuddy(field);
        m_capGroup->addRow(name, field);
        m_capFields.append({key, field});
        connect(field, &LengthField::lengthChanged, this, [this, key](double length) { setCap(key, length); });
    };
    add(u"size"_s, tr("Size"), tr("The diameter of the cap, or the length of a cross, measured on the cap"));
    add(u"arm"_s, tr("Arm width"), tr("How wide the arms of the cross are"));
    add(u"height"_s, tr("Height"), tr("From the top of the switch to the top of the cap when it is pushed on"));
    add(u"neck"_s, tr("Neck"), tr("The diameter of the stick under its cap"));
    add(u"thick"_s, tr("Cap thickness"), tr("From the lower edge of the cap to its top"));
    add(u"pivot"_s, tr("Pivot height"), tr("How high above the board the point is about which the stick tilts; see its data sheet"));
    m_tilt->setObjectName(u"cap-tilt"_s);
    m_tilt->setRange(0, 89);
    m_tilt->setDecimals(1);
    m_tilt->setSuffix(tr("°"));
    m_tilt->setSpecialValueText(tr("Not known"));
    m_tilt->setToolTip(tr("How far the stick tilts from upright to one side; see its data sheet"));
    auto *tilt = new QLabel(tr("Full tilt"));
    tilt->setBuddy(m_tilt);
    m_capGroup->addRow(tilt, m_tilt);
    connect(m_tilt, &QDoubleSpinBox::valueChanged, this, [this](double degrees) { setCap(u"tilt"_s, degrees > 0 ? QJsonValue(degrees) : QJsonValue()); });
    m_all->setObjectName(u"capForAll"_s);
    m_capGroup->addRow(m_all);
}

void CutoutPanel::reset() {
    load({}, {});
    m_isNew = true;
    showStep(false);
}

void CutoutPanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    sizes().load(settings, formulas);
    const auto clearance = settings["from"_L1] == "displays"_L1 ? AROUND_PICTURE : AROUND_CAP;
    for (const auto &[key, value] : {std::pair{u"clearance"_s, clearance}, {u"chamfer"_s, u"0.6 mm"_s}})
        if (!settings.contains(key))
            sizes().start(key, value, value);
    m_caps = settings["caps"_L1].toArray();
    m_off = textsIn(settings["off"_L1]);
    m_rows = {};
    m_pad.clear();
    m_isNew = false;
    {
        const QSignalBlocker from(m_from), board(m_board);
        m_from->setCurrentIndex(qMax(0, m_from->findData(settings["from"_L1].toString())));
        m_board->clear();
        m_controls->clear();
        if (const auto feature = settings["board"_L1].toString(); !feature.isEmpty()) { // its name comes with the first answer
            m_board->addItem(feature, feature);
            m_board->setCurrentIndex(0);
        }
    }
    m_shell = settings["body"_L1].toString();
    m_ports->load(isForPorts() ? m_off : QStringList(), textsIn(settings["notches"_L1]));
    showStep(true);
    showPreview({});
}

QString CutoutPanel::chosenBoard() const { return m_board->currentData().toString(); }

void CutoutPanel::setBoard(const QString &feature) { m_board->setCurrentIndex(feature.isEmpty() ? -1 : m_board->findData(feature)); }

void CutoutPanel::setShell(const QString &body) {
    m_shell = body;
    showShell();
}

bool CutoutPanel::isForPorts() const { return m_from->currentData().toString() == "ports"_L1; }

bool CutoutPanel::isForDisplays() const { return m_from->currentData().toString() == "displays"_L1; }

LengthField *CutoutPanel::capField(const QString &key) const {
    const auto found = std::ranges::find(m_capFields, key, &CapField::key);
    return found == m_capFields.end() ? nullptr : found->field;
}

QJsonObject CutoutPanel::arguments() const {
    auto args = sizes().arguments();
    args.insert(u"body"_s, m_shell);
    args.insert(u"board"_s, chosenBoard());
    args.insert(u"from"_s, m_from->currentData().toString());
    args.insert(u"caps"_s, m_caps);
    args.insert(u"off"_s, QJsonArray::fromStringList(isForPorts() ? m_ports->off() : m_off));
    args.insert(u"notches"_s, QJsonArray::fromStringList(m_ports->notches()));
    return args;
}

QString CutoutPanel::current() const {
    const auto *item = m_controls->currentItem();
    return item && !isForPorts() ? item->data(ID).toString() : QString();
}

QJsonObject CutoutPanel::row() const {
    const auto id = current();
    for (const auto &one : m_rows)
        if (!id.isEmpty() && one["id"_L1].toString() == id)
            return one.toObject();
    return {};
}

qsizetype CutoutPanel::capOf(const QString &control) const {
    for (qsizetype i = 0; i < m_caps.size(); ++i)
        if (textsIn(m_caps[i]["controls"_L1]).contains(control))
            return i;
    return -1;
}

void CutoutPanel::tick(const QString &id, bool on) {
    for (const auto &one : std::as_const(m_rows))
        if (one["id"_L1].toString() == id)
            for (const auto &control : textsIn(one["controls"_L1])) {
                m_off.removeAll(control);
                if (!on)
                    m_off << control;
            }
    emit edited();
}

/** Changes the cap of the control that is shown, or gives it one. */
void CutoutPanel::setCap(const QString &key, const QJsonValue &value) {
    const auto of = row();
    if (m_loads || of.isEmpty())
        return;
    const auto index = capOf(of["id"_L1].toString());
    auto cap = index < 0 ? QJsonObject{{u"controls"_s, of["controls"_L1]}, {u"shape"_s, of["shape"_L1]}} : m_caps[index].toObject();
    if (value.isNull())
        cap.remove(key);
    else
        cap.insert(key, value);
    if (index < 0)
        m_caps.append(cap);
    else
        m_caps[index] = cap;
    if (key == "shape"_L1)
        showCap();
    emit edited();
}

void CutoutPanel::useForAll() {
    const auto of = row();
    for (const auto &one : std::as_const(m_rows)) {
        const auto id = one["id"_L1].toString();
        if (one["shape"_L1] != "round"_L1)
            continue;
        const auto index = capOf(id);
        auto cap = index < 0 ? QJsonObject{{u"controls"_s, one["controls"_L1]}, {u"shape"_s, u"round"_s}} : m_caps[index].toObject();
        if (cap.contains("size"_L1))
            continue;
        for (const auto &key : {u"size"_s, u"height"_s})
            if (of.contains(key) && !cap.contains(key))
                cap.insert(key, of[key]);
        if (index < 0)
            m_caps.append(cap);
        else
            m_caps[index] = cap;
    }
    emit edited();
}

void CutoutPanel::setCross(bool one) {
    for (qsizetype i = m_caps.size() - 1; i >= 0; --i)
        if (std::ranges::any_of(textsIn(m_caps[i]["controls"_L1]), [this](const auto &id) { return m_pad.contains(id); }))
            m_caps.removeAt(i);
    if (one)
        m_caps.append(QJsonObject{{u"controls"_s, QJsonArray::fromStringList(m_pad)}, {u"shape"_s, u"cross"_s}});
    emit edited();
}

double CutoutPanel::live(const QString &key) const {
    const auto typed = m_project.readLength(sizes().field(key)->liveFormula());
    return typed.value_or(m_preview[key].toDouble());
}

void CutoutPanel::showBoards(const QJsonArray &boards) {
    m_boards = boards;
    const QSignalBlocker quiet(m_board);
    const auto was = chosenBoard();
    m_board->clear();
    for (const auto &board : boards)
        m_board->addItem(board["name"_L1].toString(), board["feature"_L1].toString());
    setBoard(was);
}

QString CutoutPanel::words(const QJsonObject &row) const {
    const auto name = row["name"_L1].toString(), state = row["state"_L1].toString();
    if (state == "size"_L1)
        return tr("%1 · Type the cap size.", "a control of a board").arg(name);
    if (state == "none"_L1)
        return tr("%1 · the shell is not over it", "a control of a board").arg(name);
    if (state == "off"_L1)
        return name;
    if (row.contains("wall"_L1))
        return tr("%1 · only %2 to %3", "a control, the wall between two openings, the other control").arg(name, lengthWords(m_project, row["wall"_L1].toDouble()), row["nearest"_L1].toString());
    const auto above = row["above"_L1];
    if (above.isDouble() && above.toDouble() <= NEARLY)
        return above.toDouble() < -NEARLY ? tr("%1 · %2 below the case", "a control, and a length").arg(name, lengthWords(m_project, -above.toDouble())) : tr("%1 · level with the case").arg(name);
    if (row["beside"_L1].toBool())
        return tr("%1 · reaches over an edge or into another hole").arg(name);
    const double more = m_preview["clearance"_L1].toDouble();
    if (row["shape"_L1] == "window"_L1)
        return tr("%1 · window %2 × %3", "a display, and two lengths").arg(name, lengthWords(m_project, row["size"_L1].toDouble() + more), lengthWords(m_project, row["arm"_L1].toDouble() + more));
    return tr("%1 · opening %2", "a control, and a length").arg(name, lengthWords(m_project, row["size"_L1].toDouble() + more));
}

void CutoutPanel::showControls(const QJsonArray &rows) {
    const QScopedValueRollback loads(m_loads, true);
    const auto was = current();
    m_rows = rows;
    m_controls->clear();
    int row = 0;
    for (const auto &value : rows) {
        const auto one = value.toObject();
        auto *item = new QListWidgetItem(words(one), m_controls);
        item->setData(ID, one["id"_L1].toString());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(one["on"_L1].toBool() ? Qt::Checked : Qt::Unchecked);
        const auto above = one["above"_L1];
        if (one["on"_L1].toBool() && (one["state"_L1] != "opening"_L1 || one.contains("wall"_L1) || one["beside"_L1].toBool() || (above.isDouble() && above.toDouble() <= NEARLY)))
            item->setForeground(checkColour(palette()));
        if (one["id"_L1].toString() == was)
            row = m_controls->count() - 1;
    }
    m_controls->setCurrentRow(rows.isEmpty() ? -1 : row);
    m_controls->setVisible(!rows.isEmpty());
    operation_panel::fitRows(*m_controls);
}

/** Puts the cap of the control that is shown into the fields. */
void CutoutPanel::showCap() {
    const QScopedValueRollback loads(m_loads, true);
    const auto of = row();
    const auto index = capOf(of["id"_L1].toString());
    const auto cap = index < 0 ? QJsonObject() : m_caps[index].toObject();
    const auto shape = index < 0 ? of["shape"_L1].toString() : cap["shape"_L1].toString();
    m_shape->setCurrentIndex(qMax(0, m_shape->findData(shape)));
    for (const auto &[key, field] : std::as_const(m_capFields)) {
        if (!field->hasFocus() || field->length() != cap[key].toDouble()) {
            if (cap.contains(key)) {
                field->showExactly();
                field->setLength(cap[key].toDouble());
            } else {
                field->showNone();
            }
        }
        const bool isOfStick = key == "neck"_L1 || key == "thick"_L1 || key == "pivot"_L1;
        m_capGroup->setRowVisible(field, key == "arm"_L1 ? shape == "cross"_L1 : !isOfStick || shape == "stick"_L1);
    }
    m_tilt->setValue(cap["tilt"_L1].toDouble());
    m_capGroup->setRowVisible(m_tilt, shape == "stick"_L1);
    m_capGroup->setRowVisible(m_all, shape == "round"_L1 && cap.contains("size"_L1) && std::ranges::any_of(m_rows, [](const auto &one) { return one["shape"_L1] == "round"_L1 && !one.toObject().contains("size"_L1); }));
    m_capGroup->parentWidget()->setVisible(!isForPorts() && !isForDisplays() && !of.isEmpty());
}

/** The section for what the fields say now: only how far a stick tilts waits for the core. */
void CutoutPanel::showSection() {
    const auto of = row();
    const bool isOpening = !isForPorts() && !isForDisplays() && of["state"_L1] == "opening"_L1;
    m_stackGroup->parentWidget()->setVisible(isOpening);
    m_travelGroup->parentWidget()->setVisible(isOpening && of["shape"_L1] == "stick"_L1);
    if (!isOpening)
        return;
    const auto index = capOf(of["id"_L1].toString());
    const auto cap = index < 0 ? QJsonObject() : m_caps[index].toObject();
    const auto known = [](const QJsonValue &value) { return value.isDouble() ? std::optional(value.toDouble()) : std::nullopt; };
    const bool isStick = cap["shape"_L1] == "stick"_L1;
    const double size = cap["size"_L1].toDouble(of["size"_L1].toDouble());
    const CapStack stack{.control = known(of["control"_L1]), .height = known(cap["height"_L1]), .neck = isStick ? known(cap["neck"_L1]) : std::nullopt,
                         .thick = isStick ? known(cap["thick"_L1]) : std::nullopt, .size = size, .opening = size + live(u"clearance"_s), .chamfer = live(u"chamfer"_s),
                         .inside = of["inside"_L1].toDouble(), .outside = of["outside"_L1].toDouble()};
    const auto text = [this](double length) { return lengthWords(m_project, length); };
    m_about->showText(tr("Stack-up · %1", "a control of a board").arg(of["name"_L1].toString()));
    const auto words = stack.control ? tr("Switch %1 · cap %2 · opening %3").arg(text(*stack.control), text(size), text(stack.opening))
                                     : tr("Cap %1 · opening %2").arg(text(size), text(stack.opening));
    m_sizes->showText(words);
    const auto amber = checkColour(palette());
    QString stands;
    bool isWrong = true;
    if (const auto above = stack.above(); !stack.control)
        stands = tr("The height of this control is not known, so nobody can say whether its cap reaches out of the case.");
    else if (!above)
        stands = tr("Type the height of the cap to see whether it stands out of the case.");
    else if (*above < -NEARLY)
        stands = tr("The cap is %1 below the case. Use a taller cap or a thinner shell.").arg(text(-*above));
    else if (*above <= NEARLY)
        stands = tr("The cap is level with the case. Use a taller cap or a thinner shell.");
    else {
        stands = tr("Cap stands %1 above the case").arg(text(*above));
        isWrong = false;
    }
    if (of["curved"_L1].toBool())
        stands += u' ' + tr("The case is not level here: this is for its highest place.");
    showIn(*m_above, stands, isWrong ? amber : QColor());
    m_section->show(stack, words + u". "_s + stands);

    const auto touches = known(of["touches"_L1]);
    const double tilt = cap["tilt"_L1].toDouble();
    if (!touches)
        showIn(*m_travel, tr("Type the height, neck, cap thickness, pivot and full tilt of the stick to check it."), amber);
    else if (*touches >= tilt)
        showIn(*m_travel, tr("✓ Full travel"), rightColour(palette()));
    else
        showIn(*m_travel, tr("The stick touches the case at %1°, and it tilts %2°. Use a larger opening.").arg(degrees(*touches), degrees(tilt)), amber);
}

void CutoutPanel::showKind() {
    const bool isPorts = isForPorts();
    for (auto *group : std::as_const(m_ofControls))
        group->setVisible(!isPorts);
    m_portGroup->parentWidget()->setVisible(isPorts);
    const bool isWindow = isForDisplays();
    m_controls->setAccessibleName(isWindow ? tr("Displays of the board") : tr("Controls of the board"));
    m_controls->setToolTip(isWindow ? tr("Each ticked row is a window as large as the picture of a display, in the place of the picture")
                                    : tr("Each ticked row is an opening. Click a row to type its cap and to see the section"));
    m_controlGroup->setRowVisible(m_measure, isWindow);
    m_clearanceName->setText(isWindow ? tr("Clearance: picture +") : tr("Clearance: cap size +"));
    sizes().field(u"clearance"_s)->setAccessibleName(isWindow ? tr("clearance around the picture") : tr("clearance of the caps"));
    showCap();
    showSection();
}

/** The clearance of the other kind of opening goes, when nobody typed it. */
void CutoutPanel::changeKind() {
    const auto was = isForDisplays() ? AROUND_CAP : AROUND_PICTURE, now = isForDisplays() ? AROUND_PICTURE : AROUND_CAP;
    if (!isForPorts() && sizes().field(u"clearance"_s)->liveFormula() == was)
        sizes().start(u"clearance"_s, now, now);
    showControls({}); // those of the other kind
    showKind();
}

/** A board with displays and nothing else that can have an opening is one for windows. */
void CutoutPanel::suitKind() {
    for (const auto &board : std::as_const(m_boards))
        if (board["feature"_L1].toString() == chosenBoard() && board["displays"_L1].toInt() > 0 && board["controls"_L1].toInt() == 0 && board["ports"_L1].toInt() == 0)
            m_from->setCurrentIndex(m_from->findData(u"displays"_s));
}

/** Whether the picked board has no display, or none of the boards while none is picked; this is known before a shell is clicked. */
bool CutoutPanel::hasNoDisplay() const {
    return m_preview.contains("boards"_L1) && std::ranges::none_of(m_boards, [this](const auto &board) {
        return (chosenBoard().isEmpty() || board["feature"_L1].toString() == chosenBoard()) && board["displays"_L1].toInt() > 0;
    });
}

/** What the library does not know, and what nobody checks. */
void CutoutPanel::showNotes(bool isAnswer) {
    m_none->showText(isForDisplays()                  ? hasNoDisplay() ? tr("The library knows no display here. Measure yours: it takes seven readings.") : QString()
                     : !isAnswer || !m_rows.isEmpty() ? QString()
                                                      : tr("The library knows no buttons, switches or sticks on this board. Draw a sketch on the shell to cut an opening of your own."));
    m_checked->showText(!isAnswer ? QString()
                        : isForPorts()
                            ? tr("The openings fit the sizes that HackCAD has for the ports. The housing of your plug is not checked: measure it before you print for hours.")
                        : isForDisplays()
                            ? tr("The window is as large as the picture, and around its middle. Not checked are cables and boards behind the display, and whether the glass rests on the shell. "
                                 "Print a thin frame first.")
                            : tr("Checked are the sizes that you typed against this shell. Not checked are how far a switch moves when it is pressed, your printer's accuracy, and whether the caps "
                                 "touch each other. Print one opening first."));
}

void CutoutPanel::showShell() {
    QString name;
    for (const auto &part : m_project.parts())
        if (std::ranges::any_of(part.features, [this](const auto &one) { return one.id == m_shell; }))
            name = part.name;
    showIn(*m_into, name.isEmpty() ? tr("Click the shell in the 3D view") : name);
}

void CutoutPanel::showPreview(const QJsonObject &preview) {
    m_preview = preview;
    if (preview.contains("boards"_L1))
        showBoards(preview["boards"_L1].toArray());
    showShell();
    m_pad = textsIn(preview["dpad"_L1]);
    if (std::exchange(m_isNew, m_isNew && !preview.contains("controls"_L1)) && !m_isNew && !m_pad.isEmpty() && capOf(m_pad.first()) < 0) {
        setCross(true); // asks again, with one row for the four
        return;
    }
    if (preview.contains("controls"_L1) || chosenBoard().isEmpty() || m_shell.isEmpty())
        showControls(preview["controls"_L1].toArray());
    if (preview.contains("ports"_L1) || chosenBoard().isEmpty() || m_shell.isEmpty())
        m_ports->show(preview["ports"_L1].toArray());
    m_controlGroup->setRowVisible(m_cross, !m_pad.isEmpty());
    {
        const QSignalBlocker quiet(m_cross);
        m_cross->setChecked(!m_pad.isEmpty() && capOf(m_pad.first()) >= 0 && capOf(m_pad.first()) == capOf(m_pad.last()));
    }
    showRefusal(preview["problem"_L1].toString(), {});
    const bool isAnswer = preview.contains("controls"_L1);
    showNotes(isAnswer);
    showKind();
    settle();
}
