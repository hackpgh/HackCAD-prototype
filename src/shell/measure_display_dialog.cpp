#include "measure_display_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "length_field.h"
#include "library_rail.h"
#include "measured_part.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <hackcad/hc_library.h>

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRect>
#include <QStackedLayout>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>

using Qt::StringLiterals::operator""_L1;
using Qt::StringLiterals::operator""_s;

namespace {

constexpr double CENTRED = 0.005; ///< In mm: nobody reads less from a calliper.

/** The readings as the schema names them. */
constexpr std::array KEYS = {"width", "height", "thickness", "pictureWidth", "pictureHeight", "left", "top"};

/** So high that three lines fit, as nothing may move while somebody types. */
void keepLines(QLabel &label) {
    label.setWordWrap(true);
    label.setTextFormat(Qt::PlainText);
    label.setAlignment(Qt::AlignTop | Qt::AlignLeft);
    whenScaled(label, [&label] { label.setMinimumHeight(label.fontMetrics().boundingRect(QRect(0, 0, 1000, 1000), Qt::TextWordWrap, u"1\n2\n3"_s).height()); });
}

} // namespace

MeasureDisplayDialog::MeasureDisplayDialog(Project &project, LibraryRail &rail, QWidget *parent)
    : QDialog(parent), m_project(project), m_part(new MeasuredPart(rail, hc_measured_display, this)), m_picture(new DisplayPicture), m_count(quietLabel({}, true)),
      m_hint(new QLabel), m_sentence(new QLabel), m_refusal(new QLabel), m_name(new QLineEdit), m_back(new QPushButton(tr("Back"))),
      m_next(new QPushButton(tr("Next"))), m_save(new QPushButton(tr("Save"))) {
    nameScreenPart(*this, QLatin1StringView("DLG-ELEC-08"), tr("Measure my display"));
    setWindowTitle(tr("Measure my display"));
    m_content = new QWidget;
    auto *columns = new QHBoxLayout(m_content);
    columns->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*columns, 24);
    auto *left = new QVBoxLayout;
    setScaledSpacing(*left, 8);
    nameScreenPart(*m_picture, QLatin1StringView("DLG-ELEC-08.E1"), tr("The display to scale, with the distance to measure"));
    left->addWidget(m_picture);
    m_count->setObjectName(u"displayCount"_s);
    left->addWidget(m_count);
    left->addStretch(1);
    columns->addLayout(left);

    auto *right = new QVBoxLayout;
    setScaledSpacing(*right, 12);
    right->addWidget(makeReadings());
    nameScreenPart(*m_sentence, QLatin1StringView("DLG-ELEC-08.E3"), tr("Where the picture is"));
    m_refusal->setObjectName(u"displayRefusal"_s);
    for (auto *label : {m_hint, m_sentence, m_refusal}) {
        label->setWordWrap(true);
        label->setTextFormat(Qt::PlainText);
        showsWordsFrom(*label, WordsFrom::core);
    }
    keepLines(*m_sentence);
    right->addWidget(m_sentence);
    right->addWidget(makeName());
    colourWords(*m_refusal, wrongColour(palette()));
    m_refusal->hide();
    right->addWidget(m_refusal);
    right->addStretch(1);
    columns->addLayout(right, 1);

    auto *buttons = newFormRow();
    auto *cancel = new QPushButton(tr("Cancel"));
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_back, &QPushButton::clicked, this, &MeasureDisplayDialog::back);
    connect(m_next, &QPushButton::clicked, this, &MeasureDisplayDialog::next);
    connect(m_save, &QPushButton::clicked, this, [this] {
        m_refusal->hide();
        m_part->save(m_file);
        follow();
    });
    m_back->setObjectName(u"displayBack"_s);
    m_next->setObjectName(u"displayNext"_s);
    m_save->setObjectName(u"saveDisplay"_s);
    buttons->addStretch(1);
    for (auto *button : {cancel, m_back, m_next, m_save}) {
        button->setAutoDefault(false); // Enter is Next, and Save at the end, whatever has the focus
        buttons->addWidget(button);
    }
    m_scroll = scroll_dialog::fill(*this, m_content, buttons);

    connect(m_part, &MeasuredPart::saved, this, &QDialog::accept);
    connect(m_part, &MeasuredPart::refused, this, [this](const QString &reason) {
        m_refusal->setText(reason);
        m_refusal->show();
        follow();
    });
    connect(&rail, &LibraryRail::read, this, &MeasureDisplayDialog::follow); // a name may be taken now
    connect(&m_project, &Project::unitsChanged, this, &MeasureDisplayDialog::showStep);
    m_name->setText(m_part->freeName(tr("My display")));
    connect(m_name, &QLineEdit::textChanged, this, &MeasureDisplayDialog::follow);
    whenScaled(*this, [this] { alignWords(); });
    showStep();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

