#include "inlay_panel.h"

#include "bit_picture.h"
#include "drawing_fields.h"
#include "parameters.h"
#include "place_fields.h"
#include "popups.h"
#include "project.h"
#include "step_edit.h"
#include "stock_facts.h"
#include "stock_library.h"
#include "translations.h"
#include "value_field.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <functional>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** A fit with its number for projects in inches and in millimetres (R-WOOD-015 C2). */
struct Fit {
    QLatin1StringView id;
    const char *words;
    QLatin1StringView inches, millimetres;
};
constexpr std::array FITS{Fit{"tight"_L1, QT_TRANSLATE_NOOP("InlayPanel", "Tight (glue-in)"), "0.002 in"_L1, "0.05 mm"_L1},
                          Fit{"standard"_L1, QT_TRANSLATE_NOOP("InlayPanel", "Standard"), "0.005 in"_L1, "0.13 mm"_L1},
                          Fit{"loose"_L1, QT_TRANSLATE_NOOP("InlayPanel", "Loose"), "0.010 in"_L1, "0.25 mm"_L1}};

/** Whether an insert can be cut from it as it lies: a rough board has to be milled first. */
bool canBeCut(const ProjectStock &stock) { return !stock.isRough() || (!stock.milledKind.isEmpty() && stock.milledProblem.isEmpty()); }

} // namespace

