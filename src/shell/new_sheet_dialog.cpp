#include "new_sheet_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "picture_button.h"
#include "project.h"
#include "screen_part.h"
#include "sheet_paper.h"
#include "sketch_command.h"
#include "translations.h"

#include <QButtonGroup>
#include <QDate>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

/** The sheet as a plan would make it: the paper, its border and title block, and each view as a grey box with its name (E5). */
class SheetPreview : public QWidget {
public:
    SheetPreview() { setScaledMinimumSize(*this, QSize(240, 180)); } // so that the dialog fits a 1280 px screen at 200 %
    void setPlan(const QJsonObject &plan) {
        m_plan = plan;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        const auto paper = m_plan[u"paper"].toObject();
        const double width = paper[u"width"].toDouble(), height = paper[u"height"].toDouble();
        if (width <= 0 || height <= 0)
            return;
        const double margin = scaled(8.0), k = std::min((this->width() - 2 * margin) / width, (this->height() - 2 * margin) / height);
        const QPointF origin((this->width() - width * k) / 2, (this->height() + height * k) / 2);
        const auto rect = [&](double x, double y, double w, double h) { return QRectF(origin.x() + x * k, origin.y() - (y + h) * k, w * k, h * k); };
        const QColor line(0x8d, 0x96, 0xa0), fill(0xdf, 0xe2, 0xe6);
        painter.fillRect(rect(0, 0, width, height).translated(3, 3), QColor(0, 0, 0, 40));
        painter.fillRect(rect(0, 0, width, height), Qt::white); // paper is white in any colours of the app
        painter.setPen(QPen(line, 1));
        constexpr double GAP = 10, BLOCK_WIDTH = 170, BLOCK_HEIGHT = 30; // as the core lays out a sheet
        painter.drawRect(rect(GAP, GAP, width - 2 * GAP, height - 2 * GAP));
        painter.setBrush(fill);
        painter.drawRect(rect(width - GAP - BLOCK_WIDTH, GAP, BLOCK_WIDTH, BLOCK_HEIGHT));
        for (const auto &value : m_plan[u"views"].toArray()) {
            const auto view = value.toObject();
            const double w = view[u"width"].toDouble(), h = view[u"height"].toDouble();
            const auto box = rect(view[u"x"].toDouble() - w / 2, view[u"y"].toDouble() - h / 2, w, h);
            painter.setPen(QPen(line, 1));
            painter.setBrush(fill);
            painter.drawRect(box);
            painter.setPen(QColor(0x22, 0x22, 0x22));
            painter.drawText(box.adjusted(-40, 0, 40, 0), Qt::AlignCenter, viewName(view[u"kind"].toString()));
        }
    }

private:
    QJsonObject m_plan;
};

namespace {

const QStringList SIZES{u"Letter"_s, u"Tabloid"_s, u"A4"_s, u"A3"_s};
const QStringList LAYOUTS{u"plain"_s, u"shop"_s, u"woodworking"_s, u"casting"_s};

/** The little picture of a projection: where the top and right views lie around the front view. */
PictureButton::Draw projectionPicture(bool third) {
    return [third](QPainter &painter, const QPalette &palette) {
        painter.setPen(QPen(palette.color(QPalette::ButtonText), 1.2));
        painter.setBrush(Qt::NoBrush);
        const QRectF front(third ? 3 : 8, third ? 9 : 3, 9, 6);
        painter.drawRect(front);
        painter.drawRect(QRectF(front.left(), third ? 3 : 12, 9, 4));    // top: above in third angle, below in first
        painter.drawRect(QRectF(third ? 14 : 2, front.top(), 4, 6)); // right: beside it, on the other side in first angle
    };
}

QLabel *heading(const QString &text) { return boldLabel(text, 0); }

} // namespace

