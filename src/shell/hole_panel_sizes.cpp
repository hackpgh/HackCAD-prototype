/**
 * @file
 * The sizes of the Hole panel: standards, screws and inserts, the patterns of router bases and the words of the result.
 */
#include "hole_panel.h"

#include "parameters.h"
#include "sentence_button.h"
#include "step_edit.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

/** A length of the library as a formula of the field, in the unit of its table, whatever the unit of the project. */
QString lengthOf(double value, bool inch = false) {
    return inch ? QString::number(std::round(value / 25.4 * 10000) / 10000) + u" in"_s : QString::number(value) + u" mm"_s;
}

QString textIn(const QJsonObject &from, const char *name) { return from[QLatin1String(name)].toString(); }

/** A drill as people ask for it: "#7 (0.201 in)", or with its diameter for one without a name: "4.2 mm". */
QString drillWords(const QJsonObject &drill, bool inch) {
    const auto size = lengthOf(drill[QLatin1String("diameter")].toDouble(), inch);
    const auto name = textIn(drill, "name");
    return name.isEmpty() ? size : u"%1 (%2)"_s.arg(name, size);
}

/** The screw of a size: "insert-M3" is for an M3 screw. */
QString screwOf(const QString &id) { return id.startsWith(u"insert-"_s) ? id.mid(7) : id; }

} // namespace

void HolePanel::offerPatterns(const QList<LibraryParts::Part> &bases) {
    const auto chosen = m_pattern->currentData().toString();
    const bool filling = std::exchange(m_filling, true);
    m_bases = bases;
    m_pattern->clear();
    m_pattern->addItem(tr("None"), QString());
    for (const auto &base : bases)
        m_pattern->addItem(base.name, base.id);
    m_pattern->setCurrentIndex(std::max(0, m_pattern->findData(chosen)));
    static_cast<QFormLayout *>(m_fields->layout())->setRowVisible(m_patternRow, !bases.isEmpty());
    m_filling = filling;
    showPositions();
}

QList<QPointF> HolePanel::holes() const {
    const auto found = std::ranges::find(m_bases, m_pattern->currentData().toString(), &LibraryParts::Part::id);
    return found == m_bases.end() ? QList<QPointF>() : found->holes;
}

/** Sets the size to the screw of the base that was chosen, straight through, for a hole that a screw goes through. */
void HolePanel::takePattern() {
    const auto base = std::ranges::find(m_bases, m_pattern->currentData().toString(), &LibraryParts::Part::id);
    if (base != m_bases.end()) {
        const bool filling = std::exchange(m_filling, true);
        const auto type = kind();
        setKind(type == u"counterbore"_s || type == u"countersink"_s ? type : u"simple"_s);
        const auto screw = base->screw.section(u'-', 0, 0);
        const bool listed = !screw.isEmpty() && !sizeOf(screw).isEmpty();
        setSize(listed ? screw : QString(CUSTOM));
        if (!listed && base->hole > 0)
            m_diameter->setFormula(lengthOf(base->hole));
        m_depthWay->setCurrentIndex(m_depthWay->findData(u"through"_s));
        m_filling = filling;
    }
    showPositions();
}

void HolePanel::setSizes(const QJsonArray &sizes) {
    m_sizes = sizes;
    listSizes();
}

void HolePanel::reset() {
    m_filling = true;
    m_kinds->button(0)->setChecked(true);
    m_thread->setCurrentIndex(0);
    const bool metric = m_project.units().id == u"mm"_s; // whose screws come first (R-MACH-004 C7)
    m_length->setFormula(metric ? u"5"_s : u"0.25"_s);
    m_direction->setValue(0);
    m_depth->setFormula(metric ? u"10"_s : u"0.5"_s);
    m_closeness->buttons()[1]->setChecked(true);
    m_pattern->setCurrentIndex(0);
    m_places.clear();
    m_filling = false;
    showKind();
    setSize(metric ? u"M3"_s : u"#10"_s);
    showPositions();
    refuse({});
    showCheck({});
    setAcceptable(true);
}

