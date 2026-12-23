#include "variants_page.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "theme.h"
#include "translations.h"
#include "value_field.h"
#include "variant_pictures.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

/** The size of a picture in a row, in units of the desktop: that which is drawn. */
const QSize THUMBNAIL(VariantPictures::WIDTH, VariantPictures::HEIGHT);

QString text(const QJsonValue &value, const char *key) { return value.toObject()[QLatin1String(key)].toString(); }

/** A grey frame with three dots, until the picture is drawn (S3). */
QPixmap placeholder(QSize size, const QPalette &palette, qreal ratio) {
    QPixmap picture(size * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(palette.color(QPalette::Mid));
    painter.setBrush(palette.color(QPalette::AlternateBase));
    painter.drawRoundedRect(QRectF(QPointF(0.5, 0.5), QSizeF(size) - QSizeF(1, 1)), 4, 4);
    painter.setPen(palette.color(QPalette::PlaceholderText));
    painter.drawText(QRect(QPoint(), size), Qt::AlignCenter, QStringLiteral("…"));
    return picture;
}

/**
 * The page in a frame that scrolls when the panel is too low for it (#330): wanting what the page wants, so that the panel is as high
 * as the page when there is room, and giving up all the rest when there is not.
 */
class PageScroll : public QScrollArea {
public:
    using QScrollArea::QScrollArea;
    QSize sizeHint() const override {
        const auto inner = widget() ? widget()->sizeHint() : QSize();
        return inner + QSize(2 * frameWidth(), 2 * frameWidth());
    }
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (watched == widget() && event->type() == QEvent::LayoutRequest)
            updateGeometry(); // what the page wants changed: so does what the panel makes of it
        return QScrollArea::eventFilter(watched, event);
    }
};

} // namespace

VariantsPage::VariantsPage(Project &project, VariantPictures &pictures, QWidget *parent)
    : QWidget(parent), m_project(project), m_pictures(pictures), m_empty(new QLabel), m_message(new QLabel), m_table(new QTableWidget) {
    m_empty->setObjectName(QStringLiteral("variantsEmpty"));
    m_empty->setWordWrap(true);
    m_empty->setTextFormat(Qt::RichText);
    connect(m_empty, &QLabel::linkActivated, this, &VariantsPage::valuesWanted);
    m_message->setObjectName(QStringLiteral("variantsMessage"));
    m_message->setTextFormat(Qt::PlainText);
    m_message->setWordWrap(true);
    m_message->hide();

    nameScreenPart(*m_table, QLatin1StringView("SCR-PARAM-03.E2"), tr("Variants"));
    showsWordsFrom(*m_table, WordsFrom::data);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_table->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    m_table->setWordWrap(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->verticalHeader()->setSectionsMovable(true); // the handle at the left of a row drags it (I3)
    m_table->verticalHeader()->setToolTip(tr("Drag a row to put it elsewhere"));
    m_table->installEventFilter(this);
    whenScaled(*m_table, [this] { // once the fields in the cells have their new sizes
        QTimer::singleShot(0, this, [this] {
            fitSizes();
            fitStrip();
            emit resized();
        });
    });
    connect(m_table, &QTableWidget::cellClicked, this, [this](int row, int column) {
        if (column == 0 && row < m_rows.size() && m_rows[row].id != m_current)
            change(QStringLiteral("use_variant"), {{QStringLiteral("variant"), m_rows[row].id}});
    });
    connect(m_table, &QTableWidget::cellChanged, this, &VariantsPage::nameEdited);
    connect(m_table->verticalHeader(), &QHeaderView::sectionMoved, this,
            [this](int logical, int, int to) { QMetaObject::invokeMethod(this, [this, logical, to] { rowMoved(logical, to); }, Qt::QueuedConnection); });

    // What is in the page keeps the room that a row needs; where the panel has less, the page scrolls, instead of leaving the table
    // with its scroll bars only.
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto *scroll = new PageScroll;
    scroll->setObjectName(QStringLiteral("variantsScroll"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->viewport()->setAutoFillBackground(false);
    auto *inner = new QWidget;
    scroll->setWidget(inner);
    outer->addWidget(scroll);
    auto *layout = new QVBoxLayout(inner);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 8);
    layout->addWidget(makeColumns());
    layout->addWidget(m_empty);
    layout->addWidget(m_table, 1);
    layout->addWidget(m_message);
    layout->addWidget(makeButtons());

    connect(&m_project, &Project::changed, this, [this] {
        if (isVisible())
            read();
    });
    connect(&m_pictures, &VariantPictures::shapesChanged, this, [this] {
        for (int i = 0; i < m_rows.size(); ++i)
            showStatus(i, m_rows[i]);
    });
    connect(&m_pictures, &VariantPictures::pictureChanged, this, &VariantsPage::showPictures);
}

/** E1: a tick box for each parameter that can vary. */
QWidget *VariantsPage::makeColumns() {
    m_columnsPart = new QWidget;
    nameScreenPart(*m_columnsPart, QLatin1StringView("SCR-PARAM-03.E1"), tr("Columns to vary"));
    auto *row = new QHBoxLayout(m_columnsPart);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 10);
    auto *label = new QLabel(tr("Columns to vary"));
    label->setToolTip(tr("Ticking adds a column with the present values"));
    row->addWidget(label, 0, Qt::AlignTop);
    auto *boxes = new QWidget;
    m_boxes = new QHBoxLayout(boxes);
    m_boxes->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_boxes, 12);
    m_boxes->addStretch(1);
    m_strip = new QScrollArea; // one line, which scrolls sideways when the boxes are more than the panel is wide
    m_strip->setFrameShape(QFrame::NoFrame);
    m_strip->setWidgetResizable(true);
    m_strip->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_strip->setWidget(boxes);
    m_strip->installEventFilter(this);
    row->addWidget(m_strip, 1);
    return m_columnsPart;
}

