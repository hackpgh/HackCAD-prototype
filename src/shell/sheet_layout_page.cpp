#include "sheet_layout_page.h"

#include "cards.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "length_field.h"
#include "project.h"
#include "screen_part.h"
#include "sheet_layout_drawing.h"
#include "theme.h"
#include "translations.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

SheetCanvas::SheetCanvas(QWidget *parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    whenScaled(*this, [this] {
        setMinimumSize(scaled(QSize(120, 90)));
        updateGeometry();
    });
}

void SheetCanvas::showSheet(const QJsonObject &stock, qsizetype sheet, bool isDimmed) {
    m_stock = stock;
    m_sheet = sheet;
    m_isDimmed = isDimmed;
    setAccessibleDescription(stock.isEmpty() ? QString() : SheetLayoutDrawing::heading(stock, sheet));
    update();
}

QSize SheetCanvas::sizeHint() const { return scaled(QSize(360, 90)); }

void SheetCanvas::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    if (m_isDimmed)
        painter.setOpacity(0.4);
    const auto &colours = palette();
    auto quiet = colours.color(QPalette::Text);
    quiet.setAlphaF(0.22F);
    painter.setFont(smallFont(font()));
    const double line = scaled(1.0);
    SheetLayoutDrawing::paint(painter, QRectF(rect()).adjusted(line, line, -line, -line), m_stock, m_sheet,
                              {.ink = colours.color(QPalette::Text), .quiet = quiet, .sheet = colours.color(QPalette::Base), .part = colours.color(QPalette::AlternateBase), .cut = wrongColour(colours), .line = line});
}

SheetLayoutPage::SheetLayoutPage(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_kerf(new LengthField(project)), m_keepGrain(new QCheckBox(tr("Keep grain direction"))),
      m_optimise(new QPushButton), m_said(new QLabel), m_heading(new QLabel), m_tooLarge(new QLabel), m_before(new QToolButton), m_next(new QToolButton),
      m_canvas(new SheetCanvas), m_parts(new QListWidget) {
    m_tooLarge->setObjectName(u"tooLargeForSheet"_s);
    m_tooLarge->setTextFormat(Qt::PlainText);
    m_tooLarge->setWordWrap(true);
    colourWords(*m_tooLarge, wrongColour(palette()));
    showsWordsFrom(*m_tooLarge, WordsFrom::data);
    auto *rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    rows->addWidget(makeSettings());
    rows->addWidget(m_tooLarge);
    rows->addWidget(m_sheets = makeSheets(), 1);
    rows->addStretch();
    showChosen();
    showState();
}

/** E6 and E7. */
QWidget *SheetLayoutPage::makeSettings() {
    auto *part = new QWidget;
    auto *row = newFormRow();
    setScaledSpacing(*row, 12);
    part->setLayout(row);
    auto *settings = new QWidget;
    nameScreenPart(*settings, QLatin1StringView("SCR-WOOD-08.E6"), tr("Kerf and grain"));
    auto *both = newFormRow();
    settings->setLayout(both);
    auto *word = new QLabel(tr("Kerf"));
    word->setBuddy(m_kerf);
    word->setToolTip(tr("Kerf: the width of the saw cut, which becomes dust. It is kept free between the parts"));
    m_kerf->setObjectName(u"cutListKerf"_s);
    m_kerf->setAccessibleName(tr("Kerf"));
    m_kerf->setAccessibleDescription(word->toolTip());
    setScaledFixedWidth(*m_kerf, 72);
    m_keepGrain->setObjectName(u"keepGrain"_s);
    m_keepGrain->setToolTip(tr("Grain: the direction in which the fibres run. On, no part is turned against the grain of its sheet; off, more parts may fit"));
    both->addWidget(word);
    both->addWidget(m_kerf);
    both->addWidget(m_keepGrain);
    nameScreenPart(*m_optimise, QLatin1StringView("SCR-WOOD-08.E7"), tr("Optimise"));
    m_said->setObjectName(u"layoutState"_s);
    m_said->setTextFormat(Qt::PlainText);
    row->addWidget(settings);
    row->addWidget(m_optimise);
    row->addWidget(m_said, 1);
    connect(m_kerf, &LengthField::lengthChanged, this, &SheetLayoutPage::kerfWanted);
    connect(m_keepGrain, &QCheckBox::clicked, this, &SheetLayoutPage::keepGrainWanted);
    connect(m_optimise, &QPushButton::clicked, this, [this] {
        if (m_state == State::running)
            emit cancelWanted();
        else
            emit optimiseWanted();
    });
    return part;
}

/** E5: the drawing, and beside it the same as text (A1). */
QWidget *SheetLayoutPage::makeSheets() {
    auto *part = new QWidget;
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*rows, 4);
    auto *top = newFormRow();
    m_heading->setObjectName(u"sheetHeading"_s);
    m_heading->setTextFormat(Qt::PlainText);
    showsWordsFrom(*m_heading, WordsFrom::data);
    const auto turn = [&](QToolButton &button, const QString &name, const QString &words, Qt::ArrowType arrow, int by) {
        button.setObjectName(name);
        button.setArrowType(arrow);
        button.setAutoRaise(true);
        button.setAccessibleName(words);
        button.setToolTip(words);
        button.setFocusPolicy(Qt::TabFocus);
        connect(&button, &QToolButton::clicked, this, [this, by] { choose(m_chosen + by); });
        top->addWidget(&button);
    };
    turn(*m_before, u"sheetBefore"_s, tr("The sheet before"), Qt::LeftArrow, -1);
    turn(*m_next, u"sheetNext"_s, tr("The next sheet"), Qt::RightArrow, 1);
    top->addWidget(m_heading, 1);
    auto *both = newFormRow();
    nameScreenPart(*m_canvas, QLatin1StringView("SCR-WOOD-08.E5"), tr("Parts on the sheet"));
    m_canvas->setToolTip(tr("Dashed lines with a number are the first cuts, from edge to edge, in their order"));
    m_parts->setObjectName(u"partsOnSheet"_s);
    m_parts->setAccessibleName(tr("List of the parts on the sheet"));
    m_parts->setFrameShape(QFrame::NoFrame);
    m_parts->setSelectionMode(QAbstractItemView::NoSelection);
    m_parts->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored); // as high as the drawing beside it
    m_parts->setTextElideMode(Qt::ElideRight);
    showsWordsFrom(*m_parts, WordsFrom::data);
    both->addWidget(m_canvas, 3);
    both->addWidget(m_parts, 2);
    rows->addLayout(top);
    rows->addLayout(both, 1);
    return part;
}