void HolePanel::load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas) {
    const auto text = [&](const char *key) { return settingText(project, settings, formulas, QLatin1String(key)); };
    m_filling = true;
    m_depthWay->clear(); // the way of the step, not the one of a new hole
    if (settings[QLatin1String("through")].toBool())
        m_depthWay->addItem(QString(), u"through"_s);
    else if (settings.contains(u"depth"_s))
        m_depthWay->addItem(QString(), u"depth"_s);
    setKind(settings[QLatin1String("kind")].toString());
    for (auto *button : m_closeness->buttons())
        if (button->property("closeness").toString() == settings[QLatin1String("closeness")].toString(u"normal"_s))
            button->setChecked(true);
    setSize(settings[QLatin1String("size")].toString());
    m_filling = true;
    for (const auto &[field, name] : {std::pair{m_diameter, "diameter"}, std::pair{m_head, "head"}, std::pair{m_headDepth, "headDepth"}})
        if (settings.contains(QLatin1String(name))) // of a custom hole, or typed over the library
            field->setFormula(text(name));
    if (settings.contains(u"depth"_s))
        m_depth->setFormula(text("depth"));
    m_thread->setCurrentIndex(std::max(0, m_thread->findData(settings[QLatin1String("thread")].toString(u"shown"_s))));
    if (settings.contains(u"length"_s))
        m_length->setFormula(text("length"));
    m_direction->setValue(settings[QLatin1String("angle")].toDouble());
    m_pattern->setCurrentIndex(0);
    m_places.clear();
    for (const auto &value : settings[QLatin1String("positions")].toArray()) {
        const auto place = value.toObject();
        m_places.append({.at = {place[QLatin1String("x")].toDouble(), place[QLatin1String("y")].toDouble()},
                         .follows = place.contains(QLatin1String("edge")) ? place : QJsonObject(),
                         .saved = true});
    }
    m_filling = false;
    showResult();
    showPositions();
}

QString HolePanel::kind() const {
    const auto *button = m_kinds->checkedButton();
    return button ? button->property("kind").toString() : u"simple"_s;
}

void HolePanel::setKind(const QString &kind) {
    for (auto *button : m_kinds->buttons())
        if (button->property("kind").toString() == kind)
            button->setChecked(true);
    showKind();
}

QString HolePanel::size() const { return m_size->currentData().toString(); }

void HolePanel::setSize(const QString &id) {
    if (const auto series = seriesOf(id); !series.isEmpty() && series != m_standard->currentData().toString()) {
        const bool filling = std::exchange(m_filling, true);
        m_standard->setCurrentIndex(m_standard->findData(series));
        m_filling = filling;
        listSizes();
    }
    if (const int found = m_size->findData(id); found >= 0)
        m_size->setCurrentIndex(found);
    showSize();
}

QJsonObject HolePanel::sizeOf(const QString &id) const {
    for (const auto &value : m_sizes)
        if (const auto size = value.toObject(); size[QLatin1String("id")].toString() == id)
            return size;
    return {};
}

/** The standard of a screw; empty for an insert, for Custom and for a size that the library does not have. */
QString HolePanel::seriesOf(const QString &size) const {
    const auto library = sizeOf(size);
    return library[QLatin1String("insert")].toBool() ? QString() : textIn(library, "series");
}

/** Another standard: its screws, starting with the one that is nearest in size to the one before. */
void HolePanel::takeStandard() {
    const auto series = m_standard->currentData().toString();
    const auto before = sizeOf(size())[QLatin1String("nominal")].toDouble();
    QString nearest;
    double apart = 1e9;
    for (const auto &value : std::as_const(m_sizes)) {
        const auto one = value.toObject();
        const double by = std::abs(one[QLatin1String("nominal")].toDouble() - before);
        if (one[QLatin1String("insert")].toBool() || textIn(one, "series") != series || by >= apart)
            continue;
        apart = by;
        nearest = textIn(one, "id");
    }
    const bool custom = size() == CUSTOM;
    listSizes();
    setSize(custom ? QString(CUSTOM) : nearest);
}

/** A typed size of another standard is found there, as "#8" or "1/4-28" while the metric ones are listed. */
void HolePanel::findTyped() {
    const auto typed = m_size->currentText().simplified();
    if (typed.isEmpty() || m_size->findText(typed) >= 0) {
        if (typed.isEmpty())
            m_size->setEditText(m_size->itemText(m_size->currentIndex()));
        return;
    }
    const bool insert = kind() == u"insert"_s;
    QString found;
    for (const auto &value : std::as_const(m_sizes)) {
        const auto one = value.toObject();
        if (one[QLatin1String("insert")].toBool() != insert)
            continue;
        const auto id = textIn(one, "id"), label = textIn(one, "label");
        const bool same = screwOf(id).compare(typed, Qt::CaseInsensitive) == 0 || label.compare(typed, Qt::CaseInsensitive) == 0;
        if (same || (found.isEmpty() && label.startsWith(typed, Qt::CaseInsensitive)))
            found = id;
        if (same)
            break;
    }
    if (found.isEmpty() || found == size()) {
        m_size->setEditText(m_size->itemText(m_size->currentIndex()));
        return;
    }
    setSize(found);
    emit edited();
}

