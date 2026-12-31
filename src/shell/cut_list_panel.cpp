#include "cut_list_panel.h"

#include "cards.h"
#include "cut_list_page.h"
#include "form_rows.h"
#include "interface_scale.h"
#include "lumber_order_page.h"
#include "screen_part.h"
#include "sheet_layout_page.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QCheckBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QStyle>
#include <QTabBar>
#include <QToolButton>
#include <QVBoxLayout>

#include <array>

using namespace Qt::StringLiterals;

CutListPanel::CutListPanel(Project &project, QWidget *parent)
    : QWidget(parent), m_tabs(new QTabBar), m_tools(new QWidget), m_rough(new QCheckBox(tr("Rough sizes"))), m_save(new QPushButton(tr("Save CSV"))),
      m_print(new QPushButton(tr("Print"))), m_pages(new QStackedWidget), m_list(new CutListPage), m_order(new LumberOrderPage),
      m_layout(new SheetLayoutPage(project)), m_said(new QLabel), m_notPlaced(quietLabel({}, true)) {
    nameScreenPart(*this, QLatin1StringView("SCR-WOOD-08"), tr("Cut list"));
    m_tabs->setObjectName(u"cutListTabs"_s);
    m_tabs->setAccessibleName(tr("Cut list, lumber order and sheet layout"));
    m_tabs->setDrawBase(false);
    m_tabs->setExpanding(false);
    for (const auto &name : {tr("Cut list"), tr("Lumber order"), tr("Sheet layout")})
        m_tabs->addTab(name);
    nameScreenPart(*m_rough, QLatin1StringView("SCR-WOOD-08.E3"), tr("Rough sizes"));
    m_rough->setToolTip(tr("Shows how large to cut parts of rough boards before milling: 1/4 in more in thickness and 1 in more in length"));
    m_save->setObjectName(u"saveCutList"_s);
    m_save->setToolTip(tr("Saves the cut list as a table that a spreadsheet opens"));
    m_print->setObjectName(u"printCutList"_s);
    auto *files = new QWidget;
    nameScreenPart(*files, QLatin1StringView("SCR-WOOD-08.E8"), tr("Save CSV and Print"));
    auto *both = newFormRow();
    files->setLayout(both);
    both->addWidget(m_save);
    both->addWidget(m_print);
    auto *close = new QToolButton;
    close->setObjectName(u"closeCutList"_s);
    close->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    close->setAutoRaise(true);
    close->setAccessibleName(tr("Close the cut list"));
    close->setToolTip(tr("Close the cut list"));
    close->setFocusPolicy(Qt::TabFocus);
    m_said->setObjectName(u"cutListSaid"_s);
    m_said->setTextFormat(Qt::PlainText);
    m_said->setWordWrap(true);
    showsWordsFrom(*m_said, WordsFrom::core);
    colourWords(*m_said, checkColour(palette()));
    m_said->hide();
    m_notPlaced->setObjectName(u"notPlacedToCut"_s);
    m_notPlaced->setTextFormat(Qt::PlainText);
    m_notPlaced->setWordWrap(true);
    showsWordsFrom(*m_notPlaced, WordsFrom::data);

    auto *tools = newFormRow();
    m_tools->setLayout(tools);
    tools->addWidget(m_rough);
    tools->addStretch();
    tools->addWidget(files);
    auto *top = newFormRow();
    top->addWidget(m_tabs);
    top->addWidget(m_tools, 1);
    top->addStretch();
    top->addWidget(close);
    m_top = top;
    m_pages->addWidget(m_list);
    m_pages->addWidget(m_order);
    auto *scroll = new SteadyScrollArea; // a low window has no room for a sheet that can still be read
    scroll->setWidget(m_layout);
    m_pages->addWidget(scroll);
    auto *rows = new QVBoxLayout(this);
    setScaledMargins(*rows, 8, 4, 8, 6);
    setScaledSpacing(*rows, 4);
    m_rows = rows;
    rows->addLayout(top);
    rows->addWidget(m_said);
    rows->addWidget(m_pages, 1);
    rows->addWidget(m_notPlaced);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
    setAutoFillBackground(true); // in a low window it lies over the lower edge of the view

    connect(m_tabs, &QTabBar::currentChanged, this, [this] {
        showTab();
        emit tabOpened(tab());
    });
    connect(m_rough, &QCheckBox::toggled, this, &CutListPanel::roughChanged);
    connect(m_save, &QPushButton::clicked, this, &CutListPanel::saveWanted);
    connect(m_print, &QPushButton::clicked, this, &CutListPanel::printWanted);
    connect(close, &QToolButton::clicked, this, &CutListPanel::closeWanted);
    whenScaled(*this, [this] { updateGeometry(); });
    showTab();
}

bool CutListPanel::event(QEvent *event) {
    if (event->type() == QEvent::Resize || event->type() == QEvent::LayoutRequest)
        placeTools();
    return QWidget::event(event);
}

/** The buttons get a row of their own where the names of the tabs would lose their room beside them: a narrow window, wide letters. */
void CutListPanel::placeTools() {
    if (!m_top || !m_rows)
        return;
    const auto &close = *m_top->itemAt(m_top->count() - 1);
    const auto wanted = m_tabs->sizeHint().width() + m_tools->sizeHint().width() + close.sizeHint().width() + 3 * m_top->spacing();
    const auto below = wanted > m_rows->contentsRect().width();
    if (below == (m_rows->indexOf(m_tools) >= 0))
        return;
    if (below) {
        m_top->removeWidget(m_tools);
        m_rows->insertWidget(1, m_tools);
    } else {
        m_rows->removeWidget(m_tools);
        m_top->insertWidget(1, m_tools, 1);
    }
}

CutListPanel::Tab CutListPanel::tab() const { return Tab(m_tabs->currentIndex()); }

void CutListPanel::openTab(Tab tab) { m_tabs->setCurrentIndex(tab); }

bool CutListPanel::wantsRough() const { return m_rough->isChecked(); }

void CutListPanel::showTab() {
    m_pages->setCurrentIndex(tab());
    m_rough->setVisible(tab() == List);
    m_notPlaced->setVisible(tab() != List && !notPlaced().isEmpty());
    const auto words = std::array{tr("Prints the cut list"), tr("Prints the lumber order"), tr("Prints each sheet on a page of its own")};
    m_print->setToolTip(words[tab()]);
}

void CutListPanel::say(const QString &words) {
    m_said->setText(words);
    m_said->setVisible(!words.isEmpty());
    if (words.isEmpty())
        return;
    QAccessibleAnnouncementEvent event(this, words);
    QAccessible::updateAccessibility(&event);
}

QString CutListPanel::said() const { return m_said->text(); }

// trace: R-WOOD-017.C1, R-WOOD-018.C1
void CutListPanel::showNotPlaced(const QStringList &names) {
    m_notPlaced->setText(names.isEmpty() ? QString() : tr("Not placed in Assembly, not counted: %1").arg(names.join(u", "_s)));
    m_notPlaced->setVisible(tab() != List && !names.isEmpty());
}

QString CutListPanel::notPlaced() const { return m_notPlaced->text(); }

void CutListPanel::setSaving(bool isSaving) { m_save->setEnabled(!isSaving); }

QSize CutListPanel::sizeHint() const { return {scaled(600), scaled(260)}; }