NewSheetDialog::NewSheetDialog(Project &project, const QStringList &chosen, QWidget *parent)
    : QDialog(parent), m_project(project),
      m_planning([](const Asked &asked, const JobToken &token) { return Project::readApart(*asked.apart, token.flag()); },
                 [this](const Asked &asked) { return asked.number == m_asked; },
                 [this](const Asked &, std::optional<QByteArray> read) {
                     const auto plan = read ? QJsonDocument::fromJson(*read).object() : QJsonObject();
                     if (!plan[u"stopped"].toBool())
                         showPlan(plan);
                 }) {
    nameScreenPart(*this, QLatin1StringView("DLG-DRAW-01"), tr("New sheet"));
    setWindowTitle(tr("New sheet"));
    auto *left = new QVBoxLayout;
    setScaledSpacing(*left, 8);
    left->addWidget(heading(tr("What to draw")));
    left->addWidget(makeParts(chosen));
    left->addWidget(heading(tr("Sheet")));
    left->addWidget(makeSheet());
    left->addWidget(heading(tr("Projection")));
    left->addWidget(makeProjection());
    left->addStretch();
    auto *right = new QVBoxLayout;
    setScaledSpacing(*right, 8);
    right->addWidget(heading(tr("Template")));
    right->addWidget(makeTemplate());
    right->addWidget(makePreview(), 1);
    m_message = new QLabel;
    m_message->setObjectName(u"sheetMessage"_s);
    showsWordsFrom(*m_message, WordsFrom::core);
    m_message->setTextFormat(Qt::PlainText);
    m_message->setWordWrap(true);
    m_message->hide();
    m_next = new QPushButton;
    m_next->setObjectName(u"tryNext"_s);
    m_next->setAutoDefault(false);
    m_next->hide();
    connect(m_next, &QPushButton::clicked, this, [this] {
        const auto next = m_plan[u"next"].toString();
        if (const auto row = SIZES.indexOf(next); row >= 0)
            m_sizes->setCurrentRow(int(row));
    });
    m_create = new QPushButton(tr("Create sheet"));
    nameScreenPart(*m_create, QLatin1StringView("DLG-DRAW-01.E6"), tr("Create sheet"));
    m_create->setDefault(true); // Enter creates (I2)
    m_create->setEnabled(false);
    connect(m_create, &QPushButton::clicked, this, &NewSheetDialog::accept);
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setAutoDefault(false);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject); // and Esc
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_message, 1);
    buttons->addWidget(m_next);
    buttons->addWidget(cancel);
    buttons->addWidget(m_create);
    auto *columns = new QHBoxLayout;
    setScaledSpacing(*columns, 20);
    columns->addLayout(left);
    columns->addLayout(right, 1);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    layout->addLayout(columns);
    layout->addLayout(buttons); // under both columns, so that a long message does not widen the dialog
    makeRoomToHit(*this);
    fitWhenScaled(*this, [this] { return naturalSize(*this); }); // smaller again when the scale is
    plan();
}