QSize MeasureDisplayDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_save, 820); }

QWidget *MeasureDisplayDialog::makeReadings() {
    const std::array words = {tr("Display width"), tr("Display height"), tr("Thickness"), tr("Picture width"), tr("Picture height"), tr("Left edge to picture"),
                              tr("Top edge to picture")};
    const std::array hints = {tr("Hold the display as you will look at it. Close the jaws on its left and right edges, glass or board, whichever is wider."),
                              tr("Close the jaws on its top and bottom edges, without plugs and cables."),
                              tr("Close the jaws on the glass and on the back of the board, beside the parts on it."),
                              tr("Switch the display on. Measure only what lights up, from left to right, not the dark frame around it."),
                              tr("Measure what lights up from top to bottom."),
                              tr("Rest the depth rod on the left edge and slide it to the picture."),
                              tr("Rest the depth rod on the top edge and slide it to the picture.")};
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-ELEC-08.E2"), tr("Readings"));
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    for (std::size_t i = 0; i < m_rows.size(); ++i) {
        auto &row = m_rows[i];
        row = {.mark = new QLabel, .word = new QLabel(words[i]), .value = new QLabel, .line = new QLineEdit, .places = new QStackedLayout};
        row.line->setObjectName(QLatin1StringView(KEYS[i]));
        row.line->setAccessibleName(words[i]);
        row.line->setAccessibleDescription(hints[i]); // A1
        row.word->setBuddy(row.line);
        row.value->setObjectName(row.line->objectName() + "Read"_L1);
        row.places->addWidget(row.value);
        row.places->addWidget(row.line);
        auto *place = new QWidget; // as high as the field, whichever of them shows
        place->setLayout(row.places);
        setScaledFixedWidth(*place, 130);
        connect(row.line, &QLineEdit::textEdited, this, &MeasureDisplayDialog::follow);
        auto *line = newFormRow();
        line->addWidget(row.mark);
        line->addWidget(row.word);
        line->addWidget(place);
        line->addStretch(1);
        rows->addLayout(line);
    }
    m_hint->setObjectName(u"displayHint"_s);
    keepLines(*m_hint);
    rows->addWidget(m_hint);
    return part;
}

QWidget *MeasureDisplayDialog::makeName() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-ELEC-08.E4"), tr("Name"));
    auto *row = newFormRow();
    part->setLayout(row);
    auto *word = new QLabel(tr("Name:"));
    word->setBuddy(m_name);
    m_name->setObjectName(u"displayName"_s);
    m_name->setAccessibleName(tr("Name"));
    m_name->setAccessibleDescription(tr("What the display is called in My library"));
    m_name->setToolTip(m_name->accessibleDescription());
    showsWordsFrom(*m_name, WordsFrom::data);
    setScaledFixedWidth(*m_name, 200);
    row->addWidget(word);
    row->addWidget(m_name);
    row->addStretch(1);
    return part;
}

