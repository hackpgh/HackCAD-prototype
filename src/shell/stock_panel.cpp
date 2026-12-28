#include "stock_panel.h"

#include "cards.h"
#include "interface_scale.h"
#include "length_field.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"
#include "value_field.h"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QVBoxLayout>

#include <optional>
#include <tuple>
#include <utility>

namespace {

using namespace Qt::StringLiterals;

QLabel *textLabel(const char *name, bool quiet) {
    auto *label = new QLabel;
    label->setObjectName(QLatin1StringView(name));
    label->setWordWrap(true);
    if (quiet)
        makeQuiet(*label, true);
    return label;
}

QFrame *line() {
    auto *line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    return line;
}

/** What another size says that this one does not: its thickness and width, or the section of a metal, else the rest. */
QString difference(const StockTexts &other, const StockTexts &from) {
    if (other.cross != from.cross)
        return other.cross;
    return other.width != from.width ? other.width : other.length;
}

} // namespace

StockPanel::StockPanel(Project &project, StockLibrary &library, QWidget *parent)
    : QWidget(parent), m_project(project), m_library(library), m_name(textLabel("stockName", false)), m_actual(textLabel("stockActual", false)), m_sold(textLabel("stockSold", true)),
      m_grain(textLabel("stockGrain", true)), m_source(textLabel("stockSource", true)), m_note(textLabel("stockNote", true)),
      m_use(new QPushButton(tr("Use this stock"))), m_projectStock(new QPushButton(tr("Set as project stock"))), m_mill(nullptr) {
    setObjectName(QStringLiteral("stockPanel"));
    setAccessibleName(tr("Stock"));
    m_source->setTextFormat(Qt::RichText);
    m_source->setOpenExternalLinks(true);
    for (auto *shown : {m_name, m_actual, m_sold, m_source, m_note})
        showsWordsFrom(*shown, WordsFrom::core);
    makeBold(*m_name, 0);
    m_use->setObjectName(QStringLiteral("stockUse"));
    m_use->setToolTip(tr("For the selected parts, or for the parts you draw next"));
    nameScreenPart(*m_projectStock, QLatin1StringView("SCR-WOOD-01.E3"), tr("Set as project stock"));

    auto *whole = new QVBoxLayout(this);
    whole->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new SteadyScrollArea; // for a small window or large letters
    whole->addWidget(scroll);
    auto *fields = new QWidget;
    auto *layout = new QVBoxLayout(fields);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    auto *about = new QWidget;
    nameScreenPart(*about, QLatin1StringView("SCR-WOOD-01.E8"), tr("About the stock"));
    auto *lines = new QVBoxLayout(about);
    lines->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lines, 6);
    for (auto *label : {m_name, m_actual, m_sold, m_grain, m_source, m_note})
        lines->addWidget(label);
    layout->addWidget(about);
    layout->addWidget(m_use);
    layout->addWidget(m_projectStock);
    m_mill = makeMill();
    layout->addWidget(m_mill);
    layout->addWidget(line());
    layout->addWidget(makeSizes());
    layout->addWidget(line());
    layout->addWidget(makeNew());
    layout->addStretch(1);
    scroll->setWidget(fields);
    makeRoomToHit(*this);
    hide();

    connect(m_use, &QPushButton::clicked, this, [this] { emit useWanted(m_id); });
    connect(m_projectStock, &QPushButton::clicked, this, [this] { emit projectWanted(m_id); });
    connect(&project, &Project::changed, this, &StockPanel::refresh);
    connect(&project, &Project::unitsChanged, this, &StockPanel::refresh);
    connect(&library, &StockLibrary::read, this, &StockPanel::refresh);
    connect(&library, &StockLibrary::changed, this, [this](const QString &refusal) {
        const auto afterwards = std::exchange(m_afterwards, {});
        if (!refusal.isEmpty())
            return refuse(refusal);
        m_newName->clear();
        if (afterwards)
            afterwards();
    });
}

