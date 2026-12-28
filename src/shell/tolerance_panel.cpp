#include "tolerance_panel.h"

#include "choice_button.h"
#include "fit_list.h"
#include "fit_picture.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <cstddef>
#include <optional>
#include <tuple>
#include <utility>

namespace {

using namespace Qt::StringLiterals;
using namespace operation_panel;

const QString NONE = u"none"_s, PLUS_MINUS = u"plusMinus"_s, DEVIATIONS = u"deviations"_s, LIMITS = u"limits"_s, FIT = u"fit"_s;

/** A box whose parts stand under each other. */
QVBoxLayout *boxOf(QWidget &box) {
    auto *layout = new QVBoxLayout(&box);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 6);
    return layout;
}

void showCodes(QComboBox &list, const QJsonArray &codes, const QString &chosen, const QString &source) {
    const QSignalBlocker quiet(&list);
    list.clear();
    for (const auto &code : codes)
        list.addItem(code.toObject()["code"_L1].toString());
    list.setCurrentIndex(list.findText(chosen));
    list.setToolTip(source);
}

} // namespace

TolerancePanel::TolerancePanel(Project &project, QLatin1StringView prefix, QWidget *parent) : ToolPanel(parent), m_project(project) {
    build(prefix);
}

ValueField *TolerancePanel::value(const QString &kind, const QString &name) {
    auto *field = new ValueField(m_project, kind);
    field->setAsking(false);
    field->setMayBeEmpty(true);
    field->setObjectName(name);
    connect(field->line(), &QLineEdit::textEdited, this, &TolerancePanel::changed);
    connect(field, &ValueField::formulaChanged, this, &TolerancePanel::changed);
    connect(field, &ValueField::entered, this, &TolerancePanel::accepted);
    return field;
}