/** Lists the inserts for a heat-set insert and the screws for the others, then Custom; the screw stays where it can (I2). */
void HolePanel::listSizes() {
    const QString screw = screwOf(size());
    const bool insert = kind() == u"insert"_s;
    const bool filling = std::exchange(m_filling, true);
    m_size->clear();
    for (const auto &value : std::as_const(m_sizes)) {
        const auto size = value.toObject();
        if (size[QLatin1String("insert")].toBool() == insert && (insert || textIn(size, "series") == m_standard->currentData().toString()))
            m_size->addItem(size[QLatin1String("label")].toString(), size[QLatin1String("id")].toString());
    }
    m_size->addItem(tr("Custom"), QString(CUSTOM));
    const QString wanted = screw == CUSTOM || screw.isEmpty() ? screw : (insert ? u"insert-"_s + screw : screw);
    const int found = m_size->findData(wanted.isEmpty() ? u"M3"_s : wanted);
    m_size->setCurrentIndex(found >= 0 ? found : 0);
    m_filling = filling;
    showSize();
}

/**
 * Fills the sizes of E3 from the library, where they may be typed over (R-MACH-005 C5, C7). Only the drill for a thread that somebody
 * typed stays for another thread, if `keepsDrill`: the core says when it does not suit (R-MACH-004 C5).
 */
void HolePanel::showSize(bool keepsDrill) {
    const bool custom = size() == CUSTOM;
    const auto library = sizeOf(size());
    const bool insert = library[QLatin1String("insert")].toBool(), inch = library[QLatin1String("inch")].toBool() && !insert;
    for (auto *field : {m_diameter, m_head, m_headDepth})
        field->setEnabled(!insert); // no standard has the holes of inserts: Custom is for others
    const bool keeps = keepsDrill && kind() == u"tapped"_s && isOwn(*m_diameter);
    m_library.clear();
    if (!custom && !library.isEmpty()) { // with Custom what stood there is the start
        const auto number = [&](const char *name) { return library[QLatin1String(name)].toDouble(); };
        const QString type = kind();
        const auto clearance = insert ? number("clearance") : library[closeness()].toObject()[QLatin1String("diameter")].toDouble();
        m_library = {{m_diameter, lengthOf(type == u"tapped"_s ? number("tapDrill") : clearance, inch)},
                     {m_head, lengthOf(number(type == u"countersink"_s ? "flatHead" : "head"), inch)},
                     {m_headDepth, lengthOf(number("headDepth"), inch)}};
        const bool filling = std::exchange(m_filling, true);
        for (auto *field : {m_diameter, m_head, m_headDepth})
            if (!(keeps && field == m_diameter))
                field->setFormula(m_library[field]);
        m_filling = filling;
    }
    const auto sources = library[QLatin1String("sources")].toObject();
    const auto clearance = textIn(sources, "clearance");
    // UXR-MACH-001 C1: where each value is from.
    m_diameter->setToolTip(custom || insert ? textIn(library, "source")
                           : kind() == u"tapped"_s
                               ? tr("%1, leaves %2 % of the thread").arg(textIn(sources, "tapDrill")).arg(qRound(library[QLatin1String("percent")].toDouble()))
                               : tr("%1, %2").arg(clearance, m_closeness->checkedButton()->property("word").toString()));
    m_head->setToolTip(textIn(sources, kind() == u"countersink"_s ? "flatHead" : "head"));
    m_headDepth->setToolTip(textIn(sources, "head"));
    m_result->setToolTip(m_head->isVisibleTo(m_fields) ? m_diameter->toolTip() + u" \u00b7 "_s + m_head->toolTip() : m_diameter->toolTip());
    const auto shown = [&](const char *id) { // "Ø5.5 mm", or the drill by its name
        const auto drill = library[QLatin1String(id)].toObject();
        return (textIn(drill, "name").isEmpty() ? u"\u00d8"_s : QString()) + drillWords(drill, inch);
    };
    const std::pair<const char *, QString> words[] = {{"close", tr("Close")}, {"normal", tr("Normal")}, {"loose", tr("Loose")}};
    for (std::size_t i = 0; i < std::size(words); ++i) {
        auto *button = m_closeness->buttons()[qsizetype(i)];
        const auto &[id, word] = words[i];
        button->setProperty("word", word.toLower());
        button->setText(custom || insert || library.isEmpty() ? word : tr("%1 \u00b7 %2").arg(word, shown(id)));
        button->setToolTip(tr("%1, %2. %3").arg(clearance, word.toLower(), button->property("tip").toString()));
    }
    auto &form = *static_cast<QFormLayout *>(m_fields->layout());
    form.setRowVisible(m_closenessRow, !custom && !insert && kind() != u"tapped"_s);
    showResult();
}

QString HolePanel::closeness() const { return m_closeness->checkedButton()->property("closeness").toString(); }

