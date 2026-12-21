#include "printer_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "steady_scroll_area.h"
#include "theme.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QDate>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <optional>
#include <utility>

namespace {

/** The words of a gap, by its name, in the order of the table (R-PRT-002 C2 for Tight, Normal and Loose). */
struct GapWords {
    const char *name;
    const char *words;
};
constexpr std::array GAP_WORDS{GapWords{.name = "press", .words = QT_TRANSLATE_NOOP("PrinterDialog", "Tight · press fits")},
                               GapWords{.name = "slip", .words = QT_TRANSLATE_NOOP("PrinterDialog", "Normal · sliding fits")},
                               GapWords{.name = "run", .words = QT_TRANSLATE_NOOP("PrinterDialog", "Running · turning parts")},
                               GapWords{.name = "hinge", .words = QT_TRANSLATE_NOOP("PrinterDialog", "Loose · print-in-place hinges")},
                               GapWords{.name = "clear", .words = QT_TRANSLATE_NOOP("PrinterDialog", "Clearance · drop-in parts")}};

constexpr double LARGEST_GAP = 2;

/** "3 Dec". */
QString dayText(const QDate &date) { return QLocale().toString(date, QStringLiteral("d MMM")); }

/** The colours of a field that holds a wrong value, or of one that does not. */
void markWrong(QWidget &widget, bool wrong) {
    auto colours = widget.parentWidget() ? widget.parentWidget()->palette() : widget.palette();
    if (wrong)
        colours.setColor(QPalette::Text, wrongColour(colours));
    widget.setPalette(colours);
}

/** A gap as typed; nothing when it is no number. */
std::optional<double> typedGap(const QLineEdit &field) {
    bool number = false;
    const double value = QLocale().toDouble(field.text().trimmed(), &number);
    if (!number)
        return {};
    return value;
}

} // namespace

QString PrinterDialog::printerOf(const Project &project) {
    const auto view = project.query(QStringLiteral("bed_check"));
    if (!view)
        return {};
    return QJsonDocument::fromJson(*view).object()[QLatin1String("printer")].toObject()[QLatin1String("id")].toString();
}

PrinterDialog::PrinterDialog(Project &project, const Settings &settings, QWidget *parent)
    : QDialog(parent), m_project(project), m_profiles(settings), m_chosen(printerOf(project)) {
    setObjectName(QStringLiteral("DLG-PRINT-01"));
    setWindowTitle(tr("Printer"));

    // E1: the cards, and the line of S1 above them while the project has no printer.
    auto *left = new QVBoxLayout;
    setScaledSpacing(*left, 8);
    left->addWidget(boldLabel(tr("Printers")));
    if (m_chosen.isEmpty()) {
        auto *first = quietLabel(tr("Pick the printer you will use. You can change it later."));
        first->setObjectName(QStringLiteral("noPrinterYet"));
        first->setWordWrap(true);
        left->addWidget(first);
    }
    auto *cards = new QWidget;
    nameScreenPart(*cards, QLatin1StringView("DLG-PRINT-01.E1"), tr("Printers"));
    m_cards = new QVBoxLayout(cards);
    m_cards->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_cards, 8);
    left->addWidget(cards);
    left->addStretch();

    m_content = new QWidget;
    auto *columns = new QHBoxLayout(m_content);
    columns->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*columns, 20);
    columns->addLayout(left, 1);
    columns->addWidget(makeDetails(), 2);
    m_scroll = new SteadyScrollArea; // for many printers, or large letters on a small screen
    m_scroll->setWidget(m_content);
    m_scroll->setFocusPolicy(Qt::NoFocus);

    // E5, and Cancel for I3.
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(QStringLiteral("cancelPrinter"));
    cancel->setAutoDefault(false);
    m_use = new QPushButton(tr("Use this printer"));
    nameScreenPart(*m_use, QLatin1StringView("DLG-PRINT-01.E5"), tr("Use this printer"));
    m_use->setDefault(true);
    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(m_use);

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 14);
    layout->addWidget(m_scroll, 1);
    layout->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_use, &QPushButton::clicked, this, &PrinterDialog::use);
    showCards();
    select(m_chosen);
    makeRoomToHit(*this);
    fitToScreen(*this, wantedSize());
    fitWhenScaled(*this, [this] { return wantedSize(); });
}