void TolerancePanel::build(QLatin1StringView prefix) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    auto *parts = boxOf(*fields);

    // E1: how the tolerance is given.
    m_types = new QWidget;
    auto *types = new QGridLayout(m_types); // always as many lines, so that a scroll bar beside it changes nothing
    setScaledMargins(*types, 0);
    setScaledSpacing(*types, 4);
    auto *one = new QButtonGroup(this);
    const std::pair<QString, QString> words[] = {
        {NONE, tr("None")}, {PLUS_MINUS, u"±"_s}, {DEVIATIONS, tr("Plus and minus")}, {LIMITS, tr("Limits")}, {FIT, tr("Fit")}};
    for (const auto &[type, text] : words) {
        auto *button = new ChoiceButton(text);
        button->setObjectName(prefix + u"Type-"_s + type);
        button->setCheckable(true);
        button->setAutoDefault(false);
        if (type == PLUS_MINUS)
            button->setAccessibleName(tr("Plus or minus the same"));
        types->addWidget(button, types->count() / 2, types->count() % 2);
        one->addButton(button);
        connect(button, &QPushButton::clicked, this, [this, type] { choose(type); });
        m_typeButtons << button;
    }
    parts->addWidget(m_types);
    m_note = new WrappedLabel; // S1, S3
    m_note->setObjectName(prefix + u"Note"_s);
    showsWordsFrom(*m_note, WordsFrom::core);
    parts->addWidget(m_note);

    // E2: the values.
    m_valueBox = new QWidget;
    auto *box = boxOf(*m_valueBox);
    auto *grid = new QGridLayout;
    grid->setColumnStretch(1, 1);
    m_upperName = new QLabel;
    m_lowerName = new QLabel;
    grid->addWidget(m_upperName, 0, 0);
    grid->addWidget(m_lowerName, 1, 0);
    for (const auto &[pair, kind] : {std::pair{&m_lengths, u"length"_s}, std::pair{&m_angles, u"angle"_s}}) {
        *pair = {.upper = value(kind, prefix + u"Upper-"_s + kind), .lower = value(kind, prefix + u"Lower-"_s + kind)};
        grid->addWidget(pair->upper, 0, 1);
        grid->addWidget(pair->lower, 1, 1);
    }
    box->addLayout(grid);
    m_span = new WrappedLabel;
    m_span->setObjectName(prefix + u"Span"_s);
    box->addWidget(m_span);
    m_overtyped = new WrappedLabel;
    m_overtyped->setObjectName(prefix + u"Overtyped"_s);
    box->addWidget(m_overtyped);
    m_back = new QPushButton;
    m_back->setObjectName(prefix + u"Back"_s);
    m_back->setAutoDefault(false);
    connect(m_back, &QPushButton::clicked, this, [this] { choose(FIT); });
    box->addWidget(m_back, 0, Qt::AlignLeft);
    parts->addWidget(m_valueBox);

    // Which of the two the size is, where the model does not tell.
    m_sides = new QWidget;
    auto *sides = new QHBoxLayout(m_sides);
    setScaledMargins(*sides, 0);
    sides->addWidget(new QLabel(tr("This is")));
    auto *either = new QButtonGroup(this);
    m_isForHole = new ChoiceButton(tr("a hole"));
    m_isForShaft = new ChoiceButton(tr("a shaft"));
    for (const auto &[button, side] : {std::pair{m_isForHole, u"hole"_s}, std::pair{m_isForShaft, u"shaft"_s}}) {
        button->setObjectName(prefix + u"Is-"_s + side);
        button->setCheckable(true);
        button->setAutoDefault(false);
        either->addButton(button);
        sides->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, side] { takeSide(side); });
    }
    sides->addStretch(1);
    parts->addWidget(m_sides);

    // E5: what the chosen pair comes to, before the long list, so that it is in sight.
    m_results = new QWidget;
    auto *results = boxOf(*m_results);
    for (std::size_t i = 0; i < m_result.size(); ++i) {
        m_result[i] = new WrappedLabel;
        m_result[i]->setObjectName(prefix + u"Result-"_s + QString::number(i + 1));
        results->addWidget(m_result[i]);
    }
    parts->addWidget(m_results);
    // E3, E4: the fits by their purpose, and the codes.
    m_fits = new FitList;
    m_fits->setAccessibleName(tr("Fits"));
    connect(m_fits, &FitList::picked, this, &TolerancePanel::takeCode);
    parts->addWidget(m_fits);
    m_codes = new QWidget;
    auto *codes = new QHBoxLayout(m_codes);
    setScaledMargins(*codes, 0);
    for (const auto &[list, name, label] : {std::tuple{&m_holes, u"Hole"_s, tr("Hole")}, std::tuple{&m_shafts, u"Shaft"_s, tr("Shaft")}}) {
        *list = new QComboBox;
        (*list)->setObjectName(prefix + name);
        (*list)->setAccessibleName(tr("%1 code").arg(label));
        showsWordsFrom(**list, WordsFrom::data); // codes of the standard, the same in every language
        (*list)->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        (*list)->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed); // both share the line, whatever codes are in them
        auto *words = new QLabel(label);
        words->setBuddy(*list);
        codes->addWidget(words);
        codes->addWidget(*list, 1);
        connect(*list, &QComboBox::activated, this, [this] { takeCode(m_holes->currentText(), m_shafts->currentText()); });
    }
    parts->addWidget(m_codes);

    // E6: the same as a picture.
    m_picture = new FitPicture;
    m_picture->setAccessibleName(tr("Gap between hole and shaft"));
    parts->addWidget(m_picture);
    parts->addStretch(1);
    addScrolled(*layout, fields);

    m_form = addFoot(*layout);
    m_problem = new QLabel;
    m_problem->setObjectName(prefix + u"Problem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_form->addRow(m_problem);
    const auto buttons = addOkCancel(*layout, prefix);
    connect(buttons.ok, &QPushButton::clicked, this, &TolerancePanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &TolerancePanel::cancelled);
    attachStatus(*this, *m_form, *m_problem, nullptr, *buttons.ok);
    refuse({});
    for (QWidget *part : {static_cast<QWidget *>(m_fits), static_cast<QWidget *>(m_holes), static_cast<QWidget *>(m_shafts)})
        part->installEventFilter(this);
    for (auto *button : std::as_const(m_typeButtons))
        button->installEventFilter(this);
}