QWidget *StockPanel::makeMill() {
    auto *mill = new QWidget;
    nameScreenPart(*mill, QLatin1StringView("SCR-WOOD-01.E4"), tr("Mill to"));
    const auto why = tr("Milling is planing a rough board flat and to size; parts are drawn with the size it has afterwards");
    auto *layout = new QVBoxLayout(mill);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    layout->addWidget(line());
    auto *heading = textLabel("millHeading", false);
    heading->setText(tr("Mill to"));
    heading->setToolTip(why);
    makeBold(*heading, 0);
    layout->addWidget(heading);
    m_millNone = new QRadioButton(tr("Leave it rough"));
    m_millThickness = new QRadioButton(tr("Thickness"));
    m_millSquare = new QRadioButton(tr("Square"));
    m_millNone->setToolTip(tr("Rough is as the sawmill cut it: not flat, and a little uneven"));
    m_millThickness->setToolTip(tr("Planed to this thickness; the width stays"));
    m_millSquare->setToolTip(tr("Cut and planed so that both sides are this long, as for a table leg"));
    for (const auto &[button, name, kind] : {std::tuple{m_millNone, "millNone", u"none"_s}, {m_millThickness, "millThickness", u"thickness"_s}, {m_millSquare, "millSquare", u"square"_s}}) {
        button->setObjectName(QLatin1StringView(name));
        layout->addWidget(button);
        connect(button, &QRadioButton::clicked, this, [this, kind] { this->mill(kind); });
    }
    m_milled = new ValueField(m_project);
    m_milled->setObjectName(QStringLiteral("milledSize"));
    m_milled->setLabel(tr("milled size"));
    m_milled->setAsking(false);
    m_milled->line()->setPlaceholderText(tr("size or parameter"));
    connect(m_milled, &ValueField::formulaChanged, this, [this] { this->mill(m_millSquare->isChecked() ? u"square"_s : u"thickness"_s); });
    layout->addWidget(m_milled);
    m_millNote = textLabel("millNote", true);
    layout->addWidget(m_millNote);
    return mill;
}

QWidget *StockPanel::makeSizes() {
    auto *sizes = new QWidget;
    nameScreenPart(*sizes, QLatin1StringView("SCR-WOOD-01.E6"), tr("Edit sizes"));
    auto *layout = new QVBoxLayout(sizes);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    m_sizesHeading = textLabel("sizesHeading", false);
    m_sizesHeading->setText(tr("Edit sizes"));
    makeBold(*m_sizesHeading, 0);
    layout->addWidget(m_sizesHeading);
    auto *form = m_sizes = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    setScaledSpacing(*form, 4);
    for (const auto &[field, name, label] :
         {std::tuple{&m_thickness, "stockThickness", tr("Actual thickness")}, {&m_width, "stockWidth", tr("Width")}, {&m_wall, "stockWall", tr("Wall")}, {&m_length, "stockLength", tr("Length")}}) {
        *field = new LengthField(m_project);
        (*field)->setObjectName(QLatin1StringView(name));
        (*field)->setAccessibleName(label);
        (*field)->showExactly();
        form->addRow(tr("%1:").arg(label), *field);
        connect(*field, &QLineEdit::returnPressed, this, &StockPanel::save);
    }
    m_keepIn = new QComboBox;
    m_keepIn->setObjectName(QStringLiteral("stockKeepIn"));
    m_keepIn->setAccessibleName(tr("Keep in"));
    m_keepIn->setToolTip(tr("Where these sizes count"));
    m_keepIn->addItem(tr("This project only"), u"project"_s);
    m_keepIn->addItem(tr("My library"), u"mine"_s);
    m_keepIn->addItem(tr("Everyone in the space"), u"space"_s);
    m_keepIn->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_keepIn->setMinimumContentsLength(10);
    form->addRow(tr("Keep in:"), m_keepIn);
    layout->addLayout(form);
    m_edited = textLabel("stockEdited", true);
    m_refusal = textLabel("stockRefusal", false);
    showsWordsFrom(*m_edited, WordsFrom::core);
    showsWordsFrom(*m_refusal, WordsFrom::core);
    m_refusal->setAccessibleName(tr("Refused"));
    m_refusal->hide();
    layout->addWidget(m_edited);
    layout->addWidget(m_refusal);
    m_save = new QPushButton(tr("Save sizes"));
    m_save->setObjectName(QStringLiteral("stockSave"));
    m_reset = new QPushButton(tr("Reset to library"));
    m_reset->setObjectName(QStringLiteral("stockReset"));
    auto *buttons = new QHBoxLayout;
    setScaledSpacing(*buttons, 6);
    buttons->addWidget(m_save);
    buttons->addWidget(m_reset);
    buttons->addStretch(1);
    layout->addLayout(buttons);

    connect(m_keepIn, &QComboBox::currentIndexChanged, this, [this] { showSizes(true); });
    connect(m_save, &QPushButton::clicked, this, &StockPanel::save);
    connect(m_reset, &QPushButton::clicked, this, &StockPanel::reset);
    return sizes;
}

