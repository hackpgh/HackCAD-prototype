#include "metal_shelf.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "sentence_button.h"
#include "stock_cards.h"
#include "translations.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRegularExpression>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <functional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int SIZE = Qt::UserRole; ///< The ID of the stock on a row; a heading has none.

struct ShapeShown {
    const char *id, *name;
};
/** The shapes of E1; a tube is a round or a square one. */
constexpr std::array SHAPES{ShapeShown{"bar", QT_TRANSLATE_NOOP("MetalShelf", "Flat bar")}, ShapeShown{"plate", QT_TRANSLATE_NOOP("MetalShelf", "Plate")},
                            ShapeShown{"round", QT_TRANSLATE_NOOP("MetalShelf", "Round")}, ShapeShown{"square", QT_TRANSLATE_NOOP("MetalShelf", "Square")},
                            ShapeShown{"tube", QT_TRANSLATE_NOOP("MetalShelf", "Tube")}, ShapeShown{"angle", QT_TRANSLATE_NOOP("MetalShelf", "Angle")}};

/** The size in the units it is sold by, as on the rows: "1/4 × 2 in". */
QString sizeWords(const LibraryStock &stock) {
    const auto &cross = (stock.isInches ? stock.in : stock.mm).cross;
    if (!stock.isTube())
        return cross;
    return (stock.form == "round_tube"_L1 ? MetalShelf::tr("Round %1") : MetalShelf::tr("Square %1")).arg(cross);
}

/** A number up to 63 in words. */
QString numberWord(int number) {
    static constexpr std::array ONES{"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen",
                                     "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"};
    static constexpr std::array TENS{"", "", "twenty", "thirty", "forty", "fifty", "sixty"};
    if (number < 0 || number > 69)
        return QString::number(number);
    if (number < 20)
        return QLatin1String(ONES[number]);
    const auto tens = QLatin1String(TENS[number / 10]);
    return number % 10 ? tens + u'-' + QLatin1String(ONES[number % 10]) : QString(tens);
}

/** "1-1/4" as "one and one quarter"; decimals and metric numbers stay as they are, as a screen reader says them well. */
QString inWords(const QString &number) {
    static const QRegularExpression WITH_FRACTION(u"^(?:(\\d+)[- ])?(\\d+)/(\\d+)$"_s), WHOLE(u"^\\d+$"_s);
    if (WHOLE.match(number).hasMatch())
        return numberWord(number.toInt());
    const auto read = WITH_FRACTION.match(number);
    if (!read.hasMatch())
        return number;
    const int parts = read.captured(2).toInt();
    const QHash<int, QString> names{{2, u"half"_s}, {4, u"quarter"_s}, {8, u"eighth"_s}, {16, u"sixteenth"_s}, {32, u"thirty-second"_s}, {64, u"sixty-fourth"_s}};
    const auto name = names.value(read.captured(3).toInt());
    if (name.isEmpty())
        return number;
    const auto fraction = numberWord(parts) + u' ' + name + (parts > 1 ? u"s"_s : QString());
    return read.captured(1).isEmpty() ? fraction : numberWord(read.captured(1).toInt()) + u" and "_s + fraction;
}