/** The marks and the words in columns, as wide as the widest. */
void MeasureDisplayDialog::alignWords() {
    int words = 0, marks = 0;
    for (const auto &row : m_rows) {
        words = std::max(words, row.word->fontMetrics().horizontalAdvance(row.word->text()));
        marks = std::max({marks, row.mark->fontMetrics().horizontalAdvance(u'✓'), row.mark->fontMetrics().horizontalAdvance(u'0')});
    }
    for (const auto &row : m_rows) {
        row.mark->setFixedWidth(marks + scaled(4));
        row.word->setFixedWidth(words + scaled(4));
    }
}

/** What was taken before this reading, and what is typed for it. */
DisplayPicture::Readings MeasureDisplayDialog::readings(int until) const {
    DisplayPicture::Readings read;
    std::copy_n(m_lengths.begin(), std::min(until + 1, int(read.size())), read.begin());
    return read;
}

QJsonObject MeasureDisplayDialog::described(int until) const {
    QJsonObject described{{u"name"_s, m_name->text().trimmed()}};
    const auto read = readings(until);
    for (std::size_t i = 0; i < read.size(); ++i)
        if (read[i])
            described.insert(QLatin1StringView(KEYS[i]), *read[i]);
    return described;
}

/** Takes the reading, unless it cannot be: then it stays, and the hint says why. */
void MeasureDisplayDialog::next() {
    if (m_step == DisplayPicture::Count)
        return;
    const auto &line = *m_rows[m_step].line;
    const auto refuse = [this](const QString &why) {
        m_hint->setText(why);
        colourWords(*m_hint, wrongColour(palette()));
        m_rows[m_step].line->setAccessibleDescription(why); // it has the focus, and a screen reader says what is wrong with it
        m_rows[m_step].line->selectAll();
        m_rows[m_step].line->setFocus();
    };
    const auto text = line.text().trimmed();
    if (text.isEmpty())
        return refuse(tr("Type what the calliper shows first."));
    const auto length = m_project.readLength(text);
    if (!length)
        return refuse(m_project.problem());
    const auto before = m_lengths[m_step];
    m_lengths[m_step] = length;
    if (const auto answer = m_part->ask(described(m_step)); answer.contains(u"fault")) {
        m_lengths[m_step] = before;
        return refuse(faultWords(answer[u"fault"].toObject()));
    } else if (answer.contains(u"problem")) {
        m_lengths[m_step] = before;
        return refuse(answer[u"problem"].toString());
    }
    ++m_step;
    showStep();
}

void MeasureDisplayDialog::back() {
    if (m_step > 0)
        --m_step;
    showStep();
}

/** Shows the field of the reading that is asked for, and the values of those before it. */
void MeasureDisplayDialog::showStep() {
    const bool isDone = m_step == DisplayPicture::Count;
    for (int i = 0; i < DisplayPicture::Count; ++i) {
        auto &row = m_rows[i];
        const bool isTaken = i < m_step;
        row.mark->setText(isTaken ? u"✓"_s : QString::number(i + 1));
        row.value->setText(m_lengths[i] && i != m_step ? exactLength(m_project, *m_lengths[i]) : QString());
        row.places->setCurrentIndex(i == m_step ? 1 : 0);
        row.word->setEnabled(i <= m_step);
        row.value->setEnabled(isTaken);
    }
    m_next->setDefault(!isDone);
    m_save->setDefault(isDone);
    m_back->setEnabled(m_step > 0);
    m_next->setEnabled(!isDone);
    QWidget *field = isDone ? m_name : m_rows[m_step].line;
    if (isDone)
        m_name->selectAll();
    else
        m_rows[m_step].line->selectAll();
    field->setFocus();
    follow();
}

