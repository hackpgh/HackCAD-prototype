#include "turning_panel.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_turning.h"
#include "theme.h"
#include "translations.h"
#include "value_field.h"

#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

TurningPanel::TurningPanel(Project &project, SketchTurning &turning, QWidget *parent)
    : QWidget(parent), m_turning(turning), m_square(new ValueField(project, u"length"_s)), m_problem(new QLabel), m_revolve(new QPushButton(tr("Revolve leg"))) {
    nameScreenPart(*this, QLatin1StringView("SCR-WOOD-06"), tr("Turning profile"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    auto *title = new QLabel(tr("Turning profile"));
    auto bold = title->font();
    bold.setBold(true);
    title->setFont(bold);
    title->setObjectName(u"turningTitle"_s);
    layout->addWidget(title);

    auto *keep = new QWidget;
    nameScreenPart(*keep, QLatin1StringView("SCR-WOOD-06.E4"), tr("Keep square above"));
    auto *fields = new QGridLayout(keep);
    fields->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*fields, 4);
    fields->setColumnStretch(1, 1);
    auto *label = new QLabel(tr("Keep square above"));
    label->setBuddy(m_square->line());
    fields->addWidget(label, 0, 0);
    m_square->setObjectName(u"turningSquare"_s);
    m_square->setLabel(tr("keep square above"));
    m_square->setToolTip(tr("How far from the top the blank keeps its square section, for aprons and joints"));
    m_square->setMayBeEmpty(true);
    fields->addWidget(m_square, 0, 1);
    auto *hint = new QLabel(tr("empty means round all over"));
    hint->setObjectName(u"turningHint"_s);
    hint->setWordWrap(true);
    hint->setForegroundRole(QPalette::PlaceholderText);
    fields->addWidget(hint, 1, 0, 1, 2);
    layout->addWidget(keep);

    m_problem->setObjectName(u"turningProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    layout->addWidget(m_problem);
    m_revolve->setObjectName(u"turningRevolve"_s);
    auto *finish = new QWidget;
    nameScreenPart(*finish, QLatin1StringView("SCR-WOOD-06.E5"), tr("Revolve leg"));
    auto *row = new QVBoxLayout(finish);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(m_revolve);
    layout->addWidget(finish);

    connect(m_square, &ValueField::formulaChanged, this, &TurningPanel::change);
    connect(m_revolve, &QPushButton::clicked, this, &TurningPanel::revolve);
    connect(&turning, &SketchTurning::changed, this, &TurningPanel::show);
    show();
}

void TurningPanel::show() {
    setVisible(m_turning.isOpen());
    if (!m_turning.isOpen())
        return;
    if (!m_square->isEdited() && m_square->formula() != m_turning.square())
        m_square->setFormula(m_turning.square());
    const auto problem = m_turning.isEmpty() ? QString() : m_turning.problems().join(u'\n'); // nothing is wrong before it has begun
    QPalette red = palette();
    red.setColor(QPalette::WindowText, wrongColour(palette()));
    m_problem->setPalette(red);
    m_problem->setText(problem);
    m_problem->setHidden(problem.isEmpty());
    m_revolve->setEnabled(m_turning.isReady());
    m_revolve->setToolTip(m_turning.isTurned() ? tr("The leg follows the profile already. This goes back to the model")
                                               : tr("Turns the blank to this profile and goes back to the model"));
}

// trace: R-WOOD-013.C5
void TurningPanel::change(const QString &formula) {
    if (const auto why = m_turning.setSquare(formula, m_square->create()); !why.isEmpty())
        m_square->refuse(why);
}

// trace: R-WOOD-013.C4, C6
void TurningPanel::revolve() {
    if (!m_square->enter())
        return; // the field says why
    if (const auto why = m_turning.revolve(); !why.isEmpty()) {
        m_problem->setText(why);
        m_problem->show();
        return;
    }
    emit done();
}