QWidget *NewSheetDialog::makeParts(const QStringList &chosen) {
    m_parts = new QListWidget;
    nameScreenPart(*m_parts, QLatin1StringView("DLG-DRAW-01.E1"), tr("What to draw"));
    for (const auto &part : m_project.parts()) {
        auto *item = new QListWidgetItem(part.name, m_parts);
        item->setData(Qt::UserRole, part.id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(chosen.isEmpty() || chosen.contains(part.id) ? Qt::Checked : Qt::Unchecked); // the selection in Model
    }
    whenScaled(*m_parts, [this] { m_parts->setMaximumHeight(scaled(120)); });
    connect(m_parts, &QListWidget::itemChanged, this, &NewSheetDialog::plan);
    return m_parts;
}

QWidget *NewSheetDialog::makeSheet() {
    auto *holder = new QWidget;
    nameScreenPart(*holder, QLatin1StringView("DLG-DRAW-01.E2"), tr("Sheet"));
    m_sizes = new QListWidget;
    m_sizes->setObjectName(u"sheetSizes"_s);
    m_sizes->setAccessibleName(tr("Sheet size"));
    m_sizes->addItems({tr("Letter"), tr("Tabloid"), u"A4"_s, u"A3"_s}); // in the order of SIZES, which the core takes
    whenScaled(*m_sizes, [this] { m_sizes->setMaximumHeight(scaled(96)); }); // four rows; not from the font, which changes after this
    m_landscape = new QRadioButton(tr("Landscape"));
    m_landscape->setObjectName(u"landscape"_s);
    m_landscape->setChecked(true);
    m_portrait = new QRadioButton(tr("Portrait"));
    m_portrait->setObjectName(u"portrait"_s);
    auto *turn = new QHBoxLayout;
    setScaledSpacing(*turn, 18);
    turn->addWidget(m_landscape);
    turn->addWidget(m_portrait);
    turn->addStretch();
    auto *layout = new QVBoxLayout(holder);
    setScaledMargins(*layout, 0);
    layout->addWidget(m_sizes);
    layout->addLayout(turn);
    connect(m_sizes, &QListWidget::currentRowChanged, this, &NewSheetDialog::plan);
    connect(m_portrait, &QRadioButton::toggled, this, &NewSheetDialog::plan);
    return holder;
}

QWidget *NewSheetDialog::makeProjection() {
    auto *holder = new QWidget;
    nameScreenPart(*holder, QLatin1StringView("DLG-DRAW-01.E3"), tr("Projection"));
    m_projection = new QButtonGroup(this);
    auto *layout = new QHBoxLayout(holder);
    setScaledMargins(*layout, 0);
    for (const bool third : {true, false}) {
        auto *button = new PictureButton(third ? tr("Third angle (US)") : tr("First angle (Europe)"), projectionPicture(third), holder);
        button->setObjectName(third ? u"third"_s : u"first"_s);
        button->setCheckable(true);
        button->setAutoDefault(false);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setAccessibleName(third ? tr("Third angle, views unfold like a glass box") // A1
                                        : tr("First angle, views fold back like the pages of a book"));
        m_projection->addButton(button, third ? 0 : 1);
        layout->addWidget(button);
    }
    m_projection->button(0)->setChecked(true);
    connect(m_projection, &QButtonGroup::idToggled, this, [this](int, bool on) {
        if (on)
            plan();
    });
    return holder;
}

QWidget *NewSheetDialog::makeTemplate() {
    auto *holder = new QWidget;
    nameScreenPart(*holder, QLatin1StringView("DLG-DRAW-01.E4"), tr("Template"));
    m_layout = new QButtonGroup(this);
    auto *layout = new QGridLayout(holder); // two by two, which keeps the dialog narrow at large text
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 6);
    whenScaled(*holder, [layout] { layout->setHorizontalSpacing(scaled(18)); });
    const QStringList names{tr("Plain"), tr("Shop drawing"), tr("Woodworking plan"), tr("Casting")};
    for (int i = 0; i < names.size(); ++i) {
        auto *button = new QRadioButton(names[i]);
        button->setObjectName(u"layout-"_s + LAYOUTS[i]);
        m_layout->addButton(button, i);
        layout->addWidget(button, i / 2, i % 2);
    }
    layout->setColumnStretch(2, 1);
    m_layout->button(0)->setChecked(true);
    connect(m_layout, &QButtonGroup::idToggled, this, [this](int, bool on) {
        if (on)
            plan();
    });
    return holder;
}

QWidget *NewSheetDialog::makePreview() {
    auto *holder = new QWidget;
    nameScreenPart(*holder, QLatin1StringView("DLG-DRAW-01.E5"), tr("Preview"));
    m_scale = new QLabel;
    m_scale->setObjectName(u"sheetScale"_s);
    m_scale->setTextFormat(Qt::PlainText);
    auto *top = new QHBoxLayout;
    top->addWidget(heading(tr("Preview")));
    top->addStretch();
    top->addWidget(m_scale);
    m_preview = new SheetPreview;
    auto *layout = new QVBoxLayout(holder);
    setScaledMargins(*layout, 0, 8, 0, 0);
    layout->addLayout(top);
    layout->addWidget(m_preview, 1);
    return holder;
}

/** The arguments of `sheet_plan` for the choices; none but the parts until the project's defaults are shown. */
QJsonObject NewSheetDialog::wish() const {
    QJsonArray parts;
    for (int i = 0; i < m_parts->count(); ++i)
        if (m_parts->item(i)->checkState() == Qt::Checked)
            parts << m_parts->item(i)->data(Qt::UserRole).toString();
    QJsonObject args{{u"parts"_s, parts}};
    if (parts.isEmpty())
        args[u"parts"_s] = QJsonArray{u"none"_s}; // nothing chosen: nothing to draw, not all
    if (!m_hasDefaults)
        return args;
    if (m_sizes->currentRow() >= 0)
        args[u"size"_s] = SIZES.value(m_sizes->currentRow());
    args[u"portrait"_s] = m_portrait->isChecked();
    args[u"projection"_s] = m_projection->checkedId() == 0 ? u"third"_s : u"first"_s;
    args[u"layout"_s] = LAYOUTS.value(std::max(0, m_layout->checkedId()));
    return args;
}

