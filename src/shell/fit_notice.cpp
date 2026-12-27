#include "fit_notice.h"

#include "fit_test.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "theme.h"
#include "tool_register.h"
#include "translations.h"
#include "viewport.h"
#include "workspace_mode.h"

#include <QBoxLayout>
#include <QLabel>
#include <QToolButton>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

FitNotice::FitNotice(const ModeHost &host, FitTest &test)
    : m_host(host), m_test(test), m_box(new QWidget), m_card(new QVBoxLayout), m_more(new QLabel), m_problem(new QLabel) {
    setParent(&host.owner);
    m_box->setObjectName(u"fitNotice"_s);
    m_box->setAccessibleName(tr("The joint does not fit"));
    auto *column = new QVBoxLayout(m_box);
    setScaledSpacing(*column, 4);
    auto *close = operation_panel::crossOf(tr("Close this message"));
    close->setObjectName(u"closeFitNotice"_s);
    connect(close, &QToolButton::clicked, this, [this] { show({}); });
    column->addWidget(operation_panel::rowOf(operation_panel::headingOf(tr("The joint does not fit")), close));
    column->addLayout(m_card);
    m_more->setWordWrap(true);
    column->addWidget(m_more);
    m_problem->setObjectName(u"fitNoticeProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    column->addWidget(m_problem);
    whenScaled(*m_box, [box = m_box.data()] { box->layout()->setContentsMargins(scaled(8), scaled(4), scaled(8), scaled(4)); });
    m_box->hide();
    int row = 0; // under what LongerParts says of the joints
    while (row < host.properties.count() &&
           !(host.properties.itemAt(row)->widget() && host.properties.itemAt(row)->widget()->objectName() == "SCR-WOOD-03.E5"_L1))
        ++row;
    host.properties.insertWidget(std::min(row + 1, host.properties.count()), m_box);
    host.viewport.addLayer(*this, Rank::ModelTool);
    host.viewport.keep(*this);
    connect(&host.project, &Project::opened, this, [this] {
        m_isOpened = true;
        show({});
    });
    connect(&test, &FitTest::changed, this, &FitNotice::look);
    connect(&test, &FitTest::refused, this, [this](const QString &reason) {
        m_problem->setText(reason);
        turn();
    });
    connect(&host.tools, &ToolRegister::activeChanged, this, [this] {
        if (m_host.tools.active() == "exploded_view"_L1)
            show({}); // the tool shows them all
        turn();
    });
}

FitNotice::~FitNotice() { delete m_box; }

void FitNotice::look() {
    if (!m_test.isCurrent())
        return;
    const auto &found = m_test.places();
    const auto before = std::exchange(m_known, found);
    if (std::exchange(m_isOpened, false) || m_host.tools.active() == "exploded_view"_L1)
        return show({});
    const auto isIn = [](const QList<FitPlace> &places, const FitPlace &place) {
        return std::ranges::any_of(places, [&](const auto &one) { return one.isLike(place); });
    };
    QList<FitPlace> fresh;
    for (const auto &place : found)
        if (!isIn(before, place) || isIn(places(), place))
            fresh << place;
    show(fresh);
}

void FitNotice::show(const QList<FitPlace> &places) {
    if (places == m_marks.places())
        return;
    m_marks.show(places);
    m_problem->clear();
    while (auto *item = m_card->takeAt(0)) {
        item->widget()->hide();
        item->widget()->deleteLater(); // its button may be the one that was pressed
        delete item;
    }
    if (!places.isEmpty()) {
        auto *card = new FitCard(places.first());
        connect(card, &FitCard::fixWanted, &m_test, &FitTest::fix);
        connect(card, &FitCard::showWanted, this, &FitNotice::showWanted);
        m_card->addWidget(card);
        const auto others = places.size() - 1;
        m_more->setText(others == 1 ? tr("1 more place: open Test fit") : tr("%1 more places: open Test fit").arg(others));
        m_more->setVisible(others > 0);
    }
    turn();
}

/** Whether nothing else is going on: no tool, and no sketch or other page over the model. */
bool FitNotice::isFree() const {
    return m_host.tools.active().isEmpty() && std::ranges::none_of(m_host.modes.all(), [](const auto *mode) { return mode->isOpen(); });
}

void FitNotice::turn() {
    if (!m_box)
        return;
    auto colours = m_box->palette();
    colours.setColor(QPalette::WindowText, wrongColour(m_box->palette()));
    m_problem->setPalette(colours);
    m_problem->setVisible(!m_problem->text().isEmpty());
    m_box->setVisible(!places().isEmpty() && isFree());
    m_host.viewport.update();
}

void FitNotice::draw(render::View &view, const ViewColours &colours) {
    if (!places().isEmpty() && isFree())
        m_marks.draw(view, colours, m_host.viewport);
}