/** E1 as high as its boxes, and its scroll bar when they do not all fit beside each other. */
void VariantsPage::fitStrip() {
    const auto wanted = m_strip->widget()->sizeHint();
    const bool scrolls = wanted.width() > m_strip->width();
    m_strip->setFixedHeight(wanted.height() + (scrolls ? m_strip->horizontalScrollBar()->sizeHint().height() : 0));
}

/** E3, E4 and E6. */
QWidget *VariantsPage::makeButtons() {
    m_buttons = new QWidget;
    auto *row = new QHBoxLayout(m_buttons);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 8);
    m_add = new QPushButton(tr("+ Add variant"));
    nameScreenPart(*m_add, QLatin1StringView("SCR-PARAM-03.E3"), tr("Add a variant"));
    m_add->setToolTip(tr("A new row with the values of the chosen one"));
    m_showAll = new QPushButton(tr("Show all"));
    nameScreenPart(*m_showAll, QLatin1StringView("SCR-PARAM-03.E4"), tr("Show all variants side by side"));
    m_showAll->setCheckable(true);
    m_showAll->setToolTip(tr("Every variant side by side in the view, with its name"));
    auto *batch = new QLabel(QStringLiteral("<a href=\"batch\">%1</a>").arg(tr("Export ▸ Batch").toHtmlEscaped()));
    nameScreenPart(*batch, QLatin1StringView("SCR-PARAM-03.E6"), tr("Export every variant"));
    batch->setTextFormat(Qt::RichText);
    batch->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    batch->setToolTip(tr("A file for each variant, named from its values"));
    connect(m_add, &QPushButton::clicked, this, &VariantsPage::addVariant);
    connect(m_showAll, &QPushButton::toggled, this, &VariantsPage::showAllWanted);
    connect(batch, &QLabel::linkActivated, this, &VariantsPage::batchWanted);
    row->addWidget(m_add);
    row->addWidget(m_showAll);
    row->addStretch(1);
    row->addWidget(batch);
    return m_buttons;
}

void VariantsPage::showAll() {
    m_shape.clear();
    say({});
    read();
}