InlayPanel::InlayPanel(Project &project, const StockLibrary &library, std::function<void()> openShelf, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_library(library), m_source(new QComboBox), m_stock(new QComboBox), m_bit(new QComboBox),
      m_shape(new QLabel), m_radius(new QLabel), m_problem(new QLabel), m_warning(new QLabel), m_noShape(crossOf(tr("Take the shape away"))),
      m_shelf(new QPushButton(tr("Add a stock…"))), m_drawing(new DrawingFields(project, this)), m_place(new PlaceFields(project, this)),
      m_depth(*this, project), m_gap(*this, project), m_fit(new QButtonGroup(this)), m_picture(new BitPicture(this)) {
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    m_form = formOf(*fields);
    const auto edits = [this] { changed(); };

    m_source->addItem(tr("Shape of a sketch"), false);
    m_source->addItem(tr("Drawing file"), true);
    for (auto *list : {m_source, m_stock, m_bit})
        mayBeNarrow(*list);
    m_source->setAccessibleName(tr("Shape"));
    m_source->installEventFilter(this);
    addPart(m_parts, *m_form, tr("Shape"), m_source, rowOf(m_source), "SCR-WOOD-07.E6"_L1);
    connect(m_source, &QComboBox::currentIndexChanged, this, [this] {
        showRows();
        changed();
    });
    m_shape->setWordWrap(true);
    m_shapeRow = addPart(m_parts, *m_form, tr("Picked"), m_shape, rowOf(m_shape, m_noShape), "SCR-WOOD-07.E7"_L1);
    connect(m_noShape, &QToolButton::clicked, this, &InlayPanel::clearWanted);
    m_drawing->addTo(*m_form);
    m_place->addTo(*m_form);
    connect(m_drawing, &DrawingFields::edited, this, edits);
    connect(m_drawing, &DrawingFields::entered, this, &InlayPanel::accepted);
    connect(m_place, &PlaceFields::edited, this, edits);

    auto *depth = m_depth.add(*m_form, u"depth"_s, tr("Pocket depth"), tr("pocket depth"), tr("How deep the pocket is"));
    m_parts.append({depth, "SCR-WOOD-07.E1"_L1});
    connect(depth, &ValueField::formulaChanged, this, &InlayPanel::offerStocks);
    m_stock->setAccessibleName(tr("Insert stock"));
    m_stock->setPlaceholderText(tr("Pick a stock"));
    m_stock->setToolTip(tr("The stocks that are at least as thick as the pocket is deep"));
    m_stock->installEventFilter(this);
    showsWordsFrom(*m_stock, WordsFrom::core);
    addPart(m_parts, *m_form, tr("Insert stock"), m_stock, rowOf(m_stock), "SCR-WOOD-07.E2"_L1);
    connect(m_stock, &QComboBox::currentIndexChanged, this, edits);
    m_shelf->setObjectName(u"inlayShelf"_s);
    m_shelfRow = rowOf(m_shelf);
    m_form->addRow(m_shelfRow);
    connect(m_shelf, &QPushButton::clicked, this, [open = std::move(openShelf)] { open(); });

    auto *fits = new QWidget;
    auto *choices = new QVBoxLayout(fits);
    choices->setContentsMargins(0, 0, 0, 0);
    for (const auto &[id, words, inches, millimetres] : FITS) {
        auto *button = new QRadioButton;
        button->setObjectName(id);
        button->installEventFilter(this);
        m_fit->addButton(button);
        choices->addWidget(button);
    }
    fits->setAccessibleName(tr("Fit"));
    m_form->addRow(new QLabel(tr("Fit"))); // above its choices, which need the whole width
    m_form->addRow(fits);
    m_parts.append({fits, "SCR-WOOD-07.E3"_L1});
    connect(m_fit, &QButtonGroup::buttonToggled, this, [this](QAbstractButton *, bool on) {
        if (on)
            chooseFit();
    });
    auto *gap = m_gap.add(*m_form, u"gap"_s, tr("Per side"), tr("inlay gap"), tr("How much smaller the insert is on every side"));
    m_parts.append({gap, "SCR-WOOD-07.E8"_L1});

    m_radius->setFocusPolicy(Qt::TabFocus);
    m_radius->installEventFilter(this);
    auto *radiusName = new QLabel(tr("Minimum inside radius"));
    radiusName->setBuddy(m_radius);
    m_radius->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_radius->setWordWrap(true);
    m_radiusRow = rowOf(m_radius);
    m_radiusRow->layout()->removeWidget(m_radius);
    auto *radiusParts = qobject_cast<QHBoxLayout *>(m_radiusRow->layout());
    radiusParts->addWidget(radiusName);
    radiusParts->addWidget(m_radius, 1);
    m_radiusRow->installEventFilter(this);
    m_form->addRow(m_radiusRow);
    m_parts.append({m_radiusRow, "SCR-WOOD-07.E4"_L1});
    m_bit->addItem(tr("As large as the shape lets it"), QString());
    for (const auto *width : {"1/4 in", "1/8 in", "1/16 in"})
        m_bit->addItem(QLatin1StringView(width), QString::fromLatin1(width));
    m_bit->setAccessibleName(tr("Smallest bit"));
    m_bit->setToolTip(tr("The bit that cuts the corners of the pocket and of the insert"));
    m_bit->installEventFilter(this);
    addPart(m_parts, *m_form, tr("Smallest bit"), m_bit, rowOf(m_bit), "SCR-WOOD-07.E9"_L1);
    connect(m_bit, &QComboBox::currentIndexChanged, this, edits);

    for (auto *label : {m_problem, m_warning}) {
        showsWordsFrom(*label, WordsFrom::core); // why it cannot be made, or what to look at
        label->setWordWrap(true);
        m_form->addRow(label);
    }
    m_problem->setObjectName(u"inlayProblem"_s);
    m_warning->setObjectName(u"inlayWarning"_s);
    addScrolled(*layout, fields);
    const auto buttons = addOkCancel(*layout, "inlay"_L1);
    m_ok = buttons.ok;
    attachStatus(*this, *m_form, *m_problem, m_warning, *m_ok);
    connect(buttons.ok, &QPushButton::clicked, this, &InlayPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &InlayPanel::cancelled);
    nameParts(false);
}

void InlayPanel::changed() {
    if (!m_filling)
        emit edited();
}

/** The number of a fit in the units of the project. */
QString InlayPanel::gapOf(const QString &fit) const {
    const auto found = std::ranges::find(FITS, fit, &Fit::id);
    return found == FITS.end() ? QString() : QString(usesMillimetres(m_project) ? found->millimetres : found->inches);
}

QString InlayPanel::fit() const {
    const auto *button = m_fit->checkedButton();
    return button ? button->objectName() : u"standard"_s;
}

void InlayPanel::chooseFit() {
    gap().setFormula(gapOf(fit()));
    changed();
}

void InlayPanel::reset() {
    m_filling = true;
    m_kept = {};
    for (const auto &[id, words, inches, millimetres] : FITS) {
        auto &button = fitButton(id);
        button.setText(u"%1 · %2"_s.arg(tr(words), gapOf(id)));
        button.setAccessibleName(tr("%1, %2 smaller per side").arg(tr(words), gapOf(id)));
    }
    m_source->setCurrentIndex(0);
    m_drawing->reset();
    m_place->load({});
    m_depth.start(u"depth"_s, u"1/8 in"_s, u"3 mm"_s);
    fitButton(u"standard"_s).setChecked(true);
    gap().setFormula(gapOf(u"standard"_s));
    while (m_bit->count() > 4)
        m_bit->removeItem(4);
    m_bit->setCurrentIndex(0);
    m_stock->setCurrentIndex(-1);
    offerStocks();
    m_filling = false;
    showBit(0);
    showShape({});
    showRows();
    refuse({});
    warn({});
    setAcceptable(true);
}

void InlayPanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    reset();
    m_filling = true;
    const auto text = [&](const QString &key) { return settingText(m_project, settings, formulas, key); };
    if (settings["source"_L1].toString() == "drawing"_L1) {
        setFromDrawing(true);
        m_drawing->load(settings["file"_L1].toString(), {}, settings["closeGaps"_L1].toBool(), settings.contains("width"_L1) ? text(u"width"_s) : QString());
        m_place->load(settings);
    }
    if (settings.contains("depth"_L1))
        m_depth.load(settings, formulas);
    m_kept = settings["stock"_L1].toObject();
    fitButton(settings["fit"_L1].toString(u"standard"_s)).setChecked(true);
    gap().setFormula(settings.contains("gap"_L1) ? text(u"gap"_s) : gapOf(fit()));
    if (settings.contains("bit"_L1)) {
        const auto bit = text(u"bit"_s);
        if (m_bit->findData(bit) < 0)
            m_bit->addItem(bit, bit);
        m_bit->setCurrentIndex(m_bit->findData(bit));
    }
    offerStocks();
    m_stock->setCurrentIndex(m_stock->findData(m_kept["id"_L1].toString(), Qt::UserRole + 1));
    m_filling = false;
    showRows();
}

