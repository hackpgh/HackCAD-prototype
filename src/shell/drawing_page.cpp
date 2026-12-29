#include "drawing_page.h"

#include "cards.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sheet_paper.h"
#include "sketch_command.h"

#include <QDate>
#include <QEvent>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPointF>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using Qt::StringLiterals::operator""_s;

DrawingPage::DrawingPage(Project &project, QWidget &view, bool needsWindow)
    : QFrame(&view), m_project(project),
      m_reading(project, u"sheet"_s, [this](const QJsonObject &sheet) { showRead(sheet); }) {
    nameScreenPart(*this, QLatin1StringView("SCR-DRAW-01"), tr("Drawing"));
    if (needsWindow) { // over a picture that the graphics card draws into the view's own window
        setAttribute(Qt::WA_DontCreateNativeAncestors);
        setAttribute(Qt::WA_NativeWindow);
    }
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Mid);
    setCursor(Qt::ArrowCursor);
    m_paper = new SheetPaper;
    nameScreenPart(*m_paper, QLatin1StringView("SCR-DRAW-01.E1"), tr("Sheet"));
    m_empty = quietLabel(tr("No drawings yet · Click New sheet to draw a part"));
    m_empty->setObjectName(u"noSheets"_s);
    m_empty->setWordWrap(true);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 0);
    layout->addWidget(makeList());
    layout->addWidget(m_paper, 1);
    layout->addStretch(); // the room right of the list while there is no sheet
    hide();

    connect(m_paper, &SheetPaper::moveWanted, this, [this](const QString &kind, double x, double y, bool free) {
        if (!send(u"move_view"_s, {{u"view"_s, kind}, {u"x"_s, x}, {u"y"_s, y}, {u"free"_s, free}}))
            m_paper->setSheet(m_paper->sheet()); // back where it was
    });
    connect(m_paper, &SheetPaper::cellTyped, this,
            [this](const QString &cell, const QString &text) { send(u"set_title_cell"_s, {{u"cell"_s, cell}, {u"text"_s, text}}); });
    m_paper->setLabelPreview([this](const QJsonObject &dimension, const QPointF &at) { return dimensionAt(dimension, at); });
    connect(m_paper, &SheetPaper::labelMoved, this, [this](const QString &dimension, double x, double y) {
        if (!send(u"move_dimension"_s, {{u"dimension"_s, dimension}, {u"at"_s, QJsonObject{{u"x"_s, x}, {u"y"_s, y}}}}))
            m_paper->setSheet(m_paper->sheet()); // back where it was
    });
    connect(m_paper, &SheetPaper::tableMoved, this, [this](const QString &table, double x, double y) {
        if (!send(u"move_hole_table"_s, {{u"table"_s, table}, {u"at"_s, QJsonObject{{u"x"_s, x}, {u"y"_s, y}}}}))
            m_paper->setSheet(m_paper->sheet()); // back where it was
    });
    connect(m_paper, &SheetPaper::frameMoved, this, [this](const QString &tolerance, double x, double y) {
        if (!send(u"move_geometric_tolerance"_s, {{u"tolerance"_s, tolerance}, {u"at"_s, QJsonObject{{u"x"_s, x}, {u"y"_s, y}}}}))
            m_paper->setSheet(m_paper->sheet()); // back where it was
    });
    connect(m_paper, &SheetPaper::selectedChanged, this, &DrawingPage::shownChanged);
    for (const auto signal : {&Project::changed, &Project::opened})
        connect(&project, signal, this, [this] {
            if (!isHidden())
                showSheets();
        });
    view.installEventFilter(this);
}

QWidget *DrawingPage::makeList() {
    auto *column = new QFrame;
    column->setFrameShape(QFrame::StyledPanel);
    column->setAutoFillBackground(true);
    column->setBackgroundRole(QPalette::Window);
    nameScreenPart(*column, QLatin1StringView("SCR-DRAW-01.E2"), tr("Sheets"));
    setScaledFixedWidth(*column, 180);
    m_list = new QListWidget;
    m_list->setObjectName(u"sheetList"_s);
    m_list->setAccessibleName(tr("Sheets"));
    m_list->setContextMenuPolicy(Qt::CustomContextMenu);
    m_new = new QPushButton(tr("New sheet"));
    m_new->setObjectName(u"newSheet"_s);
    auto *layout = new QVBoxLayout(column);
    setScaledMargins(*layout, 8);
    setScaledSpacing(*layout, 6);
    layout->addWidget(boldLabel(tr("Sheets")));
    layout->addWidget(m_list, 1);
    layout->addWidget(m_empty); // in the list, clear of the view's buttons over the right of the page
    layout->addWidget(m_new);
    connect(m_new, &QPushButton::clicked, this, &DrawingPage::newSheetWanted);
    connect(m_list, &QListWidget::currentItemChanged, this, [this] {
        read();
        emit shownChanged();
    });
    connect(m_list, &QListWidget::customContextMenuRequested, this, [this](const QPoint &at) {
        auto *item = m_list->itemAt(at);
        if (!item)
            return;
        QMenu menu;
        menu.setObjectName(u"sheetMenu"_s);
        const auto id = item->data(Qt::UserRole).toString();
        menu.addAction(tr("Delete sheet"), this, [this, id] { deleteSheet(id); });
        menu.exec(m_list->viewport()->mapToGlobal(at));
    });
    return column;
}