/** The picture, the hint and the sentence, after each key and each step. */
void MeasureDisplayDialog::follow() {
    const bool isDone = m_step == DisplayPicture::Count;
    auto shown = readings(DisplayPicture::Count);
    if (!isDone) { // the picture follows what is typed, as far as it can be read
        const auto typed = m_rows[m_step].line->text().trimmed();
        shown[m_step] = typed.isEmpty() ? std::nullopt : m_project.readLength(typed);
    }
    m_picture->showReadings(shown, m_step);
    m_count->setText(isDone ? tr("All %1 measurements are there").arg(int(DisplayPicture::Count)) : tr("Measurement %1 of %2").arg(m_step + 1).arg(int(DisplayPicture::Count)));
    m_picture->setAccessibleDescription(m_count->text());

    const auto answer = isDone ? m_part->ask(described(m_step)) : QJsonObject{};
    m_id = answer[u"id"].toString();
    m_file = answer[u"file"].toString();
    m_sentence->setText(isDone ? offsetWords(answer[u"right"].toDouble(), answer[u"up"].toDouble()) : tr("After the last measurement it says here how far the picture is from the middle."));
    QString wrong = answer[u"problem"].toString();
    if (isDone && m_name->text().trimmed().isEmpty())
        wrong = tr("Type a name for the display.");
    else if (isDone && wrong.isEmpty() && m_part->isTaken(m_id) && !m_part->isSaving())
        wrong = tr("The library already has a part with this name · Choose another one");
    if (!wrong.isEmpty())
        m_file.clear();
    if (!isDone) {
        static const char *const HINT = "measurementHint";
        auto &line = *m_rows[m_step].line;
        if (!line.property(HINT).isValid())
            line.setProperty(HINT, line.accessibleDescription());
        line.setAccessibleDescription(line.property(HINT).toString()); // after a refusal it says again how to measure
        m_hint->setText(line.accessibleDescription());
    } else {
        m_hint->setText(!wrong.isEmpty() ? wrong : m_part->isSaving() ? tr("Being saved") : tr("Save puts the display into My library and into this project."));
    }
    colourWords(*m_hint, wrong.isEmpty() ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    m_save->setEnabled(!m_file.isEmpty() && !m_part->isSaving());
    m_save->setToolTip(isDone ? m_hint->text() : tr("Take all seven measurements first"));
}

/** What cannot be, and by how much (S1, S2). */
QString MeasureDisplayDialog::faultWords(const QJsonObject &fault) const {
    const auto kind = fault[u"kind"].toString();
    const auto amount = exactLength(m_project, fault[u"amount"].toDouble());
    if (kind == u"wider")
        return tr("The picture can't be wider than the display (%1).").arg(amount);
    if (kind == u"higher")
        return tr("The picture can't be higher than the display (%1).").arg(amount);
    if (kind == u"right")
        return tr("These numbers put the picture %1 past the right edge.").arg(amount);
    if (kind == u"bottom")
        return tr("These numbers put the picture %1 past the bottom edge.").arg(amount);
    return kind == u"negative" ? tr("This can't be less than 0.") : tr("This must be more than 0.");
}

/** Where the middle of the picture is, as seen from the middle of the display (E3). */
QString MeasureDisplayDialog::offsetWords(double right, double up) const {
    const auto sideways = exactLength(m_project, std::abs(right)), upright = exactLength(m_project, std::abs(up));
    const bool isLevel = std::abs(up) < CENTRED;
    if (std::abs(right) < CENTRED)
        return isLevel ? tr("The picture is in the middle of the display.")
                       : (up > 0 ? tr("The picture is %1 above the centre.") : tr("The picture is %1 below the centre.")).arg(upright);
    if (isLevel)
        return (right > 0 ? tr("The picture is %1 right of centre.") : tr("The picture is %1 left of centre.")).arg(sideways);
    const auto sentence = right > 0 ? (up > 0 ? tr("The picture is %1 right of centre and %2 above it.") : tr("The picture is %1 right of centre and %2 below it."))
                                    : (up > 0 ? tr("The picture is %1 left of centre and %2 above it.") : tr("The picture is %1 left of centre and %2 below it."));
    return sentence.arg(sideways, upright);
}