QWidget *StockPanel::makeNew() {
    auto *another = new QWidget;
    nameScreenPart(*another, QLatin1StringView("SCR-WOOD-01.E7"), tr("New stock"));
    auto *layout = new QVBoxLayout(another);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    m_newName = new QLineEdit;
    nameScreenPart(*m_newName, QLatin1StringView("stockNewName"), tr("Name of the new stock"));
    m_newName->setPlaceholderText(tr("Name of a new stock"));
    m_newName->setToolTip(tr("Something the library lacks: like this stock, with the sizes above, under a name of its own"));
    m_add = new QPushButton(tr("Add as new stock"));
    m_add->setObjectName(QStringLiteral("stockAdd"));
    m_add->setEnabled(false);
    layout->addWidget(m_newName);
    layout->addWidget(m_add, 0, Qt::AlignLeft);

    connect(m_newName, &QLineEdit::textChanged, this, [this](const QString &name) { m_add->setEnabled(!name.trimmed().isEmpty()); });
    connect(m_newName, &QLineEdit::returnPressed, m_add, &QPushButton::click);
    connect(m_add, &QPushButton::clicked, this, &StockPanel::add);
    return another;
}

void StockPanel::showStock(const QString &id) {
    const bool another = id != m_id;
    m_id = id;
    if (another) {
        m_shown = {};
        m_milled->setFormula({});
        m_millNone->setChecked(true);
        m_refusal->hide();
        m_newName->clear();
    }
    refresh();
    if (another && !m_id.isEmpty()) {
        const QSignalBlocker quiet(m_keepIn);
        m_keepIn->setCurrentIndex(m_keepIn->findData(m_inProject ? u"project"_s : u"mine"_s));
        showSizes(true);
    }
    setVisible(!m_id.isEmpty());
}

void StockPanel::refresh() {
    if (m_id.isEmpty())
        return;
    const auto stocks = readStocks(m_project);
    const auto *used = stocks.find(m_id);
    const auto *known = m_library.find(m_id);
    const bool began = used && !m_inProject;
    m_inProject = used ? std::optional(*used) : std::nullopt;
    m_inLibrary = known ? std::optional(*known) : std::nullopt;
    if (!used && !known) {
        m_id.clear();
        hide();
        emit gone();
        return;
    }
    if (used)
        showFacts(*used, used->rough, known ? known->link : QString());
    else
        showFacts(*known, known->texts(m_project), known->link);
    if (!used)
        m_name->setText(known->wanted(m_id)["name"_L1].toString()); // of a metal with its alloy
    const bool isProjectStock = stocks.project == m_id;
    m_projectStock->setEnabled(!isProjectStock);
    m_projectStock->setToolTip(isProjectStock ? tr("It is the project stock: new parts start with it") : tr("New parts start with it, and stock.thickness in a formula is its thickness"));
    auto *choices = qobject_cast<QStandardItemModel *>(m_keepIn->model());
    choices->item(0)->setEnabled(used != nullptr);
    choices->item(1)->setEnabled(m_library.has(StockLibrary::Whose::mine));
    choices->item(2)->setEnabled(m_library.has(StockLibrary::Whose::space));
    if (began) { // now that the project has it, a change is first of all for the project
        const QSignalBlocker quiet(m_keepIn);
        m_keepIn->setCurrentIndex(0);
    } else if (!used && keepIn() == "project"_L1) {
        const QSignalBlocker quiet(m_keepIn);
        m_keepIn->setCurrentIndex(1);
    }
    showMill();
    showSizes(began);
}