/** Reads the view `variants`, and fills the table again when its columns or rows are others; else it changes the values in it. */
void VariantsPage::read() {
    const auto view = QJsonDocument::fromJson(m_project.query(QStringLiteral("variants")).value_or(QByteArray())).object();
    m_columns.clear();
    for (const auto &column : view[QLatin1String("columns")].toArray())
        m_columns << column.toObject();
    m_rows.clear();
    for (const auto &value : view[QLatin1String("rows")].toArray()) {
        Row row{.id = text(value, "id"), .name = text(value, "name"), .problem = text(value, "problem"),
                .quantity = value[QLatin1String("quantity")].toInt(1), .formulas = {}};
        for (const auto &one : value[QLatin1String("values")].toArray())
            row.formulas.insert(text(one, "parameter"), text(one, "formula"));
        m_rows << row;
    }
    m_current = view[QLatin1String("current")].toString();
    const auto candidates = view[QLatin1String("candidates")].toArray();
    showColumns(candidates);

    QStringList shape;
    for (const auto &column : std::as_const(m_columns))
        shape << column[QLatin1String("id")].toString() + QLatin1Char(':') + column[QLatin1String("kind")].toString();
    shape << QStringLiteral("|");
    for (const auto &row : std::as_const(m_rows))
        shape << row.id;
    if (shape != m_shape) {
        m_shape = shape;
        fill();
    } else {
        update();
    }
    const bool none = candidates.isEmpty();
    m_empty->setText(none ? tr("Name some sizes first, on the %1 tab").arg(QStringLiteral("<a href=\"values\">%1</a>").arg(tr("Values")))
                     : m_rows.isEmpty() ? tr("One model, many sizes · Tick what should vary, then add a row")
                                        : QString());
    m_empty->setVisible(!m_empty->text().isEmpty());
    m_columnsPart->setVisible(!none);
    m_buttons->setVisible(!none);
    m_table->setVisible(!m_rows.isEmpty());
    m_showAll->setEnabled(!m_rows.isEmpty());
    if (m_rows.isEmpty())
        stopShowingAll();
    emit resized();
}

/** E1: the boxes again when the parameters are others; else only whether they are ticked. */
void VariantsPage::showColumns(const QJsonArray &candidates) {
    QStringList offered;
    for (const auto &one : candidates)
        offered << text(one, "id") + QLatin1Char(':') + text(one, "name");
    if (offered != m_offered) {
        m_offered = offered;
        qDeleteAll(m_varied);
        m_varied.clear();
        for (const auto &one : candidates) {
            const auto id = text(one, "id");
            auto *box = new QCheckBox(text(one, "name"));
            box->setObjectName(QStringLiteral("vary:") + id);
            showsWordsFrom(*box, WordsFrom::data); // the parameter's name
            if (const auto part = text(one, "part"); !part.isEmpty())
                box->setToolTip(tr("A parameter of %1").arg(part));
            connect(box, &QCheckBox::clicked, this, [this, id](bool vary) {
                change(QStringLiteral("vary_parameter"), {{QStringLiteral("parameter"), id}, {QStringLiteral("vary"), vary}});
            });
            m_varied.insert(id, box);
            m_boxes->insertWidget(m_boxes->count() - 1, box); // before the stretch
        }
        fitStrip();
    }
    for (const auto &one : candidates)
        if (auto *box = m_varied.value(text(one, "id"))) {
            const QSignalBlocker quiet(box);
            box->setChecked(one[QLatin1String("varied")].toBool());
        }
}

/** The table anew: the name with its picture, a cell for each column, the quantity and the status. */
void VariantsPage::fill() {
    m_filling = true;
    m_table->setRowCount(0); // also puts the rows that were dragged back in their places
    const auto columns = static_cast<int>(m_columns.size());
    m_table->setColumnCount(columns + 3);
    QStringList headings{tr("Name")};
    for (const auto &column : std::as_const(m_columns))
        headings << column[QLatin1String("name")].toString();
    headings << tr("Quantity") << tr("Status");
    m_table->setHorizontalHeaderLabels(headings);
    m_table->setRowCount(static_cast<int>(m_rows.size()));
    QStringList handles;
    for (qsizetype i = 0; i < m_rows.size(); ++i) {
        fillRow(static_cast<int>(i), m_rows[i]);
        handles << QStringLiteral("≡");
    }
    m_table->setVerticalHeaderLabels(handles);
    fitSizes();
    m_filling = false;
}

