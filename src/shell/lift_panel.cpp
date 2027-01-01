#include "lift_panel.h"

#include "interface_scale.h"
#include "lift_checks.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "sketch_glyphs.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <initializer_list>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr double KG_PER_LB = 0.45359237;
constexpr double ROOM = 1.3;      ///< How far the bar goes on after the end of the range or the weight.
constexpr int GLYPH = 18;         ///< The square in which signs are drawn.
constexpr double HEAVIEST = 9999; ///< That can be typed, in the unit of the field.

bool isResult(const QString &result) { return result == "good"_L1 || result == "poor"_L1 || result == "bad"_L1; }

QColor colourOf(const QString &result, const QPalette &palette) {
    return result == "good"_L1   ? rightColour(palette)
           : result == "poor"_L1 ? checkColour(palette)
           : result == "bad"_L1  ? wrongColour(palette)
                                 : palette.color(QPalette::Mid);
}

/** The lines of a list, each on its own. */
QString linesOf(const QJsonArray &all) {
    QStringList lines;
    for (const auto &one : all)
        lines << one.toString();
    return lines.join(QChar(QChar::LineSeparator));
}

QString countedIn(const QJsonObject &check) {
    QStringList lines;
    for (const auto &value : check["counted"_L1].toArray()) {
        const auto one = value.toObject();
        lines << LiftPanel::tr("%1: %2, %3", "a part, its weight and its material").arg(one["name"_L1].toString(), one["weight"_L1].toString(), one["material"_L1].toString());
    }
    return lines.join(QChar(QChar::LineSeparator));
}

/** A text of the core that is never cut short. */
void showsAllOf(WrappedLabel &label) {
    label.keepAllLines();
    showsWordsFrom(label, WordsFrom::core);
}

/** A group of a panel: a heading over what belongs to it. */
QWidget *groupOf(const QString &heading, std::initializer_list<QWidget *> parts) {
    auto *group = new QWidget;
    auto *lines = new QVBoxLayout(group);
    lines->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lines, 4);
    lines->addWidget(headingOf(heading));
    for (auto *part : parts)
        lines->addWidget(part);
    return group;
}

} // namespace

LiftBar::LiftBar(QWidget *parent) : QWidget(parent) { setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed); }

QSize LiftBar::sizeHint() const { return scaled(QSize(200, 34)); }

void LiftBar::show(const QJsonObject &check, bool isCurrent) {
    m_from = check["from"_L1].toDouble();
    m_to = check["to"_L1].toDouble();
    m_least = check["least"_L1].toDouble();
    m_most = check["most"_L1].toDouble();
    m_hasResult = isCurrent && isResult(check["result"_L1].toString());
    update();
}