void StockPanel::showFacts(const StockFacts &stock, const StockTexts &texts, const QString &link) {
    m_name->setText(stock.name);
    m_actual->setText(actualLine(stock, texts));
    m_actual->setToolTip(texts.exact);
    m_sold->setText(soldAs(stock, texts));
    m_grain->setVisible(!stock.isMetal());
    m_grain->setText(stock.grain ? tr("Has grain, along its length") : tr("No grain"));
    m_grain->setToolTip(stock.grain ? tr("Grain is the direction in which the wood grew: a part is strongest along it, and it shows on the surface")
                                    : tr("Without grain a part can be cut in any direction"));
    auto source = tr("Sizes from: %1").arg(stock.source).toHtmlEscaped();
    if (link.startsWith("https://"_L1))
        source = u"<a href=\"%1\">%2</a>"_s.arg(link.toHtmlEscaped(), source);
    m_source->setText(source);
    m_note->setText(stock.note);
    m_note->setVisible(!stock.note.isEmpty());
    m_sizesHeading->setToolTip(stock.isMetal() ? tr("Measure your bar with calipers: rolled steel can differ a little from its name")
                                               : tr("Measure your board with calipers: shops sell it a little thinner than its name says"));
    m_sizes->setRowVisible(m_width, stock.hasWidth());
    m_sizes->setRowVisible(m_length, !stock.isMetal());
    m_sizes->setRowVisible(m_wall, stock.isTube());
    m_use->setVisible(!stock.isMetal() || m_inProject); // a metal of the library is used on its shelf, with its alloy and length
}

void StockPanel::showMill() {
    const bool isRough = m_inProject ? m_inProject->isRough() : m_inLibrary->isRough();
    m_mill->setVisible(isRough);
    if (!isRough)
        return;
    for (auto *button : {m_millNone, m_millThickness, m_millSquare})
        button->setEnabled(m_inProject.has_value());
    const auto kind = m_inProject ? m_inProject->milledKind : QString();
    if (!kind.isEmpty()) { // otherwise a choice that waits for its size stays
        (kind == "square"_L1 ? m_millSquare : m_millThickness)->setChecked(true);
        m_milled->setOwner(m_id, u"milled"_s);
        if (m_milled->formula() != m_inProject->milledFormula)
            m_milled->setFormula(m_inProject->milledFormula);
    }
    m_milled->setEnabled(m_inProject && !m_millNone->isChecked());
    m_millNote->setText(!m_inProject ? tr("Use this stock first: the milled size belongs to the project") : m_inProject->milledProblem);
    m_millNote->setVisible(!m_millNote->text().isEmpty());
}

void StockPanel::mill(const QString &kind) {
    if (kind == "none"_L1) {
        m_milled->setFormula({});
        change({{u"milled"_s, QJsonObject{{u"kind"_s, kind}}}});
        showMill();
        return;
    }
    m_milled->setEnabled(true);
    if (m_milled->formula().isEmpty()) {
        m_milled->line()->setFocus();
        return;
    }
    const QJsonObject milled{{u"kind"_s, kind}, {u"formula"_s, m_milled->formula()}};
    if (!m_project.execute(commandText(u"change_stock"_s, {{u"id"_s, m_id}, {u"milled"_s, milled}}, newId())))
        m_milled->refuse(m_project.problem()); // S3, beside the field that it is about
}