/** The columns and rows as wide and high as what is in them, the pictures as large as the scale makes them. */
void VariantsPage::fitSizes() {
    m_table->setIconSize(scaled(THUMBNAIL));
    showPictures(); // a placeholder is as large as a picture, so rows do not grow when the pictures come
    m_table->resizeColumnsToContents();
    m_table->resizeRowsToContents();
    for (int i = 0; i < m_table->rowCount(); ++i)
        m_table->setRowHeight(i, std::max(m_table->rowHeight(i), m_table->iconSize().height() + scaled(8)));
    // never less than the headings and one whole row; the page scrolls when the panel is lower than that (#330)
    const int first = m_table->rowCount() > 0 ? m_table->rowHeight(0) : 0;
    m_table->setMinimumHeight(m_table->horizontalHeader()->sizeHint().height() + first + 2 * m_table->frameWidth() +
                              m_table->horizontalScrollBar()->sizeHint().height());
}

void VariantsPage::fillRow(int at, const Row &row) {
    auto *name = new QTableWidgetItem(row.name);
    name->setData(Qt::UserRole, row.id);
    name->setToolTip(tr("Click to bring the model to these sizes · double-click to rename"));
    m_table->setItem(at, 0, name);
    for (qsizetype i = 0; i < m_columns.size(); ++i)
        m_table->setCellWidget(at, static_cast<int>(i) + 1, cellFor(row, m_columns[i]));
    auto *quantity = new QSpinBox;
    quantity->setObjectName(QStringLiteral("quantity:") + row.id);
    quantity->setAccessibleName(tr("Quantity of %1").arg(row.name));
    quantity->setRange(1, 9999);
    quantity->setKeyboardTracking(false);
    quantity->setValue(row.quantity);
    connect(quantity, &QSpinBox::valueChanged, this, [this, id = row.id](int value) {
        change(QStringLiteral("change_variant"), {{QStringLiteral("variant"), id}, {QStringLiteral("quantity"), value}});
    });
    const auto columns = static_cast<int>(m_columns.size());
    m_table->setCellWidget(at, columns + 1, quantity);
    auto *status = new QTableWidgetItem;
    status->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    m_table->setItem(at, columns + 2, status);
    showStatus(at, row);
    showPictures();
}

/** A value field for a parameter of a row, or Yes and No for a yes/no one. */
QWidget *VariantsPage::cellFor(const Row &row, const QJsonObject &column) {
    const auto parameter = column[QLatin1String("id")].toString();
    const auto name = tr("%1 of %2").arg(column[QLatin1String("name")].toString(), row.name);
    const auto formula = row.formulas.value(parameter);
    const auto objectName = QStringLiteral("cell:%1:%2").arg(row.id, parameter);
    const auto send = [this, id = row.id, parameter](const QString &typed) {
        return change(QStringLiteral("change_variant"), {{QStringLiteral("variant"), id}, {QStringLiteral("values"), QJsonObject{{parameter, typed}}}});
    };
    if (column[QLatin1String("kind")].toString() == QLatin1String("yes_no")) {
        auto *choice = new QComboBox;
        choice->setObjectName(objectName);
        choice->setAccessibleName(name);
        choice->addItem(tr("Yes"), QStringLiteral("yes"));
        choice->addItem(tr("No"), QStringLiteral("no"));
        choice->setCurrentIndex(formula.trimmed() == QLatin1String("no") ? 1 : 0);
        connect(choice, &QComboBox::currentIndexChanged, this, [choice, send] { send(choice->currentData().toString()); });
        return choice;
    }
    auto *field = new ValueField(m_project, column[QLatin1String("kind")].toString());
    field->setObjectName(objectName);
    field->setLabel(name);
    field->setAsking(false);
    field->setFormula(formula);
    field->installEventFilter(this); // a field that says why grows by a line, and so does its row
    connect(field, &ValueField::formulaChanged, this, [field, send, this](const QString &typed) {
        if (!send(typed))
            field->refuse(m_project.problem());
    });
    return field;
}

