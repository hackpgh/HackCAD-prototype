#include "measure_plate_dialog.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "length_field.h"
#include "library_parts.h"
#include "library_rail.h"
#include "plate_picture.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <hackcad/hc_library.h>

#include <QCheckBox>
#include <QDate>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRect>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

constexpr int MOST_HOLES = 12; ///< As the core takes them (R-LIB-016 C3).

/** The answer of the core to what is known of a plate. */
QJsonObject askCore(const QJsonObject &described) {
    const char *answer = nullptr;
    if (hc_measured_plate(QJsonDocument(described).toJson(QJsonDocument::Compact).constData(), &answer) != HC_OK)
        return {{u"problem"_s, QString::fromUtf8(hc_last_error())}};
    return QJsonDocument::fromJson(answer).object();
}

QVBoxLayout *rowsOf(QWidget &part) {
    auto *rows = new QVBoxLayout(&part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 8);
    return rows;
}

/** The ID under which the place of a hole is kept, such as `x3`. */
QString placeId(const QString &along, int hole) { return along + QString::number(hole); }

} // namespace

MeasurePlateDialog::MeasurePlateDialog(Project &project, LibraryRail &rail, QWidget *parent)
    : QDialog(parent), m_project(project), m_rail(rail), m_round(new QRadioButton(tr("Round"))), m_rectangular(new QRadioButton(tr("Rectangular"))),
      m_onCircle(new QRadioButton(tr("On a bolt circle"))), m_byPlace(new QRadioButton(tr("By X and Y"))), m_count(new QSpinBox),
      m_edgeToEdge(new QCheckBox(tr("Edge to edge"))), m_workedOut(quietLabel({}, true)), m_status(new QLabel), m_refusal(new QLabel),
      m_picture(new PlatePicture), m_save(new QPushButton(tr("Save"))) {
    nameScreenPart(*this, QLatin1StringView("DLG-LIB-03"), tr("Measure from my plate"));
    setWindowTitle(tr("Measure from my plate"));
    m_content = new QWidget;
    auto *columns = new QHBoxLayout(m_content);
    columns->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*columns, 24);
    auto *form = new QVBoxLayout;
    setScaledSpacing(*form, 12);
    for (auto *part : {makeShape(), makeSize(), makeThickness(), makeHoles(), makeOpening(), makeName()})
        form->addWidget(part);
    form->addStretch(1);
    columns->addLayout(form, 1);

    auto *right = new QVBoxLayout;
    setScaledSpacing(*right, 8);
    nameScreenPart(*m_picture, QLatin1StringView("DLG-LIB-03.E7"), tr("The plate to scale, with the numbers of the measures"));
    right->addWidget(m_picture);
    m_status->setObjectName(u"plateStatus"_s);
    m_refusal->setObjectName(u"plateRefusal"_s);
    for (auto *label : {m_status, m_refusal}) {
        label->setWordWrap(true);
        label->setTextFormat(Qt::PlainText);
        showsWordsFrom(*label, WordsFrom::core);
        right->addWidget(label);
    }
    // always three lines high, so that nothing moves while somebody types
    whenScaled(*m_status, [this] { // as the label measures its text: that may be a pixel more than three times a line
        m_status->setMinimumHeight(m_status->fontMetrics().boundingRect(QRect(0, 0, 1000, 1000), Qt::TextWordWrap, u"1\n2\n3"_s).height());
    });
    m_status->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    colourWords(*m_refusal, wrongColour(palette()));
    m_refusal->hide();
    right->addStretch(1);
    columns->addLayout(right);

    auto *buttons = newFormRow();
    buttons->addStretch(1);
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setAutoDefault(false);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    buttons->addWidget(cancel);
    m_save->setObjectName(u"savePlate"_s);
    m_save->setDefault(true);
    connect(m_save, &QPushButton::clicked, this, &MeasurePlateDialog::save);
    buttons->addWidget(m_save);
    m_scroll = scroll_dialog::fill(*this, m_content, buttons);

    // I2: in the order of the numbers
    QList<QWidget *> order{m_round, m_rectangular};
    for (const auto &measure : {u"diameter"_s, u"width"_s, u"height"_s, u"corner"_s, u"thickness"_s})
        order << m_measures[measure].line;
    order << m_count << m_measures[u"hole"_s].line << m_onCircle << m_byPlace << m_measures[u"circle"_s].line << m_edgeToEdge;
    for (int hole = 1; hole <= MOST_HOLES; ++hole)
        order << m_measures[placeId(u"x"_s, hole)].line << m_measures[placeId(u"y"_s, hole)].line;
    order << m_measures[u"opening"_s].line << m_measures[u"name"_s].line << m_save << cancel;
    for (qsizetype i = 1; i < order.size(); ++i)
        setTabOrder(order[i - 1], order[i]);

    m_round->setChecked(true);
    m_onCircle->setChecked(true);
    for (const auto *button : {m_round, m_onCircle})
        connect(button, &QRadioButton::toggled, this, &MeasurePlateDialog::showFields);
    connect(m_count, &QSpinBox::valueChanged, this, &MeasurePlateDialog::showFields);
    connect(m_edgeToEdge, &QCheckBox::toggled, this, &MeasurePlateDialog::follow);
    connect(&m_project, &Project::unitsChanged, this, &MeasurePlateDialog::follow);
    connect(&m_rail, &LibraryRail::read, this, &MeasurePlateDialog::follow); // a name may be taken now
    connect(&m_rail, &LibraryRail::spaceChanged, this, &MeasurePlateDialog::saved);
    m_measures[u"name"_s].line->setText(freeName());
    showFields();
    whenScaled(*this, [this] { alignLabels(); });
    m_measures[u"diameter"_s].line->setFocus();
    scroll_dialog::fit(*this, [this] { return wantedSize(); });
}