void DrawingPage::showPage(bool shown) {
    if (shown) {
        setGeometry(parentWidget()->rect());
        showSheets();
        show();
        raise();
    } else {
        m_reading.cancel();
        m_paper->setUpdating(false);
        hide();
    }
}

QString DrawingPage::sheet() const { return m_list->currentItem() ? m_list->currentItem()->data(Qt::UserRole).toString() : QString(); }

int DrawingPage::sheetCount() const { return m_list->count(); }

void DrawingPage::openSheet(const QString &id) {
    for (int i = 0; i < m_list->count(); ++i)
        if (m_list->item(i)->data(Qt::UserRole).toString() == id)
            m_list->setCurrentRow(i);
}

/** Lists the sheets as the project has them now, keeps the one that is open, and reads it again. */
void DrawingPage::showSheets() {
    const auto open = sheet();
    const auto sheets = QJsonDocument::fromJson(m_project.query(u"sheets"_s).value_or(QByteArray())).object()[u"sheets"].toArray();
    {
        const QSignalBlocker quiet(m_list);
        m_list->clear();
        for (const auto &value : sheets) {
            const auto one = value.toObject();
            auto *item = new QListWidgetItem(tr("%1 · %2").arg(one[u"name"].toString(), one[u"size"].toString()), m_list);
            item->setData(Qt::UserRole, one[u"id"].toString());
            if (one[u"id"].toString() == open)
                m_list->setCurrentItem(item);
        }
        if (!m_list->currentItem() && m_list->count() > 0)
            m_list->setCurrentRow(0);
    }
    m_empty->setVisible(sheets.isEmpty());
    m_paper->setVisible(!sheets.isEmpty());
    read();
    emit shownChanged();
}

/** Reads the open sheet beside the window. */
void DrawingPage::read() {
    const auto id = sheet();
    if (id.isEmpty()) {
        m_reading.cancel();
        m_paper->clear();
        m_paper->setUpdating(false);
        return;
    }
    m_paper->setUpdating(m_reading.read({{u"sheet"_s, id}}));
}

void DrawingPage::showRead(const QJsonObject &sheet) {
    m_paper->setUpdating(false);
    if (sheet.contains(u"id"))
        m_paper->setSheet(sheet);
    m_paper->setInches(m_project.units().id != u"mm"_s);
    emit shownChanged();
    emit sheetRead();
}

QJsonObject DrawingPage::dimensionAt(const QJsonObject &measured, const QPointF &at) const {
    const QJsonObject args{{u"measured"_s, measured[u"measured"]}, {u"place"_s, measured[u"place"]}, {u"at"_s, QJsonObject{{u"x"_s, at.x()}, {u"y"_s, at.y()}}}};
    const auto drawn = m_project.query(u"dimension_at"_s, QJsonDocument(args).toJson(QJsonDocument::Compact));
    return drawn ? QJsonDocument::fromJson(*drawn).object() : QJsonObject();
}

bool DrawingPage::send(const QString &type, QJsonObject args) {
    if (!args.contains(u"sheet"))
        args[u"sheet"_s] = sheet();
    args[u"date"_s] = QDate::currentDate().toString(Qt::ISODate);
    return m_project.execute(commandText(type, args, {}));
}

void DrawingPage::deleteSheet(const QString &id) { send(u"delete_sheet"_s, {{u"sheet"_s, id}}); }

bool DrawingPage::eventFilter(QObject *watched, QEvent *event) {
    if (watched == parentWidget() && event->type() == QEvent::Resize && !isHidden())
        setGeometry(parentWidget()->rect());
    return QFrame::eventFilter(watched, event);
}