/** The values, names, quantities and highlight of the rows that are there. */
void VariantsPage::update() {
    m_filling = true;
    for (qsizetype i = 0; i < m_rows.size(); ++i) {
        const auto &row = m_rows[i];
        const auto at = static_cast<int>(i);
        if (auto *name = m_table->item(at, 0); name && name->text() != row.name)
            name->setText(row.name);
        for (const auto &column : std::as_const(m_columns)) {
            const auto cell = QStringLiteral("cell:%1:%2").arg(row.id, column[QLatin1String("id")].toString());
            const auto formula = row.formulas.value(column[QLatin1String("id")].toString());
            if (auto *field = m_table->findChild<ValueField *>(cell); field && !field->isEdited() && field->formula() != formula)
                field->setFormula(formula);
            else if (auto *choice = m_table->findChild<QComboBox *>(cell)) {
                const QSignalBlocker quiet(choice);
                choice->setCurrentIndex(formula.trimmed() == QLatin1String("no") ? 1 : 0);
            }
        }
        if (auto *quantity = m_table->findChild<QSpinBox *>(QStringLiteral("quantity:") + row.id)) {
            const QSignalBlocker quiet(quantity);
            quantity->setValue(row.quantity);
        }
        showStatus(at, row);
    }
    m_filling = false;
}

/** E5 and the colours of a row: highlighted when the model is at it (R-PRM-015 C2), red when it does not build (S4). */
void VariantsPage::showStatus(int at, const Row &row) {
    const auto columns = static_cast<int>(m_columns.size());
    auto *status = m_table->item(at, columns + 2);
    auto *name = m_table->item(at, 0);
    if (!status || !name)
        return;
    const bool wasFilling = std::exchange(m_filling, true);
    const auto said = statusOf(row.id);
    const bool red = said.startsWith(QStringLiteral("⚠"));
    status->setText(said);
    QStringList sizes;
    for (const auto &column : std::as_const(m_columns))
        if (column[QLatin1String("kind")].toString() != QLatin1String("yes_no") && sizes.size() < 3)
            sizes << row.formulas.value(column[QLatin1String("id")].toString());
    status->setData(Qt::AccessibleTextRole, red ? tr("%1, does not build: %2").arg(row.name, said.mid(2))
                                                : tr("%1, %2, builds without errors").arg(row.name, sizes.join(tr(" by "))));
    const auto &palette = m_table->palette();
    const auto wrong = wrongColour(palette);
    status->setForeground(red ? wrong : said == QStringLiteral("✓") ? rightColour(palette) : palette.color(QPalette::PlaceholderText));
    name->setForeground(red ? wrong : palette.color(QPalette::Text));
    auto font = name->font();
    font.setBold(row.id == m_current);
    name->setFont(font);
    QColor back = row.id == m_current ? palette.color(QPalette::Highlight) : red ? wrong : QColor(Qt::transparent);
    back.setAlphaF(back.alpha() == 0 ? 0 : 0.18F);
    for (auto *item : {name, status})
        item->setBackground(back);
    m_filling = wasFilling;
}

/** The pictures of the rows, or a placeholder for those that are still drawn (S3). */
void VariantsPage::showPictures() {
    const auto ratio = devicePixelRatioF();
    const auto waiting = placeholder(m_table->iconSize(), m_table->palette(), ratio);
    const bool wasFilling = std::exchange(m_filling, true);
    for (int i = 0; i < m_table->rowCount() && i < m_rows.size(); ++i)
        if (auto *name = m_table->item(i, 0)) {
            const auto picture = m_pictures.picture(m_rows[i].id);
            name->setIcon(picture.isNull() ? waiting : picture);
        }
    m_filling = wasFilling;
}

QString VariantsPage::variantId(const QString &name) const {
    for (const auto &row : m_rows)
        if (row.name == name)
            return row.id;
    return {};
}

int VariantsPage::rowOf(const QString &id) const {
    for (qsizetype i = 0; i < m_rows.size(); ++i)
        if (m_rows[i].id == id)
            return static_cast<int>(i);
    return -1;
}