void NewSheetDialog::plan() {
    QString reason;
    auto apart = m_project.queryApart(u"sheet_plan"_s, QJsonDocument(wish()).toJson(QJsonDocument::Compact), &reason);
    if (!apart) {
        m_planning.cancel();
        return showPlan({{u"message"_s, reason}, {u"empty"_s, true}});
    }
    m_planning.start({.number = ++m_asked, .apart = std::move(apart)});
}

void NewSheetDialog::showDefaults(const QJsonObject &defaults) {
    const QSignalBlocker sizes(m_sizes), portrait(m_portrait), projection(m_projection), layout(m_layout);
    m_sizes->setCurrentRow(std::max(0, static_cast<int>(SIZES.indexOf(defaults[u"size"].toString()))));
    (defaults[u"portrait"].toBool() ? m_portrait : m_landscape)->setChecked(true);
    m_projection->button(defaults[u"projection"].toString() == u"first"_s ? 1 : 0)->setChecked(true);
    m_layout->button(std::max(0, static_cast<int>(LAYOUTS.indexOf(defaults[u"layout"].toString()))))->setChecked(true);
    m_hasDefaults = true;
}

void NewSheetDialog::showPlan(const QJsonObject &plan) {
    if (!m_hasDefaults && plan.contains(u"defaults"))
        showDefaults(plan[u"defaults"].toObject()); // the plan was made for them already
    m_plan = plan;
    const bool empty = plan[u"empty"].toBool(), fits = plan[u"fits"].toBool();
    m_preview->setPlan(empty ? QJsonObject{{u"paper"_s, plan[u"paper"]}} : plan);
    m_scale->setText(empty ? QString() : tr("Scale %1").arg(plan[u"scaleText"].toString()));
    m_message->setText(plan[u"message"].toString());
    m_message->setVisible(!m_message->text().isEmpty());
    m_next->setText(tr("Use %1").arg(plan[u"next"].toString()));
    m_next->setVisible(!empty && !fits && !plan[u"next"].toString().isEmpty());
    m_sizes->setProperty("attention", !empty && !fits); // S2: the sheets are highlighted
    m_sizes->setStyleSheet(!empty && !fits ? u"QListWidget { border: 2px solid #d08a00; }"_s : QString());
    m_create->setEnabled(!empty && fits);
    fitToScreen(*this, naturalSize(*this).expandedTo(size())); // as it is when the scale changes: the room the message wants
}

void NewSheetDialog::accept() {
    if (!m_create->isEnabled() || m_planning.isRunning())
        return;
    QJsonArray views;
    for (const auto &value : m_plan[u"views"].toArray()) {
        const auto view = value.toObject();
        views << QJsonObject{{u"kind"_s, view[u"kind"]}, {u"x"_s, view[u"x"]}, {u"y"_s, view[u"y"]}};
    }
    const QJsonObject args{{u"parts"_s, m_plan[u"parts"]},
                           {u"size"_s, m_plan[u"size"]},
                           {u"portrait"_s, m_plan[u"portrait"]},
                           {u"projection"_s, m_plan[u"projection"]},
                           {u"layout"_s, m_plan[u"layout"]},
                           {u"scale"_s, m_plan[u"scale"]},
                           {u"views"_s, views},
                           {u"date"_s, QDate::currentDate().toString(Qt::ISODate)}};
    if (!m_project.execute(commandText(u"add_sheet"_s, args, {}))) {
        m_message->setText(tr("The sheet could not be made"));
        m_message->show();
        return;
    }
    const auto sheets = QJsonDocument::fromJson(m_project.query(u"sheets"_s).value_or(QByteArray())).object()[u"sheets"].toArray();
    m_created = sheets.isEmpty() ? QString() : sheets.last().toObject()[u"id"].toString();
    QDialog::accept();
}