QSize MeasurePlateDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_save, 760); }

QLineEdit *MeasurePlateDialog::newLine(const QString &measure, const QString &name, const QString &how) {
    auto *line = new QLineEdit;
    line->setObjectName(measure);
    line->setAccessibleName(name);
    line->setAccessibleDescription(how); // A1
    line->setToolTip(how);
    connect(line, &QLineEdit::textChanged, this, &MeasurePlateDialog::follow);
    m_measures.insert(measure, {.line = line, .word = name});
    return line;
}

void MeasurePlateDialog::addMeasure(QVBoxLayout &rows, const QString &measure, const QString &word, const QString &how) {
    auto *part = new QWidget; // hidden with its word
    auto *row = newFormRow();
    part->setLayout(row);
    auto *line = newLine(measure, word, how);
    setScaledFixedWidth(*line, 130);
    auto *label = new QLabel;
    label->setBuddy(line);
    m_labels << label;
    m_measures[measure].label = label;
    row->addWidget(label);
    row->addWidget(line);
    row->addStretch(1);
    rows.addWidget(part);
}

QWidget *MeasurePlateDialog::makeShape() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-LIB-03.E1"), tr("Shape"));
    auto *row = newFormRow();
    part->setLayout(row);
    m_labels << new QLabel(tr("Shape:"));
    row->addWidget(m_labels.back());
    m_round->setObjectName(u"plateRound"_s);
    m_rectangular->setObjectName(u"plateRectangular"_s);
    row->addWidget(m_round);
    row->addWidget(m_rectangular);
    row->addStretch(1);
    return part;
}

QWidget *MeasurePlateDialog::makeSize() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-LIB-03.E2"), tr("Size"));
    auto *rows = rowsOf(*part);
    addMeasure(*rows, u"diameter"_s, tr("Diameter"), tr("Across the whole plate, through its middle"));
    addMeasure(*rows, u"width"_s, tr("Width"), tr("From the left edge of the plate to the right one"));
    addMeasure(*rows, u"height"_s, tr("Height"), tr("From the front edge of the plate to the back one"));
    addMeasure(*rows, u"corner"_s, tr("Corner radius"), tr("The radius of the round corners; 0 when they are square"));
    return part;
}

QWidget *MeasurePlateDialog::makeThickness() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-LIB-03.E3"), tr("Thickness"));
    addMeasure(*rowsOf(*part), u"thickness"_s, tr("Thickness"), tr("From the top of the plate to its underside, best with calipers"));
    return part;
}