bool InlayPanel::isFromDrawing() const { return m_source->currentData().toBool(); }

void InlayPanel::setFromDrawing(bool drawing) { m_source->setCurrentIndex(drawing ? 1 : 0); }

void InlayPanel::showShape(const QString &name) {
    m_shape->setText(name.isEmpty() ? tr("Click a closed shape") : name);
    m_noShape->setVisible(!name.isEmpty());
}

void InlayPanel::showRows() {
    const bool drawing = isFromDrawing();
    m_form->setRowVisible(m_shapeRow, !drawing);
    m_drawing->show(drawing);
    m_place->show(drawing, drawing);
}

// trace: R-WOOD-015.C6
void InlayPanel::offerStocks() {
    struct Offer {
        double thickness;
        QString id, name;
        QJsonObject stock;
    };
    const double depth = m_project.readLength(this->depth().liveFormula()).value_or(0) - 1e-6;
    QList<Offer> offers;
    const auto offer = [&](const StockFacts &stock) {
        if (stock.actual.thickness >= depth && std::ranges::none_of(offers, [&](const Offer &other) { return other.id == stock.id; }))
            offers.append({stock.actual.thickness, stock.id, stock.name, stock.stock});
    };
    if (!m_kept.isEmpty()) // the step keeps the stock as it is in it
        offers.append({m_kept["values"_L1].toObject()["thickness"_L1].toDouble(), m_kept["id"_L1].toString(), m_kept["name"_L1].toString(), m_kept});
    for (const auto &stock : readStocks(m_project).all) // its own first: they may have other sizes than in the library
        if (canBeCut(stock) && !stock.isMetal())
            offer(stock);
    for (const auto &stock : m_library.stocks())
        if (!stock.isRough() && !stock.isMetal())
            offer(stock);
    std::ranges::stable_sort(offers, {}, &Offer::thickness);

    const auto chosen = m_stock->currentData(Qt::UserRole + 1).toString();
    const bool filling = std::exchange(m_filling, true);
    m_stock->clear();
    for (const auto &one : std::as_const(offers)) {
        m_stock->addItem(one.name, one.stock);
        m_stock->setItemData(m_stock->count() - 1, one.id, Qt::UserRole + 1);
    }
    const int at = m_stock->findData(chosen, Qt::UserRole + 1);
    m_stock->setCurrentIndex(at >= 0 || offers.isEmpty() ? at : 0);
    m_form->setRowVisible(m_shelfRow, offers.isEmpty());
    m_filling = filling;
    if (m_stock->currentData(Qt::UserRole + 1).toString() != chosen)
        changed();
}