QSize PrinterDialog::wantedSize() const {
    const int width = std::min(std::max(m_content->sizeHint().width(), scaled(846)), roomFor(*this).width() - scaled(34));
    const int height = std::min(m_scroll->contentHeight(width), scaled(560)); // more printers than that scroll
    return {width + scaled(34), height + m_use->sizeHint().height() + scaled(48)};
}

/** Makes room for what has come into the dialog; it never gets smaller under the pointer. */
void PrinterDialog::makeRoom() {
    askSizesAgain(*this);
    fitToScreen(*this, wantedSize().expandedTo(size()));
}

/** E2, E3 and E4: the profile that is selected, its gaps, and the button that edits them. */
QWidget *PrinterDialog::makeDetails() {
    m_details = new QWidget;
    auto *right = new QVBoxLayout(m_details);
    right->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*right, 8);
    m_name = boldLabel({});
    m_name->setObjectName(QStringLiteral("printerName"));
    m_owner = quietLabel({});
    m_owner->setObjectName(QStringLiteral("printerOwner"));
    auto *details = new QWidget;
    nameScreenPart(*details, QLatin1StringView("DLG-PRINT-01.E2"), tr("Profile details"));
    auto *grid = new QGridLayout(details);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 6);
    m_volume = new QLabel;
    m_nozzle = new QLabel;
    m_slots = new QLabel;
    m_sources = quietLabel({}, true);
    m_sources->setWordWrap(true);
    m_sources->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_volume->setObjectName(QStringLiteral("buildVolume"));
    m_nozzle->setObjectName(QStringLiteral("nozzle"));
    m_slots->setObjectName(QStringLiteral("slots"));
    m_sources->setObjectName(QStringLiteral("sources"));
    int line = 0;
    for (auto *whole : {m_name, m_owner})
        grid->addWidget(whole, line++, 0, 1, 2);
    for (const auto &[words, value] : {std::pair{tr("Build volume"), m_volume}, {tr("Nozzle"), m_nozzle}, {tr("Slots"), m_slots}}) {
        grid->addWidget(quietLabel(words), line, 0);
        grid->addWidget(value, line++, 1);
    }
    grid->addWidget(m_sources, line, 0, 1, 2);
    grid->setColumnStretch(1, 1);
    right->addWidget(details);

    right->addWidget(boldLabel(tr("Clearances")));
    auto *table = new QWidget;
    nameScreenPart(*table, QLatin1StringView("DLG-PRINT-01.E3"), tr("Clearances"));
    auto *gaps = new QGridLayout(table);
    gaps->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*gaps, 6);
    int row = 0;
    for (const auto &words : GAP_WORDS) {
        const auto name = QString::fromLatin1(words.name);
        GapRow gap{.name = name, .value = new QLabel, .origin = quietLabel({}), .field = new QLineEdit};
        gap.value->setObjectName(QStringLiteral("gap-") + name);
        gap.field->setObjectName(QStringLiteral("gapField-") + name);
        gap.field->setAccessibleName(tr(words.words));
        setScaledFixedWidth(*gap.field, 80);
        gap.field->hide();
        connect(gap.field, &QLineEdit::textEdited, this, &PrinterDialog::check);
        auto *value = new QHBoxLayout;
        value->setContentsMargins(0, 0, 0, 0);
        value->addWidget(gap.value);
        value->addWidget(gap.field);
        auto *use = new QLabel(tr(words.words));
        use->setWordWrap(true); // with large letters
        gaps->addWidget(use, row, 0);
        gaps->addLayout(value, row, 1);
        gaps->addWidget(quietLabel(QStringLiteral("printer.") + name), row, 2);
        gaps->addWidget(gap.origin, row, 3);
        m_gaps << gap;
        ++row;
    }
    gaps->setColumnStretch(0, 1);
    gaps->setColumnStretch(3, 1);
    right->addWidget(table);
    m_problem = new QLabel;
    m_problem->setObjectName(QStringLiteral("gapProblem"));
    m_problem->setWordWrap(true);
    m_problem->hide();
    right->addWidget(m_problem);
    auto *editRow = new QHBoxLayout;
    m_edit = new QPushButton(tr("Edit clearances"));
    nameScreenPart(*m_edit, QLatin1StringView("DLG-PRINT-01.E4"), tr("Edit clearances"));
    m_edit->setAutoDefault(false);
    m_copyNote = quietLabel(tr("Saved as your own copy"));
    m_copyNote->setObjectName(QStringLiteral("savedAsCopy"));
    editRow->addWidget(m_edit);
    editRow->addWidget(m_copyNote);
    editRow->addStretch();
    right->addLayout(editRow);
    right->addStretch();
    connect(m_edit, &QPushButton::clicked, this, [this] {
        if (m_editing)
            save();
        else
            edit(true);
    });
    return m_details;
}