void LiftBar::paintEvent(QPaintEvent *) {
    if (m_to <= 0)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const double top = scaled(12.0), whole = std::max(m_to, m_hasResult ? m_most : 0) * ROOM;
    const QRectF bar(1, top, width() - 2, height() - top - 1);
    const auto at = [&](double kg) { return bar.left() + bar.width() * kg / whole; };
    const auto band = [&](double from, double to, const QColor &colour) { painter.fillRect(QRectF(QPointF(at(from), bar.top()), QPointF(at(to), bar.bottom())), colour); };
    if (m_hasResult) {
        painter.fillRect(bar, QColor(0xf3, 0xb4, 0xae));
        band(m_from / 2, m_from, QColor(0xff, 0xe2, 0xa8));
        band(m_from, m_to, QColor(0x9f, 0xdc, 0xae));
    }
    const auto ink = palette().color(QPalette::WindowText), inside = m_hasResult ? QColor(Qt::black) : ink; // the bands are light in every theme
    painter.setPen(QPen(palette().color(QPalette::Mid), 1));
    painter.drawRect(bar);
    painter.setPen(QPen(inside, 1, m_hasResult ? Qt::SolidLine : Qt::DashLine)); // the ends of the range, which colours alone must not tell
    for (const double end : {m_from, m_to})
        painter.drawLine(QPointF(at(end), bar.top()), QPointF(at(end), bar.bottom()));
    if (!m_hasResult)
        return;
    const double x = at((m_least + m_most) / 2), wide = scaled(6.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(ink);
    painter.drawPolygon(QPolygonF{{x - wide, 0}, {x + wide, 0}, {x, top}});
    painter.setBrush(inside);
    painter.drawRect(QRectF(QPointF(std::min(at(m_least), x - 1), top), QPointF(std::max(at(m_most), x + 1), bar.bottom())));
}

LiftSign::LiftSign(QWidget *parent) : QWidget(parent) { setScaledFixedSize(*this, {GLYPH, GLYPH}); }

void LiftSign::show(const QString &result) {
    m_result = result;
    setVisible(isResult(result));
    update();
}

void LiftSign::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.scale(double(width()) / GLYPH, double(height()) / GLYPH);
    painter.setPen(QPen(colourOf(m_result, palette()), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (m_result == "good"_L1) {
        painter.drawPolyline(QPolygonF{{3.5, 9.5}, {7.2, 13.5}, {14.5, 4.5}});
    } else if (m_result == "poor"_L1) {
        painter.drawEllipse(QPointF(9, 9), 6.5, 6.5);
        painter.drawLine(QLineF(9, 5.5, 9, 9.5));
        painter.drawPoint(QPointF(9, 12.3));
    } else {
        drawRule(painter, u"warning"_s);
    }
}

LiftBox::LiftBox(QWidget *parent) : QFrame(parent) {}

void LiftBox::show(const QString &result) {
    m_result = result;
    update();
}

void LiftBox::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(colourOf(m_result, palette()), isResult(m_result) ? 2 : 1));
    painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), scaled(4.0), scaled(4.0));
}