/** Shows the sizes that the chosen place has; what was typed stays unless they changed, or `again`. */
void StockPanel::showSizes(bool again) {
    if (m_id.isEmpty())
        return;
    const bool forProject = keepIn() == "project"_L1;
    const auto &actual = forProject && m_inProject ? m_inProject->actual : m_inLibrary ? m_inLibrary->actual : m_inProject->actual;
    if (again || !(actual == m_shown)) {
        m_shown = actual;
        m_thickness->setLength(actual.thickness);
        m_width->setLength(actual.width);
        m_length->setLength(actual.length);
        m_wall->setLength(actual.wall);
        m_refusal->hide();
    }
    QString before; // S2
    if (forProject && m_inProject) {
        if (m_inLibrary && !(m_inLibrary->actual == m_inProject->actual))
            before = difference(m_inLibrary->texts(m_project), m_inProject->rough);
        else if (!m_inLibrary && m_inProject->was)
            before = difference(*m_inProject->was, m_inProject->rough);
        m_reset->setEnabled(!before.isEmpty());
    } else {
        m_reset->setEnabled(m_inLibrary && m_inLibrary->owner == keepIn());
    }
    const bool hasBelow = m_inLibrary && m_inLibrary->below;
    if (before.isEmpty() && hasBelow)
        before = difference(usesMillimetres(m_project) ? m_inLibrary->below->mm : m_inLibrary->below->in, m_inLibrary->texts(m_project));
    m_edited->setText(before.isEmpty() ? QString() : tr("edited · library says %1").arg(before));
    m_edited->setVisible(!before.isEmpty());
    m_reset->setText(!forProject && m_reset->isEnabled() && !hasBelow ? tr("Remove") : tr("Reset to library"));
    m_reset->setToolTip(forProject ? tr("The sizes of the library count again in this project") : tr("Takes away what this library says about the stock"));
}

QString StockPanel::keepIn() const { return m_keepIn->currentData().toString(); }

StockLibrary::Whose StockPanel::whose() const { return keepIn() == "space"_L1 ? StockLibrary::Whose::space : StockLibrary::Whose::mine; }

/** What is in the fields, also in the one that has the keys. */
StockSize StockPanel::typed() {
    for (auto *field : {m_thickness, m_width, m_length, m_wall})
        field->read();
    return {.thickness = m_thickness->length(), .width = m_width->length(), .length = m_length->length(), .wall = m_wall->length()};
}

void StockPanel::refuse(const QString &reason) {
    m_refusal->setText(reason);
    auto colours = m_refusal->palette();
    colours.setColor(QPalette::WindowText, wrongColour(palette()));
    m_refusal->setPalette(colours);
    m_refusal->show();
}

bool StockPanel::change(const QJsonObject &what) {
    auto args = what;
    args.insert(u"id"_s, m_id);
    if (m_project.execute(commandText(u"change_stock"_s, args, newId()))) {
        m_refusal->hide();
        return true;
    }
    refuse(m_project.problem());
    return false;
}

void StockPanel::save() {
    const auto size = typed();
    for (auto *field : {m_thickness, m_width, m_length, m_wall})
        if (m_sizes->isRowVisible(field) && !field->problem().isEmpty())
            return refuse(tr("%1: %2").arg(field->accessibleName(), field->problem()));
    if (keepIn() == "project"_L1) {
        change({{u"actual"_s, shown().wish(size)}});
        return;
    }
    if (m_inProject) // the board in hand is the one of this project too
        m_afterwards = [this, id = m_id, size] {
            if (id == m_id)
                change({{u"actual"_s, shown().wish(size)}});
        };
    m_refusal->hide();
    m_library.saveSizes(whose(), shown(), size);
}

void StockPanel::reset() {
    if (keepIn() == "project"_L1) {
        if (m_inLibrary && m_inProject && !(m_inLibrary->actual == m_inProject->original))
            change({{u"actual"_s, m_inLibrary->wish(m_inLibrary->actual)}}); // the library changed since the project took it
        else
            change({{u"reset"_s, true}});
        return;
    }
    if (m_inProject && m_inLibrary && m_inLibrary->below && m_inProject->actual == m_inLibrary->actual)
        m_afterwards = [this, id = m_id, size = m_inLibrary->below->actual] {
            if (id == m_id)
                change({{u"actual"_s, shown().wish(size)}});
        };
    m_library.remove(whose(), m_inLibrary ? m_inLibrary->id : m_id);
}

void StockPanel::add() {
    const auto size = typed();
    m_refusal->hide();
    m_library.add(whose(), m_newName->text().trimmed(), shown(), size, !usesMillimetres(m_project));
}

const StockFacts &StockPanel::shown() const {
    if (m_inLibrary)
        return *m_inLibrary;
    return *m_inProject;
}

void StockPanel::startNew(const QString &name) {
    m_newName->setText(name);
    m_thickness->setFocus(Qt::OtherFocusReason);
    m_thickness->selectAll();
}