/** A card for each printer; the project's is checked and has the focus (A1: the arrow keys move between them). */
void PrinterDialog::showCards() {
    for (const auto &printer : m_profiles.printers()) {
        auto *card = new TypeCard(TypeCard::Large, pictureOfType(QStringLiteral("print3d")), printer.name,
                                  tr("%1 · %2").arg(PrinterProfiles::volumeText(printer), PrinterProfiles::slotsText(printer.slotCount)));
        card->setObjectName(QStringLiteral("printer-") + printer.id);
        connect(card, &QRadioButton::toggled, this, [this, id = printer.id](bool on) {
            if (on)
                select(id);
        });
        connect(card, &TypeCard::doubleClicked, this, [this, id = printer.id] {
            select(id);
            use();
        });
        m_cards->addWidget(card);
        m_cardList << card;
    }
    m_cards->addStretch();
}

void PrinterDialog::select(const QString &id) {
    if (m_editing)
        edit(false);
    m_selected = m_profiles.find(id) ? id : QString();
    for (auto *card : std::as_const(m_cardList))
        if (card->objectName() == QStringLiteral("printer-") + m_selected && !card->isChecked()) {
            card->setChecked(true);
            card->setFocus();
        }
    showDetails();
}

void PrinterDialog::showDetails() {
    const auto *printer = m_profiles.find(m_selected);
    m_details->setEnabled(printer);
    m_use->setEnabled(printer);
    m_name->setText(printer ? printer->name : tr("No printer is selected"));
    m_copyNote->setVisible(printer && printer->owner != QLatin1String("member"));
    if (!printer) {
        for (auto *label : {m_owner, m_volume, m_nozzle, m_slots, m_sources})
            label->clear();
        for (const auto &gap : std::as_const(m_gaps)) {
            gap.value->clear();
            gap.origin->clear();
        }
        return;
    }
    m_owner->setText(printer->owner == QLatin1String("member")  ? tr("Your own profile")
                     : printer->owner == QLatin1String("space") ? tr("A profile of the space")
                                                                : tr("Comes with HackCAD"));
    m_volume->setText(PrinterProfiles::volumeText(*printer));
    m_nozzle->setText(tr("%1 mm").arg(PrinterProfiles::number(printer->nozzle)));
    m_slots->setText(QString::number(printer->slotCount));
    QStringList sources;
    for (const auto *field : {"build_volume", "nozzle", "slots", "clearances"})
        if (const auto source = printer->sources.value(QLatin1String(field)); !source.isEmpty())
            sources << source;
    m_sources->setText(sources.join(QLatin1Char('\n')));
    for (const auto &gap : std::as_const(m_gaps)) {
        const auto *values = printer->gap(gap.name);
        const auto value = values ? PrinterProfiles::number(values->value) : QString();
        gap.value->setText(tr("%1 mm").arg(value));
        gap.field->setText(value);
        if (!values || values->origin == QLatin1String("default"))
            gap.origin->setText(tr("%1 profile").arg(printer->name));
        else if (values->origin == QLatin1String("edited"))
            gap.origin->setText(tr("edited, %1").arg(dayText(values->date)));
        else
            gap.origin->setText(tr("from %1, %2").arg(values->origin, dayText(values->date)));
    }
}