QString VariantsPage::statusOf(const QString &id) const {
    const auto row = rowOf(id);
    if (row < 0)
        return {};
    if (!m_rows[row].problem.isEmpty())
        return QStringLiteral("⚠ ") + m_rows[row].problem;
    const auto *shape = m_pictures.shape(id);
    if (!shape)
        return QStringLiteral("…");
    return shape->ok ? QStringLiteral("✓") : QStringLiteral("⚠ ") + shape->reason;
}

bool VariantsPage::isRed(const QString &id) const { return statusOf(id).startsWith(QStringLiteral("⚠")); }

bool VariantsPage::showsAll() const { return m_showAll->isChecked(); }

void VariantsPage::stopShowingAll() { m_showAll->setChecked(false); }

/** E3: a row with the values of the chosen one, or of the model; its name is ready to be typed over. */
void VariantsPage::addVariant() {
    QString name;
    for (int i = static_cast<int>(m_rows.size()) + 1; name.isEmpty() || !variantId(name).isEmpty(); ++i)
        name = tr("Variant %1").arg(i);
    QJsonObject arguments{{QStringLiteral("name"), name}};
    if (const auto chosen = m_table->currentRow(); chosen >= 0 && chosen < m_rows.size())
        arguments[QStringLiteral("copy")] = m_rows[chosen].id;
    if (!change(QStringLiteral("add_variant"), arguments))
        return;
    read();
    if (const auto at = rowOf(variantId(name)); at >= 0) {
        m_table->setCurrentCell(at, 0);
        m_table->setFocus();
        m_table->editItem(m_table->item(at, 0));
    }
}

/** I3: Delete removes the chosen row. */
void VariantsPage::removeChosen() {
    const auto chosen = m_table->currentRow();
    if (chosen >= 0 && chosen < m_rows.size())
        change(QStringLiteral("delete_variant"), {{QStringLiteral("variant"), m_rows[chosen].id}});
}

/** I3: a row was dragged by its handle; the table is filled again in the order of the project. */
void VariantsPage::rowMoved(int from, int to) {
    if (from < m_rows.size())
        change(QStringLiteral("move_variant"), {{QStringLiteral("variant"), m_rows[from].id}, {QStringLiteral("to"), to}});
    m_shape.clear();
    read();
}

void VariantsPage::nameEdited(int at, int column) {
    if (m_filling || column != 0 || at >= m_rows.size())
        return;
    auto *item = m_table->item(at, 0);
    const auto typed = item->text().trimmed();
    if (typed == m_rows[at].name)
        return;
    if (!change(QStringLiteral("change_variant"), {{QStringLiteral("variant"), m_rows[at].id}, {QStringLiteral("name"), typed}})) {
        const QSignalBlocker quiet(m_table);
        item->setText(m_rows[at].name);
    }
}

/** Runs a command, and says why when the project refused it. */
bool VariantsPage::change(const QString &type, const QJsonObject &arguments) {
    const bool done = m_project.execute(commandText(type, arguments, {}));
    say(done ? QString() : m_project.problem());
    return done;
}

void VariantsPage::say(const QString &text) {
    if (text == m_message->text() && m_message->isHidden() == text.isEmpty())
        return;
    m_message->setText(text);
    m_message->setVisible(!text.isEmpty());
    if (!text.isEmpty()) {
        auto palette = m_message->palette();
        palette.setColor(QPalette::WindowText, wrongColour(palette));
        m_message->setPalette(palette);
    }
    emit resized();
}

bool VariantsPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_strip) {
        if (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest)
            fitStrip(); // after a change of scale too, which gives the boxes other sizes
        return QWidget::eventFilter(watched, event);
    }
    if (watched != m_table) {
        if (event->type() == QEvent::LayoutRequest)
            QTimer::singleShot(0, this, [this] {
                fitSizes();
                emit resized();
            });
        return QWidget::eventFilter(watched, event);
    }
    if (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress)
        return QWidget::eventFilter(watched, event);
    const int key = static_cast<QKeyEvent *>(event)->key();
    if ((key != Qt::Key_Delete && key != Qt::Key_Backspace) || !m_table->hasFocus()) // not while a name or a value is typed
        return QWidget::eventFilter(watched, event);
    event->accept(); // the row, not the selection of the model
    if (event->type() == QEvent::KeyPress)
        removeChosen();
    return true;
}
