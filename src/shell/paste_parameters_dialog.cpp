#include "paste_parameters_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "short_label.h"
#include "sketch_command.h"
#include "steady_scroll_area.h"
#include "theme.h"
#include "translations.h"

#include <QButtonGroup>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QStringList>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

enum Take { MINE, THEIRS, NEW };
constexpr const char *TAKES[] = {"mine", "theirs", "new"};

QString textOf(const QJsonObject &object, const char *member) { return object[QLatin1StringView(member)].toString(); }

/** What pasting with these arguments would do, or in "problem" why it cannot. */
QJsonObject readPaste(const Project &project, const QJsonObject &arguments) {
    QString reason;
    const auto view = project.query(QStringLiteral("parameter_paste"), QJsonDocument(arguments).toJson(QJsonDocument::Compact), &reason);
    return view ? QJsonDocument::fromJson(*view).object() : QJsonObject{{QStringLiteral("problem"), reason}};
}

/** A label with all of a text, in as many lines as it takes. */
QLabel *wrapped(QLabel *label) {
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

} // namespace

PasteParametersDialog::PasteParametersDialog(Project &project, const QString &text, QWidget *parent)
    : QDialog(parent), m_project(project), m_text(text), m_group(new QLineEdit), m_rest(wrapped(new QLabel)), m_problem(wrapped(new QLabel)),
      m_add(new QPushButton(tr("Add"))) {
    setObjectName(QStringLiteral("DLG-PARAM-03"));
    setWindowTitle(tr("Paste a parameter set"));
    const auto set = readPaste(project, {{QStringLiteral("text"), text}});
    const auto name = textOf(set, "name");
    const auto count = set[QLatin1StringView("rows")].toArray().size();
    auto *heading = wrapped(boldLabel(count == 1 ? tr("Add 1 parameter from %1").arg(name) : tr("Add %1 parameters from %2").arg(count).arg(name)));
    nameScreenPart(*heading, QLatin1StringView("DLG-PARAM-03.E1"), heading->text());
    auto *content = makeRows(set);
    makeRoomToHit(*content); // before anything asks how large it is
    auto *scroll = new SteadyScrollArea; // for a long set, or large letters on a small screen
    scroll->setWidget(content);
    scroll->setFocusPolicy(Qt::NoFocus);

    nameScreenPart(*m_group, QLatin1StringView("DLG-PARAM-03.E4"), tr("Group"));
    m_group->setText(name);
    setScaledMaximumWidth(*m_group, 260);
    auto *groupName = new QLabel(tr("Group:"));
    groupName->setBuddy(m_group);
    auto *groupRow = new QHBoxLayout;
    setScaledSpacing(*groupRow, 8);
    groupRow->addWidget(groupName);
    groupRow->addWidget(m_group, 1);
    groupRow->addStretch();
    m_problem->setObjectName(QStringLiteral("pasteProblem"));
    showsWordsFrom(*m_problem, WordsFrom::core);

    auto *buttons = new QWidget;
    nameScreenPart(*buttons, QLatin1StringView("DLG-PARAM-03.E5"), tr("Add or cancel"));
    auto *buttonRow = new QHBoxLayout(buttons);
    buttonRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*buttonRow, 8);
    auto *cancel = new QPushButton(tr("Cancel"));
    cancel->setObjectName(QStringLiteral("cancelPaste"));
    m_add->setObjectName(QStringLiteral("addSet"));
    cancel->setAutoDefault(false);
    m_add->setDefault(true);
    buttonRow->addStretch();
    buttonRow->addWidget(cancel);
    buttonRow->addWidget(m_add);

    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 12);
    layout->addWidget(heading);
    layout->addWidget(scroll, 1);
    layout->addLayout(groupRow);
    layout->addWidget(m_problem);
    layout->addWidget(buttons);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(m_add, &QPushButton::clicked, this, &PasteParametersDialog::paste);
    showRest();

    const auto wanted = [this, scroll, content, layout] {
        const int width = std::min(scaled(600), roomFor(*this).width());
        const int inside = width - scaled(32);
        const int rows = std::max(content->sizeHint().height(), scroll->contentHeight(inside));
        const int around = layout->hasHeightForWidth() ? layout->totalHeightForWidth(width) : layout->totalSizeHint().height();
        return QSize(width, around - scroll->sizeHint().height() + rows + scaled(2));
    };
    makeRoomToHit(*this);
    fitToScreen(*this, wanted());
    fitWhenScaled(*this, wanted);
}