LiftPanel::LiftPanel(QWidget *parent)
    : AssemblyToolPanel(parent), m_lifted(headingOf({})), m_result(headingOf({})), m_problem(new QLabel), m_mechanism(new WrappedLabel), m_numbers(new WrappedLabel),
      m_words(new WrappedLabel), m_caution(new WrappedLabel), m_example(new WrappedLabel), m_note(new WrappedLabel), m_counted(new WrappedLabel), m_notes(new WrappedLabel), m_bar(new LiftBar),
      m_picture(new LiftSign), m_box(new LiftBox), m_replace(new SentenceButton), m_part(new QComboBox), m_weight(new QDoubleSpinBox),
      m_set(new QPushButton(tr("Set"))), m_close(new QPushButton(tr("Close"))) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    m_form->setRowWrapPolicy(QFormLayout::WrapLongRows);

    for (auto *label : {m_mechanism, m_numbers, m_words, m_caution, m_example, m_note, m_counted, m_notes})
        showsAllOf(*label);
    showsWordsFrom(*m_lifted, WordsFrom::core);
    showsWordsFrom(*m_replace, WordsFrom::core);
    m_mechanism->setObjectName(u"liftMechanism"_s);
    m_lifted->setObjectName(u"liftLifted"_s);
    m_lifted->setWordWrap(true);
    m_numbers->setObjectName(u"liftNumbers"_s);
    m_result->setObjectName(u"liftResult"_s);
    m_words->setObjectName(u"liftWords"_s);
    m_caution->setObjectName(u"liftCaution"_s);
    m_example->setObjectName(u"liftExample"_s);
    m_note->setObjectName(u"liftNote"_s);
    auto bold = m_numbers->font();
    bold.setBold(true);
    m_numbers->setFont(bold);
    m_counted->setObjectName(u"liftCounted"_s);
    m_notes->setObjectName(u"liftNotes"_s);

    const auto add = [this](QWidget *row, QLatin1StringView clause, const QString &spoken) {
        nameScreenPart(*row, clause, spoken);
        m_parts.append({row, clause});
        m_form->addRow(row);
    };
    auto *weight = new QWidget;
    auto *lines = new QVBoxLayout(weight);
    lines->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lines, 4);
    for (auto *part : std::initializer_list<QWidget *>{m_mechanism, m_lifted, m_bar, m_numbers})
        lines->addWidget(part);
    add(weight, "DLG-MOTION-06.E1"_L1, tr("Weight"));

    auto *result = new QVBoxLayout(m_box);
    setScaledMargins(*result, 8);
    setScaledSpacing(*result, 4);
    auto *title = new QHBoxLayout;
    title->addWidget(m_picture);
    title->addWidget(m_result, 1);
    result->addLayout(title);
    result->addWidget(m_words);
    result->addWidget(m_caution);
    result->addWidget(m_example);
    add(m_box, "DLG-MOTION-06.E2"_L1, tr("Result"));

    m_replace->setObjectName(u"liftReplace"_s);
    m_replace->setToolTip(tr("Puts it in the place of every mechanism that lifts this; one undo takes it back"));
    add(m_suggestion = groupOf(tr("Suggestion"), {m_replace, m_note}), "DLG-MOTION-06.E3"_L1, tr("Suggestion"));
    add(m_rules = groupOf(tr("Mounting rules"), {}), "DLG-MOTION-06.E4"_L1, tr("Mounting rules"));
    add(groupOf(tr("What was counted"), {m_counted}), "DLG-MOTION-06.E5"_L1, tr("What was counted"));

    m_weights = new QWidget;
    auto *typed = new QHBoxLayout(m_weights);
    typed->setContentsMargins(0, 0, 0, 0);
    m_part->setObjectName(u"liftPart"_s);
    m_part->setAccessibleName(tr("Part to type a weight for"));
    showsWordsFrom(*m_part, WordsFrom::data);
    mayBeNarrow(*m_part);
    m_weight->setObjectName(u"liftWeight"_s);
    m_weight->setAccessibleName(tr("Its weight"));
    m_weight->setToolTip(tr("What the scales say for one of these parts; 0 takes the weight from its material again"));
    m_weight->setDecimals(2);
    m_weight->setRange(0, HEAVIEST);
    m_set->setObjectName(u"liftSet"_s);
    m_set->setAutoDefault(false);
    typed->addWidget(m_weight, 1);
    typed->addWidget(m_set);
    m_weights = groupOf(tr("Type a weight"), {m_part, m_weights});
    add(m_weights, "DLG-MOTION-06.E6"_L1, tr("Type a weight"));
    add(groupOf(tr("Good to know"), {m_notes}), "DLG-MOTION-06.E7"_L1, tr("Good to know"));
    addScrolled(*layout, fields);

    m_foot = addFoot(*layout);
    m_problem->setObjectName(u"liftProblem"_s);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_problem->setWordWrap(true);
    m_foot->addRow(m_problem);
    m_close->setObjectName(u"liftClose"_s);
    layout->addWidget(m_close, 0, Qt::AlignRight);
    attachStatus(*this, *m_foot, *m_problem, nullptr, *m_close);
    connect(m_close, &QPushButton::clicked, this, &LiftPanel::cancelled);
    connect(m_replace, &QPushButton::clicked, this, &LiftPanel::replaceWanted);
    connect(m_set, &QPushButton::clicked, this, &LiftPanel::setWeight);
    refuse({});
    show(Shown{});
    nameParts(false);
}

void LiftPanel::enter() { m_close->setFocus(); }

void LiftPanel::setWeight() {
    m_weight->interpretText();
    emit weighed(m_part->currentData().toString(), m_weight->value() * (m_isPounds ? KG_PER_LB : 1));
}

