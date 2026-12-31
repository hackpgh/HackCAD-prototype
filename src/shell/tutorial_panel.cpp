#include "tutorial_panel.h"

#include "cards.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollBar>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

/** A column without margins of its own, for a part of the panel. */
QVBoxLayout *columnOf(QWidget &part) {
    auto *column = new QVBoxLayout(&part);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 4);
    return column;
}

/** An empty text that is as high as its words need. */
WrappedLabel *wrapped(QLatin1StringView name) {
    auto *label = new WrappedLabel;
    label->setObjectName(name);
    label->keepAllLines();
    return label;
}

WrappedLabel *bold(WrappedLabel *label, int larger) {
    makeBold(*label, larger);
    return label;
}

WrappedLabel *quiet(WrappedLabel *label, bool smaller) {
    makeQuiet(*label, smaller);
    return label;
}

/** The words of the panel: as high as they need where there is room, else at least the first lines of them with a scroll bar. */
class WordsArea : public SteadyScrollArea {
public:
    WordsArea() { setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum); }

    void mayBeLower(bool may) {
        m_mayBeLower = may;
        updateGeometry();
    }
    QSize sizeHint() const override { return {widget()->sizeHint().width(), contentHeight(width())}; }
    QSize minimumSizeHint() const override {
        const int all = contentHeight(width());
        return {widget()->minimumSizeHint().width(), m_mayBeLower ? std::min(all, 2 * fontMetrics().lineSpacing()) : all};
    }

protected:
    bool event(QEvent *event) override {
        if (event->type() == QEvent::LayoutRequest)
            updateGeometry(); // the words are others, or need other lines
        return SteadyScrollArea::event(event);
    }

private:
    bool m_mayBeLower = false;
};

} // namespace