/** The names and values of the set, and below them what comes along with them. */
QWidget *PasteParametersDialog::makeRows(const QJsonObject &set) {
    auto *list = new QFrame;
    list->setFrameShape(QFrame::StyledPanel);
    nameScreenPart(*list, QLatin1StringView("DLG-PARAM-03.E2"), tr("The values of the set"));
    auto *grid = new QGridLayout(list);
    setScaledMargins(*grid, 10);
    whenScaled(*list, [grid] {
        grid->setHorizontalSpacing(scaled(12));
        grid->setVerticalSpacing(scaled(8));
    });
    grid->setColumnStretch(0, 2);
    grid->setColumnStretch(1, 2);
    grid->setColumnStretch(2, 3);
    grid->addWidget(boldLabel(tr("Name")), 0, 0);
    grid->addWidget(boldLabel(tr("Value")), 0, 1);
    int line = 1;
    for (const auto &entry : set[QLatin1StringView("rows")].toArray()) {
        const auto row = entry.toObject();
        const auto state = textOf(row, "state");
        const auto add = [&](const QString &text, int column, bool quiet = false) {
            auto *label = new ShortLabel(ShortLabel::Takes);
            label->showText(text);
            showsWordsFrom(*label, WordsFrom::data);
            if (quiet)
                label->setForegroundRole(QPalette::PlaceholderText);
            grid->addWidget(label, line, column);
        };
        add(textOf(row, "name"), 0);
        add(textOf(row, "shown"), 1);
        if (state == QLatin1StringView("same"))
            add(tr("You already have it"), 2, true);
        if (state == QLatin1StringView("clash")) {
            add(tr("Yours is %1").arg(textOf(row, "mine")), 2, true);
            grid->addWidget(makeClash(row), ++line, 0, 1, 3);
        }
        ++line;
    }
    m_rest->setObjectName(QStringLiteral("alongWithSet"));
    grid->addWidget(m_rest, line, 0, 1, 3);
    grid->setRowStretch(line + 1, 1);
    return list;
}

/** The three ways to settle a name that the project has with another value. */
QWidget *PasteParametersDialog::makeClash(const QJsonObject &row) {
    const auto name = textOf(row, "name");
    auto *part = new QWidget;
    const auto what = tr("%1: yours is %2, the set has %3").arg(name, textOf(row, "mine"), textOf(row, "shown"));
    nameScreenPart(*part, QLatin1StringView("DLG-PARAM-03.E3"), what);
    auto *layout = new QVBoxLayout(part);
    setScaledMargins(*layout, 16, 0, 0, 6);
    setScaledSpacing(*layout, 4);
    Clash clash{name, new QButtonGroup(part), new QLineEdit(textOf(row, "suggestion"))};
    const QString texts[] = {tr("Keep mine"), tr("Use theirs"), tr("Add as a new name")};
    for (const auto take : {MINE, THEIRS, NEW}) {
        auto *button = new QRadioButton(texts[take]);
        button->setAccessibleDescription(what);
        clash.choice->addButton(button, take);
        auto *line = new QHBoxLayout;
        line->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*line, 8);
        line->addWidget(button);
        if (take == NEW)
            line->addWidget(clash.newName, 1);
        line->addStretch();
        layout->addLayout(line);
    }
    clash.choice->button(MINE)->setChecked(true);
    clash.newName->setAccessibleName(tr("New name for %1").arg(name));
    clash.newName->setEnabled(false);
    setScaledMaximumWidth(*clash.newName, 200);
    connect(clash.choice, &QButtonGroup::idToggled, this, [this, field = clash.newName](int take, bool on) {
        if (!on)
            return;
        field->setEnabled(take == NEW);
        showRest();
    });
    connect(clash.newName, &QLineEdit::textChanged, this, &PasteParametersDialog::showRest);
    m_clashes << clash;
    return part;
}

QJsonObject PasteParametersDialog::arguments() const {
    QJsonObject choices;
    for (const auto &clash : m_clashes) {
        const int take = clash.choice->checkedId();
        QJsonObject choice{{QStringLiteral("take"), QLatin1StringView(TAKES[take])}};
        if (take == NEW)
            choice[QStringLiteral("name")] = clash.newName->text().trimmed();
        choices[clash.name] = choice;
    }
    return {{QStringLiteral("text"), m_text}, {QStringLiteral("group"), m_group->text().trimmed()}, {QStringLiteral("choices"), choices}};
}

/** Says what comes along with the set as it is chosen now, and why it cannot be added. */
void PasteParametersDialog::showRest() {
    const auto set = readPaste(m_project, arguments());
    QStringList lines;
    for (const auto &entry : set[QLatin1StringView("added")].toArray()) {
        const auto one = entry.toObject();
        lines << (textOf(one, "kind") == QLatin1StringView("number") ? tr("Needs %1; it will be added as the number %2")
                                                                     : tr("Needs %1; it will be added as %2"))
                     .arg(textOf(one, "name"), textOf(one, "shown"));
    }
    for (const auto &entry : set[QLatin1StringView("writtenOut")].toArray()) {
        const auto one = entry.toObject();
        lines << tr("%1 is not in this project; formulas get its value %2 instead").arg(textOf(one, "name"), textOf(one, "shown"));
    }
    for (const auto &entry : set[QLatin1StringView("used")].toArray())
        lines << tr("Uses the %1 of this project").arg(entry.toString());
    m_rest->setText(lines.join(QLatin1Char('\n')));
    m_rest->setVisible(!lines.isEmpty());
    const auto problem = textOf(set, "problem");
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty());
    m_add->setEnabled(problem.isEmpty());
    m_add->setToolTip(problem);
    m_add->setAccessibleDescription(problem);
}

void PasteParametersDialog::paste() {
    if (m_project.execute(commandText(QStringLiteral("paste_parameters"), arguments(), {})))
        return accept();
    m_problem->setText(m_project.problem());
    m_problem->show();
}

bool pasteParameters(Project &project, const QString &text, QString *problem, QWidget *parent) {
    const auto set = readPaste(project, {{QStringLiteral("text"), text}});
    *problem = set.contains(QLatin1StringView("rows")) ? QString() : textOf(set, "problem");
    return problem->isEmpty() && PasteParametersDialog(project, text, parent).exec() == QDialog::Accepted;
}