void LiftPanel::show(const Shown &shown) {
    const auto &check = shown.check;
    const auto result = shown.isCurrent ? check["result"_L1].toString() : QString();
    const bool isWeighed = shown.isCurrent && check["least"_L1].isDouble();
    m_mechanism->showText(tr("%1 · %2 in use, range for %3", "a mechanism, how many there are, and for how many the maker states the weight")
                              .arg(check["name"_L1].toString())
                              .arg(check["number"_L1].toInt())
                              .arg(check["pieces"_L1].toInt()));
    const auto lifted = check["lifts"_L1].toString();
    m_lifted->setText(lifted.isEmpty() ? tr("Weight") : tr("Weight of %1").arg(lifted));
    m_bar->show(check, shown.isCurrent);
    const auto range = check["range"_L1].toString(), weight = isWeighed ? check["weight"_L1].toString() : check["unknown"_L1].toArray().isEmpty() ? QString() : tr("Weight unknown");
    m_numbers->showText(shown.isCurrent && !weight.isEmpty() ? tr("%1 · range %2", "a weight, and the range of the springs").arg(weight, range) : tr("Range %1", "of the springs").arg(range));
    m_box->show(result);
    m_picture->show(result);
    const auto title = shown.isCurrent ? LiftChecks::titleOf(check) : tr("Working out the weight…");
    auto words = shown.isCurrent ? check["words"_L1].toString() : QString();
    if (words.startsWith(title + u". "_s)) // the title has said it
        words.remove(0, title.size() + 2);
    m_result->setText(title);
    m_words->showText(words == title ? QString() : words);
    // Beside the result and not only below, where it takes scrolling to be seen.
    m_caution->showText(isResult(result) ? tr("Calculated. What will stand on it isn't counted.") : QString());
    m_example->showText(isResult(result) && check["example"_L1].toBool() ? tr("The range is made up, as an example: use the one of your maker.") : QString());
    m_spoken = !shown.isCurrent ? QString() : words == title || words.isEmpty() ? title : tr("%1: %2", "a result, and what it means").arg(title, words);

    const auto suggestion = check["suggestion"_L1].toObject();
    const bool isOffer = !suggestion["id"_L1].toString().isEmpty();
    m_form->setRowVisible(m_suggestion, shown.isCurrent && !suggestion.isEmpty());
    m_replace->setVisible(isOffer);
    m_replace->setText(suggestion["words"_L1].toString().replace(u'&', u"&&"_s));
    m_replace->setEnabled(shown.canReplace);
    m_note->showText(!isOffer ? suggestion["words"_L1].toString() : shown.canReplace ? suggestion["note"_L1].toString() : tr("The library is still being read"));

    showRules(check["rules"_L1].toArray());
    m_counted->showText(!shown.isCurrent ? tr("…") : check["counted"_L1].toArray().isEmpty() ? tr("Nothing yet") : countedIn(check));
    m_notes->showText(linesOf(check["notes"_L1].toArray()));
    showWeights(shown);
}

/** Each rule is a text of its own, which a screen reader reads on its own too. */
void LiftPanel::showRules(const QJsonArray &rules) {
    if (rules == m_shownRules)
        return;
    m_shownRules = rules;
    qDeleteAll(m_rules->findChildren<WrappedLabel *>());
    for (const auto &rule : rules) {
        auto *line = new WrappedLabel;
        showsAllOf(*line);
        m_rules->layout()->addWidget(line);
        line->showText(rule.toString());
    }
}

/** The list of parts stays as it is while somebody types, unless there are others. */
void LiftPanel::showWeights(const Shown &shown) {
    m_isPounds = shown.isPounds;
    m_weight->setSuffix(shown.isPounds ? tr(" lb") : tr(" kg"));
    if (!shown.isCurrent)
        return;
    const auto was = m_part->currentData().toString();
    const QSignalBlocker quiet(m_part);
    m_part->clear();
    for (const auto &[id, name] : shown.parts)
        m_part->addItem(name, id);
    m_part->setCurrentIndex(std::max(0, m_part->findData(was)));
    m_form->setRowVisible(m_weights, !shown.parts.isEmpty());
}
