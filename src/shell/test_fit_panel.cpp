#include "test_fit_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QEvent>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

namespace {

QWidget *line() {
    auto *rule = new QFrame;
    rule->setFrameShape(QFrame::HLine);
    return rule;
}

} // namespace

TestFitPanel::TestFitPanel(QWidget *parent)
    : QWidget(parent), m_headline(new QLabel), m_placesHeading(operation_panel::headingOf(tr("Places"))), m_problem(new QLabel), 
      m_places(new QVBoxLayout), m_build(new QWidget), m_controls(new ExplodeControls(ExplodeControls::Place::testFit)) {
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget; // they scroll when the window is low
    auto *column = new QVBoxLayout(fields);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 8);
    m_headline->setWordWrap(true);
    nameScreenPart(*m_headline, "SCR-WOOD-04.E1"_L1, tr("Result of the test fit"));
    column->addWidget(m_headline);

    auto *places = new QWidget;
    nameScreenPart(*places, "SCR-WOOD-04.E2"_L1, tr("Places to look at"));
    auto *placeColumn = new QVBoxLayout(places);
    placeColumn->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*placeColumn, 6);
    placeColumn->addWidget(m_placesHeading);
    placeColumn->addLayout(m_places);
    setScaledSpacing(*m_places, 6);
    m_problem->setObjectName(u"testFitProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    placeColumn->addWidget(m_problem);
    m_problem->hide();
    column->addWidget(places);

    auto *build = new QVBoxLayout(m_build);
    build->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*build, 6);
    build->addWidget(line());
    build->addWidget(m_controls);
    column->addWidget(m_build);
    column->addStretch(1);
    operation_panel::addScrolled(*layout, fields);

    m_print = new QPushButton(tr("Print order"));
    nameScreenPart(*m_print, "SCR-WOOD-04.E5"_L1, tr("Print order"));
    connect(m_print, &QPushButton::clicked, this, &TestFitPanel::printWanted);
    layout->addWidget(m_print);

    showFound({});
}

QString TestFitPanel::headline() const { return m_headline->text(); }

void TestFitPanel::showFound(const Found &found) {
    const bool same = found.places == m_found.places && m_cards.size() == found.places.size();
    m_found = found;
    const auto count = found.places.size();
    m_headline->setText(found.joints == 0 && found.isCurrent && !found.hasFailed && count == 0 ? tr("Join two parts to test the fit")
                        : !found.isCurrent                                                     ? tr("Testing the fit …")
                        : found.hasFailed                                                      ? tr("The fit could not be tested")
                        : count == 0                                                           ? tr("✓ All joints fit")
                        : count == 1                                                           ? tr("⚠ 1 place to look at")
                                                                                               : tr("⚠ %1 places to look at").arg(count));
    colourHeadline();
    const bool hasOrder = found.joints > 0 || !found.isCurrent;
    m_build->setVisible(hasOrder);
    m_print->setEnabled(hasOrder);
    m_print->setToolTip(hasOrder ? tr("Opens the plans with the exploded sheet, which numbers the parts in this order") : tr("Join two parts first"));
    m_placesHeading->setVisible(count > 0);
    if (same)
        return;
    for (auto *card : std::as_const(m_cards)) {
        card->hide();
        card->deleteLater(); // it may be the one whose button was pressed
    }
    m_cards.clear();
    for (const auto &place : found.places) {
        auto *card = new FitCard(place);
        connect(card, &FitCard::fixWanted, this, &TestFitPanel::fixWanted);
        connect(card, &FitCard::showWanted, this, &TestFitPanel::showWanted);
        m_places->addWidget(card);
        m_cards << card;
    }
}

void TestFitPanel::colourHeadline() {
    auto colours = palette();
    const bool fits = m_found.isCurrent && !m_found.hasFailed && m_found.joints > 0 && m_found.places.isEmpty();
    if (fits)
        colours.setColor(QPalette::WindowText, rightColour(palette()));
    else if (m_found.isCurrent && (m_found.hasFailed || !m_found.places.isEmpty()))
        colours.setColor(QPalette::WindowText, checkColour(palette()));
    m_headline->setPalette(colours);
}

void TestFitPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        colourHeadline();
}

void TestFitPanel::showProblem(const QString &reason) {
    auto colours = palette();
    colours.setColor(QPalette::WindowText, wrongColour(palette()));
    m_problem->setPalette(colours);
    m_problem->setText(reason);
    m_problem->setVisible(!reason.isEmpty());
}