bool TolerancePanel::eventFilter(QObject *object, QEvent *event) {
    if (!isEnter(object, event))
        return ToolPanel::eventFilter(object, event);
    if (auto *button = qobject_cast<QPushButton *>(object); button && !button->isChecked())
        button->click(); // Enter on a type that is not chosen yet chooses it
    else
        emit accepted();
    return true;
}

void TolerancePanel::open(const QJsonObject &target, const QString &side) {
    m_target = target;
    m_side = side;
    m_ownSide.clear();
    restore();
}

void TolerancePanel::restore() {
    m_isEdited = false;
    m_type.clear();
    refresh();
}

void TolerancePanel::refresh(const QString &side) {
    if (m_target.isEmpty())
        return;
    if (!side.isEmpty())
        m_side = side;
    if (m_isEdited) {
        if (m_type == FIT)
            m_code = isHole() ? m_hole : m_shaft; // the side can come after the choice
        return ask();
    }
    // What the size has now; ask() then says what it comes to.
    const auto text = m_project.query(u"tolerance"_s, QJsonDocument(m_target).toJson());
    const auto answer = text ? QJsonDocument::fromJson(*text).object() : QJsonObject();
    if (const auto side = answer["side"_L1].toString(); !side.isEmpty())
        m_side = side;
    m_isAngle = answer["angle"_L1].toBool();
    load(answer["now"_L1].toObject());
    completePair(answer["fits"_L1].toArray());
    m_former = arguments();
    ask();
}

/** What a code that is already given goes with: the part that was chosen last in this window, else the first fit that has the code. */
void TolerancePanel::completePair(const QJsonArray &fits) {
    if (m_code.isEmpty() || (!m_hole.isEmpty() && !m_shaft.isEmpty()))
        return;
    for (const auto &one : fits) {
        const auto fit = one.toObject();
        const auto hole = fit["hole"_L1].toString(), shaft = fit["shaft"_L1].toString();
        // The sliding fit wins where it has the code, as for a size that has no fit yet.
        const bool isFirst = m_hole.isEmpty() || m_shaft.isEmpty();
        if ((hole == m_code || shaft == m_code) && (isFirst || fit["id"_L1].toString() == "sliding"_L1)) {
            m_hole = hole;
            m_shaft = shaft;
        }
    }
}

void TolerancePanel::load(const QJsonObject &now) {
    m_type = now["type"_L1].toString(NONE);
    m_code = now["code"_L1].toString();
    if (!m_code.isEmpty()) {
        const bool isHole = m_code.front().isUpper();
        if (m_side.isEmpty())
            m_ownSide = isHole ? u"hole"_s : u"shaft"_s;
        (isHole ? m_hole : m_shaft) = m_code;
    }
    for (const auto &[field, name] : {std::pair{values().upper, "upper"_L1}, std::pair{values().lower, "lower"_L1}}) {
        const QSignalBlocker quiet(field);
        field->setFormula(now[name].toString());
    }
}

/** Another way to give the tolerance. It keeps its values where the new way can say them; a fit whose values are typed over keeps its code. */
void TolerancePanel::choose(const QString &type) {
    const auto same = m_answer["as"_L1].toArray();
    m_type = type;
    if (type == FIT) {
        if (m_hole.isEmpty() || m_shaft.isEmpty()) {
            m_hole = u"H7"_s; // to start from, the sliding fit
            m_shaft = u"g6"_s;
        }
        m_code = isHole() ? m_hole : m_shaft;
    } else if (type == NONE) {
        m_code.clear();
    } else {
        for (const auto &one : same)
            if (const auto now = one.toObject(); now["type"_L1].toString() == type) {
                const QSignalBlocker upper(values().upper), lower(values().lower);
                values().upper->setFormula(now["upper"_L1].toString());
                values().lower->setFormula(now["lower"_L1].toString());
            }
    }
    changed();
    if (type == PLUS_MINUS || type == DEVIATIONS || type == LIMITS)
        values().upper->line()->setFocus();
}

void TolerancePanel::takeCode(const QString &hole, const QString &shaft) {
    m_hole = hole;
    m_shaft = shaft;
    m_code = isHole() ? hole : shaft;
    changed();
}

void TolerancePanel::takeSide(const QString &side) {
    m_ownSide = side;
    m_code = isHole() ? m_hole : m_shaft;
    changed();
}