/** The sizes: headings, and rows that can be dragged into the view. */
class SizeList : public QListWidget {
public:
    explicit SizeList(std::function<QString()> dragged) : m_dragged(std::move(dragged)) {
        setDragEnabled(true);
        setDragDropMode(QAbstractItemView::DragOnly);
        setDefaultDropAction(Qt::CopyAction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
    /** Takes the room there is: the area around the shelf scrolls only where not even the least height fits. */
    QSize sizeHint() const override { return {QListWidget::sizeHint().width(), minimumHeight()}; }

protected:
    QMimeData *mimeData(const QList<QListWidgetItem *> &) const override { return StockCards::dragData(m_dragged()); }

private:
    std::function<QString()> m_dragged;
};

} // namespace

QString spokenSize(const LibraryStock &stock) {
    const auto name = stock.form == "round_tube"_L1    ? MetalShelf::tr("Round tube")
                      : stock.form == "square_tube"_L1 ? MetalShelf::tr("Square tube")
                      : stock.form == "round"_L1       ? MetalShelf::tr("Round bar")
                      : stock.form == "square"_L1      ? MetalShelf::tr("Square bar")
                      : stock.form == "bar"_L1         ? MetalShelf::tr("Flat bar")
                      : stock.form == "plate"_L1       ? MetalShelf::tr("Plate")
                                                       : MetalShelf::tr("Angle");
    const auto &sizes = stock.isInches ? stock.in : stock.mm;
    const auto said = [&](const QString &text) {
        auto number = text;
        number.remove(QRegularExpression(u"\\s*(in|mm)$"_s));
        return stock.isInches ? inWords(number) : number;
    };
    QStringList words;
    if (stock.form == "bar"_L1)
        words << said(sizes.thickness) << said(sizes.width);
    else if (stock.form == "angle"_L1)
        words << said(sizes.width) << said(sizes.width) << said(sizes.thickness);
    else
        words << said(stock.form == "plate"_L1 ? sizes.thickness : sizes.width);
    auto size = words.join(MetalShelf::tr(" by "));
    // "one quarter inch", but "one quarter by two inches".
    const bool isOne = words.size() == 1 && stock.isInches && (stock.form == "plate"_L1 ? stock.actual.thickness : stock.actual.width) <= 25.4 + 1e-6;
    size = (!stock.isInches ? MetalShelf::tr("%1 millimetres") : isOne ? MetalShelf::tr("%1 inch") : MetalShelf::tr("%1 inches")).arg(size);
    if (stock.isTube())
        size = MetalShelf::tr("%1, wall %2").arg(size, said(sizes.wall));
    return MetalShelf::tr("%1, %2").arg(name, size);
}

MetalShelf::MetalShelf(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_shapes(new QButtonGroup(this)), m_search(new QLineEdit),
      m_sizes(new SizeList([this] { return chosen(); })), m_none(new SentenceButton), m_alloys(new QComboBox), m_use(new QPushButton(tr("Use this stock"))) {
    setObjectName(u"metalShelf"_s);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    layout->addWidget(operation_panel::headingOf(tr("Metal stock")));

    auto *shapes = new QWidget;
    nameScreenPart(*shapes, "SCR-MACH-01.E1"_L1, tr("Shapes"));
    auto *grid = new QGridLayout(shapes);
    setScaledMargins(*grid, 0);
    grid->setSpacing(2);
    for (int i = 0; i < int(SHAPES.size()); ++i) {
        auto *button = operation_panel::pictureChoice(tr(SHAPES[i].name), u"stock-"_s + QLatin1String(SHAPES[i].id), QSize(54, 30));
        button->setProperty("shape", QString::fromLatin1(SHAPES[i].id));
        button->setChecked(i == 0);
        m_shapes->addButton(button, i);
        grid->addWidget(button, i / 3, i % 3);
    }
    connect(m_shapes, &QButtonGroup::idClicked, this, [this] {
        m_size.clear();
        showSizes();
    });
    layout->addWidget(shapes);

    m_search->setObjectName(u"metalSearch"_s);
    m_search->setPlaceholderText(tr("Search sizes"));
    m_search->setAccessibleName(tr("Search metal sizes"));
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &MetalShelf::showSizes);
    layout->addWidget(m_search);

    nameScreenPart(*m_sizes, "SCR-MACH-01.E2"_L1, tr("Sizes"));
    m_sizes->setToolTip(tr("Double-click a size, or drag it into the view, to make a part of it"));
    showsWordsFrom(*m_sizes, WordsFrom::data);
    whenScaled(*m_sizes, [this] { m_sizes->setMinimumHeight(scaled(72)); }); // four sizes and a heading, however low the window
    m_sizes->installEventFilter(this);
    connect(m_sizes, &QListWidget::currentItemChanged, this, [this](const QListWidgetItem *row) {
        if (!row || row->data(SIZE).toString().isEmpty())
            return;
        m_size = row->data(SIZE).toString();
        mark();
        showAlloys();
        emit shownWanted(chosen());
    });
    connect(m_sizes, &QListWidget::itemDoubleClicked, this, &MetalShelf::makeBar);
    layout->addWidget(m_sizes, 1);

    m_none->setObjectName(u"metalNoSize"_s);
    m_none->setText(tr("No such size · Add your own"));
    connect(m_none, &QPushButton::clicked, this, [this] {
        const auto like = std::ranges::find_if(m_stocks, [this](const auto &one) { return one.form.endsWith(shape()); });
        if (like != m_stocks.end())
            emit ownWanted(like->id, m_shapes->checkedButton()->text() + u' ' + m_search->text().trimmed());
    });
    layout->addWidget(m_none);

    auto *fields = new QWidget;
    auto *form = operation_panel::formOf(*fields);
    m_alloys->setAccessibleName(tr("Alloy"));
    operation_panel::mayBeNarrow(*m_alloys);
    showsWordsFrom(*m_alloys, WordsFrom::data);
    operation_panel::addNamedRow(*form, tr("Alloy"), m_alloys, operation_panel::rowOf(m_alloys), "SCR-MACH-01.E3"_L1);
    connect(m_alloys, &QComboBox::activated, this, [this] {
        m_alloy = m_alloys->currentText();
        emit shownWanted(chosen());
    });
    connect(&project, &Project::unitsChanged, this, &MetalShelf::showSizes);
    layout->addWidget(fields);

    m_use->setObjectName(u"metalUse"_s);
    m_use->setToolTip(tr("Makes the selected part of this metal; with nothing selected it makes a new part"));
    connect(m_use, &QPushButton::clicked, this, [this] {
        if (const auto id = chosen(); !id.isEmpty())
            emit useWanted(id);
    });
    layout->addWidget(m_use);
    showSizes();
}

QString MetalShelf::shape() const { return m_shapes->checkedButton()->property("shape").toString(); }

QAbstractButton *MetalShelf::shapeButton(const QString &shape) const {
    for (auto *button : m_shapes->buttons())
        if (button->property("shape").toString() == shape)
            return button;
    return nullptr;
}

const LibraryStock *MetalShelf::current() const {
    const auto found = std::ranges::find(m_stocks, m_size, &LibraryStock::id);
    return found == m_stocks.end() ? nullptr : &*found;
}

QString MetalShelf::chosen() const {
    const auto *stock = current();
    return !stock ? QString() : stock->alloys.isEmpty() ? stock->id : m_alloys->currentData().toString();
}

void MetalShelf::showStocks(const QList<LibraryStock> &stocks) {
    m_stocks = stocks;
    showSizes();
}

void MetalShelf::lookFor(const QString &words) {
    m_search->setText(words);
    if (words.isEmpty() || !matches(shape()).isEmpty())
        return;
    for (const auto &one : SHAPES)
        if (!matches(QLatin1String(one.id)).isEmpty()) {
            shapeButton(QLatin1String(one.id))->setChecked(true);
            break;
        }
    showSizes();
}

/** The sizes of a shape that have all the words that are typed, those in the units of the project first. */
QList<const LibraryStock *> MetalShelf::matches(const QString &shape) const {
    QList<const LibraryStock *> found;
    for (const auto &stock : m_stocks) {
        const bool isOfShape = shape == "tube"_L1 ? stock.isTube() : stock.form == shape;
        if (isOfShape && stock.hasWords(m_search->text()))
            found << &stock;
    }
    std::ranges::stable_partition(found, [isMetric = usesMillimetres(m_project)](const auto *stock) { return stock->isInches != isMetric; });
    return found;
}

void MetalShelf::showSizes() {
    const auto found = matches(shape());
    {
        const QSignalBlocker quiet(m_sizes);
        m_sizes->clear();
        bool wasInches = false;
        for (const auto *stock : found) {
            if (m_sizes->count() == 0 || stock->isInches != wasInches) {
                auto *heading = new QListWidgetItem(stock->isInches ? tr("Inch") : tr("Metric"), m_sizes);
                auto font = heading->font();
                font.setBold(true);
                heading->setFont(font);
                heading->setFlags(Qt::ItemIsEnabled);
                wasInches = stock->isInches;
            }
            auto *row = new QListWidgetItem(sizeWords(*stock), m_sizes);
            row->setData(SIZE, stock->id);
            row->setData(Qt::AccessibleTextRole, spokenSize(*stock)); // A1
            if (stock->id == m_size)
                m_sizes->setCurrentItem(row);
        }
    }
    if (std::ranges::none_of(found, [this](const auto *stock) { return stock->id == m_size; }))
        m_size.clear();
    m_sizes->setVisible(!found.isEmpty());
    m_none->setVisible(found.isEmpty() && !m_search->text().trimmed().isEmpty());
    mark();
    showAlloys();
}

/** The check mark on the chosen size. */
void MetalShelf::mark() {
    for (int i = 0; i < m_sizes->count(); ++i)
        if (auto *row = m_sizes->item(i); !row->data(SIZE).toString().isEmpty())
            if (const auto found = std::ranges::find(m_stocks, row->data(SIZE).toString(), &LibraryStock::id); found != m_stocks.end())
                row->setText(sizeWords(*found) + (found->id == m_size ? u"  \u2713"_s : QString()));
}

/** The alloys that the source names for the chosen size; one with no choice shows what it is of. */
void MetalShelf::showAlloys() {
    const QSignalBlocker quiet(m_alloys);
    m_alloys->clear();
    const auto *stock = current();
    if (stock)
        for (const auto &alloy : stock->alloys)
            m_alloys->addItem(alloy.material, alloy.id);
    if (stock && stock->alloys.isEmpty())
        m_alloys->addItem(stock->material, stock->id);
    if (const int last = m_alloys->findText(m_alloy); last >= 0)
        m_alloys->setCurrentIndex(last);
    m_alloys->setEnabled(m_alloys->count() > 0);
    m_use->setEnabled(stock);
}

void MetalShelf::makeBar() {
    if (const auto id = chosen(); !id.isEmpty())
        emit barWanted(id);
}

bool MetalShelf::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_sizes && operation_panel::isEnter(watched, event)) {
        makeBar();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void MetalShelf::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    emit sightChanged();
}

void MetalShelf::hideEvent(QHideEvent *event) {
    QWidget::hideEvent(event);
    emit sightChanged();
}