QWidget *MeasurePlateDialog::makeHoles() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-LIB-03.E4"), tr("Holes"));
    auto *rows = rowsOf(*part);
    rows->addWidget(boldLabel(tr("Holes")));
    auto *number = newFormRow();
    m_labels << new QLabel(tr("Number:"));
    m_labels.back()->setBuddy(m_count);
    m_count->setObjectName(u"holeCount"_s);
    m_count->setAccessibleName(tr("Number of holes"));
    m_count->setRange(1, MOST_HOLES);
    m_count->setValue(4);
    setScaledFixedWidth(*m_count, 130);
    number->addWidget(m_labels.back());
    number->addWidget(m_count);
    number->addStretch(1);
    rows->addLayout(number);
    addMeasure(*rows, u"hole"_s, tr("Hole size"), tr("Across one screw hole where the screw goes through, not its wide part"));

    m_onCircle->setObjectName(u"holesOnCircle"_s);
    m_byPlace->setObjectName(u"holesByPlace"_s);
    auto *way = newFormRow();
    way->addWidget(m_onCircle);
    way->addWidget(m_byPlace);
    way->addStretch(1);
    rows->addLayout(way);
    m_circle = new QWidget;
    auto *circle = rowsOf(*m_circle);
    addMeasure(*circle, u"circle"_s, tr("Bolt circle"), {}); // how depends on "Edge to edge"
    m_edgeToEdge->setObjectName(u"edgeToEdge"_s);
    circle->addWidget(m_edgeToEdge);
    auto *help = quietLabel(tr("Measure from edge to edge of opposite holes"), true);
    help->setWordWrap(true);
    circle->addWidget(help);
    m_workedOut->setObjectName(u"workedOutCircle"_s);
    auto keepsRoom = m_workedOut->sizePolicy(); // so that nothing moves when it comes
    keepsRoom.setRetainSizeWhenHidden(true);
    m_workedOut->setSizePolicy(keepsRoom);
    circle->addWidget(m_workedOut);
    rows->addWidget(m_circle);
    m_byPlaces = makePlaces();
    rows->addWidget(m_byPlaces);
    return part;
}

QWidget *MeasurePlateDialog::makePlaces() {
    auto *part = new QWidget;
    auto *rows = rowsOf(*part);
    for (int hole = 1; hole <= MOST_HOLES; ++hole) {
        auto *place = new QWidget;
        auto *row = newFormRow();
        place->setLayout(row);
        m_labels << new QLabel;
        row->addWidget(m_labels.back());
        const auto add = [&](const QString &along, const QString &name, const QString &how) {
            auto *line = newLine(placeId(along, hole), name, how);
            line->setPlaceholderText(along.toUpper());
            setScaledFixedWidth(*line, 76);
            m_measures[line->objectName()].label = m_labels.back();
            row->addWidget(line);
        };
        add(u"x"_s, tr("Hole %1, X").arg(hole), tr("From the middle of the plate to the right; to the left with a minus"));
        add(u"y"_s, tr("Hole %1, Y").arg(hole), tr("From the middle of the plate to the back; to the front with a minus"));
        row->addStretch(1);
        rows->addWidget(place);
        m_places << place;
    }
    return part;
}

QWidget *MeasurePlateDialog::makeOpening() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-LIB-03.E5"), tr("Centre opening"));
    addMeasure(*rowsOf(*part), u"opening"_s, tr("Centre opening"), tr("Across the opening for the bit; empty when there is none"));
    m_measures[u"opening"_s].line->setPlaceholderText(tr("none"));
    return part;
}

QWidget *MeasurePlateDialog::makeName() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-LIB-03.E6"), tr("Name"));
    addMeasure(*rowsOf(*part), u"name"_s, tr("Name"), tr("What the plate is called in My library"));
    auto *line = m_measures[u"name"_s].line;
    line->setObjectName(u"plateName"_s);
    showsWordsFrom(*line, WordsFrom::data);
    setScaledFixedWidth(*line, 190);
    return part;
}

/** One column of words, as wide as the longest that any choice shows. */
void MeasurePlateDialog::alignLabels() {
    int widest = 0;
    for (const auto *label : std::as_const(m_labels))
        widest = std::max(widest, label->fontMetrics().horizontalAdvance(label->text()));
    for (auto *label : std::as_const(m_labels))
        label->setFixedWidth(widest + scaled(4));
}