bool TolerancePanel::isHole() const { return (m_side.isEmpty() ? m_ownSide : m_side) != "shaft"_L1; }

void TolerancePanel::changed() {
    m_isEdited = arguments() != m_former; // back where it was is no change
    ask();
    emit edited();
}

bool TolerancePanel::isComplete() const {
    const bool upper = !values().upper->liveFormula().isEmpty(), lower = !values().lower->liveFormula().isEmpty();
    return m_type == NONE || m_type == FIT || (upper && (lower || m_type == PLUS_MINUS));
}

QJsonObject TolerancePanel::arguments() const {
    QJsonObject result{{u"type"_s, m_type}};
    if (m_type == PLUS_MINUS || m_type == DEVIATIONS || m_type == LIMITS)
        result.insert(u"upper"_s, values().upper->liveFormula());
    if (m_type == DEVIATIONS || m_type == LIMITS)
        result.insert(u"lower"_s, values().lower->liveFormula());
    if (!m_code.isEmpty() && m_type != NONE)
        result.insert(u"code"_s, m_code);
    return result;
}

/** Asks the core what the values come to. It reads the size alone, without any body, so the window does not wait for it. */
void TolerancePanel::ask() {
    auto args = m_target;
    args.insert(u"draft"_s, isComplete() ? arguments() : QJsonObject{{u"type"_s, NONE}});
    if (!m_hole.isEmpty() && !m_shaft.isEmpty()) {
        args.insert(u"hole"_s, m_hole);
        args.insert(u"shaft"_s, m_shaft);
    }
    QString reason;
    const auto text = m_project.query(u"tolerance"_s, QJsonDocument(args).toJson(), &reason);
    auto answer = text ? QJsonDocument::fromJson(*text).object() : QJsonObject{{u"message"_s, reason}};
    show(answer);
}

QString TolerancePanel::source() const {
    const auto source = m_answer["source"_L1].toObject();
    return tr("From %1 (%2)").arg(source["standard"_L1].toString(), source["edition"_L1].toString());
}

void TolerancePanel::show(const QJsonObject &answer) {
    m_answer = answer;
    const auto message = answer["message"_L1].toString();
    const auto refused = message.isEmpty() ? answer["refused"_L1].toString() : message;
    const bool canFit = answer["covered"_L1].toBool(), isAcross = answer["across"_L1].toBool();
    for (qsizetype i = 0; i < m_typeButtons.size(); ++i) {
        const QStringList types{NONE, PLUS_MINUS, DEVIATIONS, LIMITS, FIT};
        m_typeButtons[i]->setChecked(types[i] == m_type);
        m_typeButtons[i]->setEnabled(message.isEmpty() && (types[i] != FIT || canFit));
    }
    // S1 and S3: why there is no fit; the other ways stay.
    m_note->showText(!message.isEmpty() || canFit ? QString() : isAcross ? answer["coverage"_L1].toString() : tr("Fits are for holes and shafts"));
    m_typeButtons.last()->setToolTip(m_note->text());
    m_label = refused.isEmpty() ? answer["label"_L1].toString() : QString();
    showValues();
    showFit(answer);
    const auto problem = refused.isEmpty() ? answer["problem"_L1].toString() : refused;
    refuse(problem);
    values().upper->showUnfit(!refused.isEmpty());
    values().lower->showUnfit(!refused.isEmpty());
    setAcceptable(refused.isEmpty() && isComplete());
}