void SheetLayoutPage::showLayout(const QJsonObject &layout) {
    m_layout = layout;
    m_places.clear();
    QStringList tooLarge;
    for (const auto &value : layout["stocks"_L1].toArray()) {
        const auto stock = value.toObject();
        for (qsizetype i = 0; i < stock["sheets"_L1].toArray().size(); ++i)
            m_places << Place{stock, i};
        for (const auto &part : stock["tooLarge"_L1].toArray())
            tooLarge << tr("%1 · %2 does not fit a sheet of %3 × %4")
                            .arg(part["name"_L1].toString(), part["size"_L1].toString(), stock["shown"_L1]["length"_L1]["text"_L1].toString(),
                                 stock["shown"_L1]["width"_L1]["text"_L1].toString());
    }
    // trace: R-WOOD-018.C6
    m_tooLarge->setText(tooLarge.join(u'\n'));
    m_tooLarge->setVisible(!tooLarge.isEmpty());
    choose(m_chosen);
}

void SheetLayoutPage::choose(int sheet) {
    m_chosen = std::clamp(sheet, 0, std::max(0, int(m_places.size()) - 1));
    showChosen();
}

void SheetLayoutPage::showChosen() {
    const bool any = !m_places.isEmpty();
    m_sheets->setVisible(any);
    m_before->setVisible(m_places.size() > 1);
    m_next->setVisible(m_places.size() > 1);
    m_before->setEnabled(m_chosen > 0);
    m_next->setEnabled(m_chosen + 1 < m_places.size());
    m_parts->clear();
    const auto place = any ? m_places[m_chosen] : Place{};
    m_heading->setText(any ? SheetLayoutDrawing::heading(place.stock, place.sheet) : QString());
    if (any) {
        m_parts->addItems(SheetLayoutDrawing::parts(place.stock, place.sheet));
        for (int i = 0; i < m_parts->count(); ++i)
            m_parts->item(i)->setToolTip(m_parts->item(i)->text());
    }
    m_canvas->showSheet(place.stock, place.sheet, m_state != State::current);
}

void SheetLayoutPage::showSettings(const QJsonObject &settings) {
    if (settings.isEmpty())
        return;
    m_kerf->setLength(settings["kerf"_L1].toDouble());
    const QSignalBlocker quiet(m_keepGrain);
    m_keepGrain->setChecked(settings["keepGrain"_L1].toBool());
}

void SheetLayoutPage::setState(State state) {
    m_state = state;
    showState();
    showChosen();
}

// trace: R-WOOD-018.C7, C9
void SheetLayoutPage::showState() {
    m_optimise->setText(m_state == State::running ? tr("Cancel") : tr("Optimise"));
    m_optimise->setAccessibleName(m_optimise->text());
    m_optimise->setToolTip(m_state == State::running ? tr("Stops working out the layout") : tr("Works out again how the parts lie on the sheets"));
    const auto words = [this] {
        switch (m_state) {
        case State::none: return tr("No layout yet · Click Optimise");
        case State::running: return tr("Working out the layout…");
        case State::current: return m_places.isEmpty() ? tr("No parts from sheets · Give a part a sheet stock") : QString();
        case State::outOfDate: return tr("Out of date: the parts or settings changed · Optimise");
        case State::failed: return tr("The layout could not be worked out");
        }
        return QString();
    }();
    m_said->setText(words);
    colourWords(*m_said, m_state == State::outOfDate || m_state == State::failed ? checkColour(palette()) : palette().color(QPalette::WindowText));
}

QList<PaperPage> SheetLayoutPage::pages(const QString &project, bool onLetter) const { return SheetLayoutDrawing::pages(m_layout, project, onLetter); }