/** Shows the fields that the shape and the way of measuring ask for; the others keep what was typed. */
void MeasurePlateDialog::showFields() {
    const bool round = m_round->isChecked();
    m_measures[u"diameter"_s].line->parentWidget()->setVisible(round);
    for (const auto &measure : {u"width"_s, u"height"_s, u"corner"_s})
        m_measures[measure].line->parentWidget()->setVisible(!round);
    m_circle->setVisible(m_onCircle->isChecked());
    m_byPlaces->setVisible(m_byPlace->isChecked());
    for (int i = 0; i < m_places.size(); ++i)
        m_places[i]->setVisible(i < m_count->value());
    m_edgeToEdge->setEnabled(m_count->value() % 2 == 0);
    m_edgeToEdge->setToolTip(m_edgeToEdge->isEnabled() ? QString() : tr("Only an even number of holes has two opposite ones"));
    for (auto it = m_measures.cbegin(); it != m_measures.cend(); ++it) {
        const auto place = it.key().mid(1).toInt();
        const auto word = place > 0 ? tr("Hole %1").arg(place) : it->word;
        const int number = PlatePicture::numberOf(place > 0 ? it.key().left(1) : it.key(), round);
        it->label->setText(number > 0 ? tr("%1  %2:").arg(number).arg(word) : tr("%1:").arg(word));
    }
    alignLabels();
    follow();
    askSizesAgain(*this);
    fitToScreen(*this, wantedSize().expandedTo(size())); // never smaller, so that nothing jumps under the pointer
}

/** Reads all fields, asks the core and shows what it says; after each key. */
void MeasurePlateDialog::follow() {
    const bool edgeToEdge = m_edgeToEdge->isChecked() && m_edgeToEdge->isEnabled();
    auto *circle = m_measures[u"circle"_s].line;
    circle->setAccessibleDescription(edgeToEdge ? tr("From the outer edge of one hole to the outer edge of the opposite one")
                                                : tr("From the middle of one hole to the middle of the opposite one, or twice the way from the "
                                                     "middle of the plate to a hole"));
    circle->setToolTip(circle->accessibleDescription());

    QString unread; // the first field with a text that is no length
    const auto read = [this, &unread](const QString &measure, int hole) -> std::optional<double> {
        const auto text = m_measures[hole > 0 ? placeId(measure, hole) : measure].line->text().trimmed();
        if (text.isEmpty())
            return std::nullopt;
        const auto length = m_project.readLength(text);
        if (!length && unread.isEmpty())
            unread = tr("%1: %2").arg(nextWords(measure, hole), m_project.problem());
        return length;
    };
    PlatePicture::Shown plate;
    plate.round = m_round->isChecked();
    plate.count = m_count->value();
    plate.byPlace = m_byPlace->isChecked();
    plate.edgeToEdge = edgeToEdge;
    QJsonObject described{{u"shape"_s, plate.round ? u"round"_s : u"rectangular"_s},
                          {u"count"_s, plate.count},
                          {u"byPlace"_s, plate.byPlace},
                          {u"edgeToEdge"_s, edgeToEdge},
                          {u"name"_s, m_measures[u"name"_s].line->text().trimmed()},
                          {u"date"_s, QDate::currentDate().toString(Qt::ISODate)}};
    const auto take = [&described, &read](const QString &measure, double *into) {
        if (const auto length = read(measure, 0)) {
            described.insert(measure, *length);
            if (into)
                *into = *length;
        }
    };
    if (plate.round) {
        take(u"diameter"_s, &plate.diameter);
    } else {
        take(u"width"_s, &plate.width);
        take(u"height"_s, &plate.height);
        take(u"corner"_s, &plate.corner);
    }
    take(u"thickness"_s, &plate.thickness);
    take(u"hole"_s, &plate.hole);
    if (plate.byPlace) {
        QJsonArray places;
        for (int hole = 1; hole <= plate.count; ++hole) {
            QJsonObject place;
            for (const auto &along : {u"x"_s, u"y"_s})
                if (const auto length = read(along, hole))
                    place.insert(along, *length);
            places.append(place);
        }
        described.insert(u"places"_s, places);
    } else {
        take(u"circle"_s, nullptr);
    }
    take(u"opening"_s, &plate.opening);

    const auto answer = askCore(described);
    plate.circle = answer[u"circle"].toDouble();
    for (const auto &hole : answer[u"holes"].toArray())
        plate.holes.append({.at = {hole[u"x"].toDouble(), hole[u"y"].toDouble()}, .outside = hole[u"outside"].toBool()});
    plate.next = answer[u"missing"].toString();
    plate.nextHole = answer[u"missingHole"].toInt();
    const bool worksOut = edgeToEdge && plate.circle > 0;
    // never empty, also while it is hidden: an empty label keeps a pixel less room than one with words
    m_workedOut->setText(tr("Bolt circle: %1").arg(worksOut ? exactLength(m_project, plate.circle) : QString()));
    m_workedOut->setVisible(worksOut);
    m_picture->setPlate(plate);
    showStatus(answer, unread);
}