/** E4: the values as fields, or as text again. */
void PrinterDialog::edit(bool editing) {
    m_editing = editing;
    m_edit->setText(editing ? tr("Save to my printers") : tr("Edit clearances"));
    for (const auto &gap : std::as_const(m_gaps)) {
        gap.value->setVisible(!editing);
        gap.field->setVisible(editing);
    }
    if (editing) {
        if (!m_gaps.isEmpty())
            m_gaps.first().field->setFocus();
        makeRoom(); // the fields are taller than the texts
        return;
    }
    showDetails();
    check();
}

/** S3: each field holds a gap of 0 to 2 mm, or it turns red, the reason shows and Save does not work. */
void PrinterDialog::check() {
    bool wrong = false;
    for (const auto &gap : std::as_const(m_gaps)) {
        const auto value = typedGap(*gap.field);
        const bool bad = m_editing && (!value || *value < 0 || *value > LARGEST_GAP);
        markWrong(*gap.field, bad);
        wrong = wrong || bad;
    }
    m_edit->setEnabled(!wrong);
    const auto problem = wrong ? tr("Enter a gap between 0 and 2 mm") : QString();
    if (problem == m_problem->text())
        return;
    say(problem);
}

/** Shows why the gaps cannot be saved, in red, and says it to screen readers; nothing hides it. */
void PrinterDialog::say(const QString &problem) {
    auto colours = palette();
    colours.setColor(QPalette::WindowText, wrongColour(palette()));
    m_problem->setPalette(colours);
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty());
    if (problem.isEmpty())
        return;
    makeRoom();
    m_scroll->ensureWidgetVisible(m_problem);
    QAccessibleAnnouncementEvent event(this, problem);
    QAccessible::updateAccessibility(&event);
}

/** Saves the gaps that changed as the member's own profile; when the project uses that printer, it uses the new gaps too. */
void PrinterDialog::save() {
    const auto *printer = m_profiles.find(m_selected);
    if (!printer)
        return;
    QMap<QString, double> changed;
    for (const auto &gap : std::as_const(m_gaps)) {
        const auto value = typedGap(*gap.field);
        if (!value)
            return check();
        if (const auto *was = printer->gap(gap.name); !was || PrinterProfiles::number(was->value) != PrinterProfiles::number(*value))
            changed.insert(gap.name, *value);
    }
    if (!changed.isEmpty()) {
        if (const auto problem = m_profiles.save(m_selected, changed, QDate::currentDate()); !problem.isEmpty())
            return say(problem);
        if (m_selected == m_chosen)
            if (const auto *saved = m_profiles.find(m_selected))
                m_project.execute(commandText(QStringLiteral("set_printer"), {{QStringLiteral("printer"), saved->source}}, {}));
    }
    edit(false);
}

/** E5 and I2: the selected printer becomes the project's, as one step of undo; the same printer again changes nothing. */
void PrinterDialog::use() {
    const auto *printer = m_profiles.find(m_selected);
    if (!printer)
        return;
    if (m_editing)
        edit(false);
    if (m_selected != m_chosen)
        m_project.execute(commandText(QStringLiteral("set_printer"), {{QStringLiteral("printer"), printer->source}}, {}));
    accept();
}