void TolerancePanel::showValues() {
    const bool typed = m_type == PLUS_MINUS || m_type == DEVIATIONS || m_type == LIMITS, both = typed && m_type != PLUS_MINUS;
    m_valueBox->setVisible(typed);
    m_upperName->setText(m_type == PLUS_MINUS ? u"±"_s : m_type == LIMITS ? tr("Largest") : tr("Upper"));
    m_lowerName->setText(m_type == LIMITS ? tr("Smallest") : tr("Lower"));
    m_lowerName->setVisible(both);
    for (const auto *pair : {&m_lengths, &m_angles}) {
        const bool isShown = typed && pair == &values();
        pair->upper->setVisible(isShown);
        pair->lower->setVisible(isShown && both);
        pair->upper->setLabel(m_type == PLUS_MINUS ? tr("plus or minus") : m_type == LIMITS ? tr("largest size") : tr("upper deviation"));
        pair->lower->setLabel(m_type == LIMITS ? tr("smallest size") : tr("lower deviation"));
    }
    m_span->showText(fit_words::span(m_answer["allowed"_L1].toObject()));
    // UXR-MACH-001 C2: values of one's own in place of those of a fit.
    const auto standard = m_answer["standard"_L1].toObject();
    const bool isOwn = typed && !standard.isEmpty() && !standard["same"_L1].toBool();
    m_overtyped->showText(isOwn ? tr("Your own values: %1 is %2 / %3").arg(m_code, standard["upper"_L1].toString(), standard["lower"_L1].toString()) : QString());
    m_overtyped->setToolTip(isOwn ? source() : QString());
    m_back->setText(tr("Back to %1").arg(m_code));
    m_back->setVisible(isOwn);
}

void TolerancePanel::showFit(const QJsonObject &answer) {
    const bool isFit = m_type == FIT && answer["covered"_L1].toBool();
    m_sides->setVisible(isFit && m_side.isEmpty());
    for (QWidget *part : {static_cast<QWidget *>(m_fits), m_codes, m_results, static_cast<QWidget *>(m_picture)})
        part->setVisible(isFit);
    if (!isFit)
        return;
    (isHole() ? m_isForHole : m_isForShaft)->setChecked(true);
    const auto holes = answer["holes"_L1].toArray(), shafts = answer["shafts"_L1].toArray();
    m_fits->showFits(answer["fits"_L1].toArray(), holes, shafts, source());
    m_fits->choose(m_hole, m_shaft);
    showCodes(*m_holes, holes, m_hole, source());
    showCodes(*m_shafts, shafts, m_shaft, source());
    const auto hole = fit_words::limitsOf(holes, m_hole), shaft = fit_words::limitsOf(shafts, m_shaft);
    const auto gap = fit_words::gapWords(answer["gap"_L1].toObject());
    const auto unit = m_project.units().id == "mm"_L1 ? u" mm"_s : u" in"_s;
    // The size's own limits first, then those of what it goes with, then what is between them.
    const auto own = tr("Hole %1").arg(fit_words::span(hole)) + unit, other = tr("Shaft %1").arg(fit_words::span(shaft)) + unit;
    auto between = gap + unit;
    if (!between.isEmpty())
        between[0] = between[0].toUpper();
    const QString lines[] = {isHole() ? own : other, isHole() ? other : own, between};
    for (std::size_t i = 0; i < m_result.size(); ++i) {
        m_result[i]->showText(lines[i]);
        m_result[i]->setToolTip(source());
    }
    const auto zone = [](const QJsonObject &limits) { return FitPicture::Zone{.upper = limits["above"_L1].toDouble(), .lower = limits["below"_L1].toDouble()}; };
    m_picture->showPair(zone(hole), zone(shaft), gap + unit);
    m_picture->setToolTip(source());
}

bool TolerancePanel::read() {
    if (m_type != NONE && m_type != FIT) {
        for (auto *field : {values().upper, values().lower}) {
            if (field == values().lower && m_type == PLUS_MINUS)
                continue;
            const bool isUsed = field->enter(false) && !field->formula().isEmpty();
            if (!isUsed) {
                field->line()->setFocus();
                return false;
            }
        }
    }
    ask();
    return isAcceptable();
}

void TolerancePanel::enter() const {
    for (auto *button : m_typeButtons)
        if (button->isChecked())
            button->setFocus();
}

void TolerancePanel::nameParts(bool named) {
    const std::pair<QWidget *, const char *> parts[] = {{m_types, "SCR-MACH-02.E1"}, {m_valueBox, "SCR-MACH-02.E2"}, {m_fits, "SCR-MACH-02.E3"},
                                                        {m_codes, "SCR-MACH-02.E4"}, {m_results, "SCR-MACH-02.E5"},  {m_picture, "SCR-MACH-02.E6"}};
    for (const auto &[part, clause] : parts)
        part->setObjectName(named ? QString::fromLatin1(clause) : QString());
}