/** How people call a measure, with its number, such as "3 Hole size". */
QString MeasurePlateDialog::nextWords(const QString &measure, int hole) const {
    const auto word = m_measures.value(hole > 0 ? placeId(measure, hole) : measure).word;
    const int number = PlatePicture::numberOf(measure, m_round->isChecked());
    return number > 0 ? tr("%1 %2").arg(number).arg(word) : word;
}

/** One line: what is wrong first, then what is missing (S1, S2). Save is on when there is neither. */
void MeasurePlateDialog::showStatus(const QJsonObject &answer, const QString &unread) {
    const auto &plate = m_picture->shown();
    const bool isOutside = std::ranges::any_of(plate.holes, &PlatePicture::Hole::outside);
    auto wrong = unread;
    if (wrong.isEmpty() && isOutside)
        wrong = tr("This hole is outside the plate");
    if (wrong.isEmpty())
        wrong = answer[u"problem"].toString();
    if (wrong.isEmpty() && isTaken(answer[u"id"].toString()))
        wrong = tr("The library already has a part with this name · Choose another one");
    QString text = wrong;
    if (wrong.isEmpty() && !plate.next.isEmpty()) {
        const auto how = m_measures.value(plate.nextHole > 0 ? placeId(plate.next, plate.nextHole) : plate.next).line->accessibleDescription();
        text = tr("Next: %1 · %2").arg(nextWords(plate.next, plate.nextHole), how);
    }
    m_file = text.isEmpty() ? answer[u"file"].toString() : QString();
    if (text.isEmpty())
        text = tr("Everything is measured · Save puts the plate into My library");
    if (!m_sent.isEmpty())
        text = tr("Being saved");
    m_status->setText(text);
    colourWords(*m_status, wrong.isEmpty() ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    m_picture->setAccessibleDescription(text);
    m_save->setEnabled(!m_file.isEmpty() && m_sent.isEmpty());
    m_save->setToolTip(text);
}

bool MeasurePlateDialog::isTaken(const QString &id) const {
    const auto &parts = m_rail.parts();
    return parts && !id.isEmpty() && parts->part(id);
}

/** "My router plate", or with the first number that no part has. */
QString MeasurePlateDialog::freeName() const {
    const auto name = tr("My router plate");
    for (int number = 1;; ++number) {
        const auto tried = number == 1 ? name : name + u' ' + QString::number(number);
        const auto id = askCore({{u"shape"_s, u"round"_s}, {u"count"_s, 1}, {u"name"_s, tried}, {u"date"_s, QString()}})[u"id"].toString();
        if (!isTaken(id))
            return tried;
    }
}

void MeasurePlateDialog::save() {
    if (m_file.isEmpty() || !m_sent.isEmpty())
        return;
    m_sent = m_file;
    m_refusal->hide();
    m_rail.changeSpace({{u"do"_s, u"save"_s}, {u"file"_s, m_sent}}); // beside the window
    follow();
}

void MeasurePlateDialog::saved(const QJsonObject &change, const QString &refusal) {
    if (m_sent.isEmpty() || change[u"file"].toString() != m_sent)
        return;
    m_sent.clear();
    if (refusal.isEmpty())
        return accept();
    m_refusal->setText(refusal);
    m_refusal->show();
    follow();
}