void InlayPanel::showBit(double millimetres) {
    if (millimetres <= 0) {
        m_radius->setText(tr("As the smallest bit"));
        m_radius->setAccessibleDescription({});
        m_picture->hide();
        m_picture->setBit({}, {});
        return;
    }
    m_radius->setText(lengthWords(m_project, millimetres / 2));
    m_picture->setBit(lengthWords(m_project, millimetres), m_radius->text());
    m_radius->setAccessibleDescription(m_picture->words());
}

QString InlayPanel::missing() const {
    if (isFromDrawing() && !m_drawing->hasDrawing())
        return !m_drawing->problem().isEmpty() ? m_drawing->problem()
               : m_drawing->isReading()        ? tr("The file is still being read.")
                                               : tr("Choose a drawing file, or drop one on a face");
    if (m_stock->currentIndex() < 0)
        return m_library.isReading() ? tr("The stock library is still being read.") : tr("Pick a stock for the insert.");
    return {};
}

bool InlayPanel::read() {
    m_place->read();
    return (!isFromDrawing() || m_drawing->enter()) && m_depth.enter() && m_gap.enter();
}

QJsonObject InlayPanel::arguments() const {
    QJsonObject args{{u"source"_s, isFromDrawing() ? u"drawing"_s : u"sketch"_s}, {u"stock"_s, m_stock->currentData().toJsonObject()}, {u"fit"_s, fit()}};
    auto create = createArgument(isFromDrawing() ? m_drawing->width().create() : QList<NewParameter>());
    if (isFromDrawing()) {
        m_drawing->addArguments(args);
        m_place->addArguments(args);
    }
    const auto add = [&](const LengthFields &fields, const QString &key) {
        const auto lengths = fields.arguments();
        args.insert(key, lengths[key]);
        for (const auto &one : lengths["create"_L1].toArray())
            create.append(one);
    };
    add(m_depth, u"depth"_s);
    if (gap().liveFormula() != gapOf(fit()))
        add(m_gap, u"gap"_s);
    if (const auto bit = m_bit->currentData().toString(); !bit.isEmpty())
        args.insert("bit"_L1, bit);
    if (!create.isEmpty())
        args.insert("create"_L1, create);
    return args;
}

void InlayPanel::enter() { m_depth.enterFirst(); }

void InlayPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

QRadioButton &InlayPanel::fitButton(const QString &fit) const {
    const auto buttons = m_fit->buttons();
    const auto found = std::ranges::find(buttons, fit, &QObject::objectName);
    return *qobject_cast<QRadioButton *>(found == buttons.end() ? buttons[1] : *found);
}

ValueField &InlayPanel::depth() const { return *m_depth.field(u"depth"_s); }

ValueField &InlayPanel::gap() const { return *m_gap.field(u"gap"_s); }

QString InlayPanel::radius() const { return m_radius->text(); }

bool InlayPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    if (watched == m_radius || watched == m_radiusRow) { // R-WOOD-015 C8
        if ((event->type() == QEvent::Enter || event->type() == QEvent::FocusIn) && !m_radius->accessibleDescription().isEmpty())
            showBelow(*m_picture, onScreen(*m_radius));
        else if (event->type() == QEvent::Leave || event->type() == QEvent::FocusOut)
            m_picture->hide();
    }
    return QWidget::eventFilter(watched, event);
}

void InlayPanel::hideEvent(QHideEvent *event) {
    m_picture->hide();
    ToolPanel::hideEvent(event);
}