TutorialPanel::TutorialPanel(QWidget *parent)
    : QFrame(parent), m_stepPart(new QWidget), m_stepButtons(new QWidget), m_endPart(new QWidget), m_offPart(new QWidget), m_head(new QWidget), m_text(new QWidget),
      m_count(new QLabel), m_left(quietLabel({}, true)), m_name(bold(wrapped("tutorialName"_L1), 0)),
      m_before(quiet(wrapped("tutorialBefore"_L1), true)), m_step(bold(wrapped("tutorialStep"_L1), 1)),
      m_why(quiet(wrapped("tutorialWhy"_L1), false)), m_actions(wrapped("tutorialAction"_L1)), m_offText(wrapped("tutorialOffText"_L1)),
      m_problem(wrapped("tutorialProblem"_L1)), m_made(bold(wrapped("tutorialMade"_L1), 1)),
      m_progress(new QProgressBar), m_export(new QPushButton(tr("Export"))), m_show(new QPushButton(tr("Show me"))),
      m_back(new QPushButton(tr("Back"))), m_on(new QPushButton), m_leave(new QPushButton(tr("Leave tutorial"))),
      m_another(new QPushButton(tr("Try another"))) {
    setObjectName(u"tutorialPanel"_s);
    setAccessibleName(tr("Tutorial"));
    setFrameShape(QFrame::StyledPanel);
    auto *all = new QVBoxLayout(this);
    setScaledMargins(*all, 8, 6, 8, 6);
    setScaledSpacing(*all, 6);

    // The name and how far one is (E1)
    nameScreenPart(*m_head, "SCR-HELP-04.E1"_L1, tr("Tutorial and progress"));
    auto *head = columnOf(*m_head);
    head->addWidget(m_name);
    auto *numbers = new QHBoxLayout;
    m_count->setObjectName(u"tutorialCount"_s);
    m_left->setObjectName(u"tutorialLeft"_s);
    numbers->addWidget(m_count);
    numbers->addStretch();
    numbers->addWidget(m_left);
    head->addLayout(numbers);
    m_progress->setObjectName(u"tutorialProgress"_s);
    m_progress->setAccessibleName(tr("Steps done"));
    m_progress->setTextVisible(false);
    whenScaled(*m_progress, [this] { m_progress->setFixedHeight(scaled(6)); });
    head->addWidget(m_progress);
    auto *top = new QVBoxLayout; // over the view the name stands beside the words, which leaves the view its height
    setScaledSpacing(*top, 6);
    top->addWidget(m_head, 0, Qt::AlignTop);
    all->addLayout(top);

    // The words, above the buttons, which are always in sight
    auto *words = new QWidget;
    auto *lines = columnOf(*words);
    auto *scroll = new WordsArea;
    scroll->setObjectName(u"tutorialWords"_s);
    scroll->setAccessibleName(tr("Step"));
    m_words = scroll;
    top->addWidget(m_words);
    lines->addWidget(m_stepPart);
    lines->addWidget(m_made);

    // The step (E2)
    auto *step = columnOf(*m_stepPart);
    nameScreenPart(*m_text, "SCR-HELP-04.E2"_L1, tr("Step"));
    auto *text = columnOf(*m_text);
    text->addWidget(m_before);
    text->addWidget(m_step);
    text->addWidget(m_actions);
    text->addWidget(m_why);
    step->addWidget(m_text);
    auto *off = columnOf(*m_offPart);
    m_offPart->setObjectName(u"tutorialOff"_s);
    off->addWidget(m_offText, 1);
    auto *undo = new QPushButton(tr("Undo to the last step"));
    undo->setObjectName(u"tutorialUndo"_s);
    off->addWidget(undo);
    step->addWidget(m_offPart);
    step->addWidget(m_problem);
    showsWordsFrom(*m_problem, WordsFrom::core);
    scroll->setWidget(words);

    m_export->setObjectName(u"tutorialExport"_s);
    auto *stepButtons = columnOf(*m_stepButtons);
    stepButtons->addWidget(m_export);
    auto *ways = new QHBoxLayout;
    nameScreenPart(*m_show, "SCR-HELP-04.E3"_L1, tr("Show me"));
    m_show->setToolTip(tr("Shows where to click and what to type. It does not do the step."));
    m_back->setObjectName(u"tutorialBack"_s);
    m_back->setToolTip(tr("Looks at the step before. Nothing is undone."));
    m_on->setObjectName(u"tutorialOn"_s);
    auto *turns = new QWidget;
    nameScreenPart(*turns, "SCR-HELP-04.E4"_L1, tr("Back and Skip step"));
    auto *turn = new QHBoxLayout(turns);
    turn->setContentsMargins(0, 0, 0, 0);
    turn->addWidget(m_back);
    turn->addWidget(m_on);
    ways->addWidget(m_show);
    ways->addStretch();
    ways->addWidget(turns);
    stepButtons->addLayout(ways);
    auto *bottom = new QVBoxLayout;
    setScaledSpacing(*bottom, 6);
    bottom->addWidget(m_stepButtons);

    // The end (S3)
    auto *end = columnOf(*m_endPart);
    m_endPart->setObjectName(u"tutorialEnd"_s);
    auto *again = new QPushButton(tr("Export it"));
    again->setObjectName(u"tutorialExportIt"_s);
    auto *own = new QPushButton(tr("Start your own"));
    own->setObjectName(u"tutorialOwn"_s);
    m_another->setObjectName(u"tutorialAnother"_s);
    m_another->setMenu(new QMenu(m_another));
    for (auto *button : {again, own, m_another})
        end->addWidget(button);
    bottom->addWidget(m_endPart);

    nameScreenPart(*m_leave, "SCR-HELP-04.E5"_L1, tr("Leave tutorial"));
    bottom->addWidget(m_leave, 0, Qt::AlignLeft);
    all->addLayout(bottom);
    m_rows = {top, bottom, stepButtons, end, off};
    for (auto *button : findChildren<QPushButton *>())
        button->setAutoDefault(false);

    connect(m_export, &QPushButton::clicked, this, &TutorialPanel::exportWanted);
    connect(again, &QPushButton::clicked, this, &TutorialPanel::exportWanted);
    connect(undo, &QPushButton::clicked, this, &TutorialPanel::undoWanted);
    connect(m_show, &QPushButton::clicked, this, &TutorialPanel::showMeWanted);
    connect(m_back, &QPushButton::clicked, this, &TutorialPanel::backWanted);
    connect(m_on, &QPushButton::clicked, this, &TutorialPanel::onWanted);
    connect(m_leave, &QPushButton::clicked, this, &TutorialPanel::leaveWanted);
    connect(own, &QPushButton::clicked, this, &TutorialPanel::ownWanted);
    m_endPart->hide();
    m_made->hide();
    write();
}