bool HolePanel::isOwn(const ValueField &field) const {
    const auto library = m_library.constFind(&field);
    return library != m_library.constEnd() && field.liveFormula() != *library;
}

/** What is drilled: "Tap drill #7 (0.201 in), 0.65 in deep" or "Hole 5.5 mm, head 10 mm". */
QString HolePanel::resultWords() const {
    const auto library = sizeOf(size());
    const auto shown = [&](const ValueField &field) { return readFormula(m_project, field.liveFormula(), u"length"_s).shown; };
    const auto ofLibrary = [&](const ValueField &field) { return isOwn(field) ? shown(field) : m_library[&field]; };
    if (kind() == u"tapped"_s) {
        const auto drill = isOwn(*m_diameter) ? shown(*m_diameter) : drillWords(library[QLatin1String("drill")].toObject(), library[QLatin1String("inch")].toBool());
        if (m_depthWay->currentData().toString() != u"depth"_s)
            return tr("Tap drill %1, through").arg(drill);
        const auto below = u"(%1) + 3 * %2 mm"_s.arg(m_depth->liveFormula(), QString::number(library[QLatin1String("pitch")].toDouble(), 'g', 12));
        const auto deep = readFormula(m_project, below, u"length"_s).shown;
        return deep.isEmpty() ? tr("Tap drill %1").arg(drill) : tr("Tap drill %1, %2 deep").arg(drill, deep);
    }
    if (kind() == u"counterbore"_s)
        return tr("Hole %1, head %2, %3 deep").arg(ofLibrary(*m_diameter), ofLibrary(*m_head), ofLibrary(*m_headDepth));
    if (kind() == u"countersink"_s)
        return tr("Hole %1, head %2, %3\u00b0").arg(ofLibrary(*m_diameter), ofLibrary(*m_head), QString::number(library[QLatin1String("sinkAngle")].toDouble()));
    return tr("Hole %1").arg(ofLibrary(*m_diameter));
}

/** Says what is drilled, and which sizes are the member's own (SCR-MACH-03 E5, S2). */
void HolePanel::showResult() {
    auto &form = *static_cast<QFormLayout *>(m_fields->layout());
    const bool charted = !seriesOf(size()).isEmpty();
    m_result->showText(result());
    form.setRowVisible(m_resultRow, charted);
    QStringList standard;
    for (const auto *field : {m_diameter, m_head, m_headDepth})
        if (charted && field->isVisibleTo(m_fields) && isOwn(*field))
            standard << m_library[field];
    m_own->showText(standard.isEmpty() ? QString() : tr("own size \u00b7 standard %1").arg(standard.join(u", "_s)));
    form.setRowVisible(m_ownRow, !standard.isEmpty());
}

void HolePanel::showCheck(const QString &check) {
    warn(check);
    // The core says "The drill comes out the other side." or how little it leaves, only of a thread that ends in the part.
    static_cast<QFormLayout *>(m_fields->layout())->setRowVisible(m_makeThrough, check.contains(u"The drill "_s));
}

/** Shows the rows the type has: the thread for Tapped, length and direction for a slot, Through for all but an insert. */
void HolePanel::showKind() {
    const QString type = kind();
    auto &form = *static_cast<QFormLayout *>(m_fields->layout());
    form.setRowVisible(m_standardRow, type != u"insert"_s);
    form.setRowVisible(m_threadRow, type == u"tapped"_s);
    form.setRowVisible(m_lengthRow, type == u"slot"_s);
    form.setRowVisible(m_directionRow, type == u"slot"_s);
    m_sizesForm->setRowVisible(m_head->parentWidget(), type == u"counterbore"_s || type == u"countersink"_s);
    m_sizesForm->setRowVisible(m_headDepth->parentWidget(), type == u"counterbore"_s);
    const QString way = m_depthWay->currentData().toString();
    const bool filling = std::exchange(m_filling, true);
    m_depthWay->clear();
    if (type == u"insert"_s)
        m_depthWay->addItem(tr("Insert length"), u"insert"_s);
    m_depthWay->addItem(tr("Through"), u"through"_s);
    m_depthWay->addItem(tr("Depth"), u"depth"_s);
    // Through for a simple hole (E4); a tapped hole goes to a depth, an insert as deep as it is long.
    QString wanted = way.isEmpty() ? u"through"_s : way;
    if (type == u"tapped"_s && way == u"through"_s)
        wanted = u"depth"_s;
    if (type == u"insert"_s)
        wanted = u"insert"_s;
    m_depthWay->setCurrentIndex(std::max(0, m_depthWay->findData(wanted)));
    m_depth->setVisible(m_depthWay->currentData().toString() == u"depth"_s);
    m_filling = filling;
    listSizes();
}