void TutorialPanel::setFlat(bool flat) {
    if (flat == m_isFlat)
        return;
    m_isFlat = flat;
    for (auto *row : m_rows)
        row->setDirection(flat ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    m_rows.first()->setStretch(0, flat ? 1 : 0);
    m_rows.first()->setStretch(1, flat ? 3 : 0);
    static_cast<WordsArea *>(m_words)->mayBeLower(flat);
    if (m_endPart->isHidden())
        write();
}

void TutorialPanel::showStep(const TutorialPage &page) {
    if (!m_endPart->isHidden()) {
        m_endPart->hide();
        m_made->hide();
        m_stepPart->show();
        m_stepButtons->show();
        m_count->show();
        m_left->show();
        m_leave->setText(tr("Leave tutorial"));
    } else if (page == m_page) {
        return;
    }
    m_page = page;
    write();
    // Where the words are scrolled, those that are new are in sight
    m_words->verticalScrollBar()->setValue(0);
    if (m_page.isOff)
        QTimer::singleShot(0, this, [this] { m_words->ensureWidgetVisible(m_offPart, 0, 0); });
}

void TutorialPanel::write() {
    const auto count = tr("%1 of %2").arg(m_page.number).arg(m_page.steps);
    m_name->showText(m_page.name);
    m_name->setVisible(!m_isFlat); // in one line with the count, which leaves more of the view
    m_count->setText(m_isFlat ? m_page.name + u" · "_s + count : count);
    m_left->setText(tr("%n min left", nullptr, m_page.minutes));
    m_progress->setRange(0, m_page.steps);
    m_progress->setValue(m_page.done);
    m_before->showText(m_page.isBack ? tr("✓ Done") : m_isFlat || m_page.before.isEmpty() ? QString() : u"✓ "_s + m_page.before);
    colourWords(*m_before, rightColour(palette()));
    m_step->showText(m_page.text);
    m_why->showText(tr("Why: %1").arg(m_page.why));
    m_actions->showText((m_page.isBack || m_page.actions.isEmpty() ? QString() : u"→ "_s) + m_page.actions.join(QChar(QChar::LineSeparator)));
    m_offPart->setVisible(m_page.isOff);
    m_offText->showText(tr("That's fine. To carry on: %1").arg(m_page.text));
    m_export->setVisible(m_page.exports && !m_page.isBack);
    m_show->setEnabled(!m_page.isBack);
    m_back->setEnabled(m_page.number > 1);
    m_on->setText(m_page.isBack ? tr("Next") : tr("Skip step"));
    m_on->setToolTip(m_page.isBack ? tr("Goes on to the next step.") : tr("Does this step for you, with the sizes of the tutorial."));
    showProblem({});
}

void TutorialPanel::showEnd(const QString &made, const QList<std::pair<QString, QString>> &others) {
    m_stepPart->hide();
    m_stepButtons->hide();
    m_count->hide();
    m_left->hide();
    m_name->show();
    m_progress->setValue(m_progress->maximum());
    m_made->showText(u"✓ "_s + made);
    m_leave->setText(tr("Close"));
    auto *menu = m_another->menu();
    menu->clear();
    for (const auto &[id, name] : others)
        menu->addAction(name, this, [this, id] { emit anotherWanted(id); })->setObjectName(u"tutorial-"_s + id);
    m_another->setVisible(!others.isEmpty());
    m_endPart->show();
    QAccessibleAnnouncementEvent event(this, made);
    QAccessible::updateAccessibility(&event);
}

void TutorialPanel::showProblem(const QString &problem) {
    m_problem->showText(problem);
    colourWords(*m_problem, wrongColour(palette()));
}

void TutorialPanel::announce() {
    QAccessibleAnnouncementEvent event(this, tr("Step %1 of %2. %3. %4").arg(m_page.number).arg(m_page.steps).arg(m_page.text, m_page.actions.value(0)));
    QAccessible::updateAccessibility(&event);
}
