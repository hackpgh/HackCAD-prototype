#include "preset_row.h"

#include "board_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

PresetRow::PresetRow(Project &project, QLatin1StringView clause, QLatin1StringView noteClause)
    : m_project(project), m_list(new QComboBox), m_words(new WrappedLabel), m_noteText(new WrappedLabel), m_act(new QPushButton), m_note(new QFrame),
      m_reader(project, u"presets"_s, [this](const QJsonObject &answer) { take(answer); }) {
    auto *column = operation_panel::panelLayout(*this);
    auto *row = new QHBoxLayout;
    auto *name = new QLabel(tr("Preset"));
    name->setBuddy(m_list);
    nameScreenPart(*m_list, clause, tr("Preset"));
    showsWordsFrom(*m_list, WordsFrom::data);
    m_list->setPlaceholderText(tr("Choose a preset"));
    m_list->setToolTip(tr("Makes all connections of a usual circuit in one step"));
    operation_panel::mayBeNarrow(*m_list);
    row->addWidget(name);
    row->addWidget(m_list, 1);
    column->addLayout(row);
    m_words->setObjectName(u"presetWords"_s);
    showsWordsFrom(*m_words, WordsFrom::core); // which parts are missing
    m_words->showText({});
    column->addWidget(m_words);
    m_act->setObjectName(u"presetAct"_s);
    m_act->hide();
    column->addWidget(m_act);

    nameScreenPart(*m_note, noteClause, tr("Added"));
    m_note->setFrameShape(QFrame::StyledPanel);
    auto *note = new QVBoxLayout(m_note);
    setScaledMargins(*note, 8);
    setScaledSpacing(*note, 6);
    showsWordsFrom(*m_noteText, WordsFrom::core);
    m_noteText->setObjectName(u"presetNote"_s);
    note->addWidget(m_noteText);
    auto *undo = new QPushButton(tr("Undo"));
    undo->setObjectName(u"presetUndo"_s);
    note->addWidget(undo, 0, Qt::AlignLeft);
    m_note->hide();
    column->addWidget(m_note);

    connect(m_list, &QComboBox::activated, this, [this] {
        m_chosen = m_list->currentData().toString();
        m_waits = false;
        use();
    });
    connect(m_act, &QPushButton::clicked, this, [this] {
        if (const auto missing = chosen()[u"missing"].toArray(); !missing.isEmpty())
            emit libraryWanted(missing.first()[u"library"].toString());
        else
            apply();
    });
    connect(undo, &QPushButton::clicked, this, [this] {
        tellNote({});
        m_project.undo();
    });
}

PresetRow::~PresetRow() = default;

void PresetRow::read(const QString &controller) { m_reader.read({{u"controller"_s, controller}}); }

void PresetRow::clear() {
    m_reader.cancel();
    m_chosen.clear();
    m_waits = false;
    tellNote({});
    showChoice();
}

void PresetRow::tellNote(const QString &text) {
    m_noteText->showText(text);
    m_note->setVisible(!text.isEmpty());
}

QJsonObject PresetRow::chosen() const {
    const auto all = m_presets[u"presets"].toArray();
    for (const auto &one : all)
        if (one[u"id"].toString() == m_chosen)
            return one.toObject();
    return {};
}

void PresetRow::take(const QJsonObject &answer) {
    m_presets = answer;
    m_list->clear();
    const auto all = answer[u"presets"].toArray();
    for (const auto &one : all) {
        m_list->addItem(one[u"name"].toString(), one[u"id"].toString());
        m_list->setItemData(m_list->count() - 1, one[u"about"].toString(), Qt::ToolTipRole);
    }
    showChoice();
}

// trace: R-ELEC-032.C5, SCR-ELEC-06.S2
void PresetRow::showChoice() {
    m_list->setCurrentIndex(m_list->findData(m_chosen));
    const auto preset = chosen();
    const bool fits = preset[u"fits"].toBool();
    const auto missing = preset[u"missing"].toArray();
    QString words;
    if (preset.isEmpty())
        m_waits = false;
    else if (!fits)
        words = tr("This preset is for: %1. Place one of them first.").arg(preset[u"controllers"].toString());
    else if (!missing.isEmpty())
        words = preset[u"problem"].toString();
    else if (m_waits)
        words = tr("All parts of the preset are there now.");
    m_words->showText(words);
    m_act->setVisible(!words.isEmpty() && fits);
    m_act->setText(missing.isEmpty() ? tr("Connect them") : tr("Add from library"));
    colourWords(*m_words, m_waits && fits && missing.isEmpty() ? rightColour(palette()) : palette().color(QPalette::WindowText));
}

/** Makes the connections, or says what is in the way. */
void PresetRow::use() {
    const auto preset = chosen();
    if (preset[u"fits"].toBool() && preset[u"missing"].toArray().isEmpty()) {
        apply();
        return;
    }
    m_waits = true;
    showChoice();
}

// trace: R-ELEC-032.C4
void PresetRow::apply() {
    const auto preset = std::exchange(m_chosen, {});
    m_waits = false;
    const auto controller = m_presets[u"controller"].toString();
    if (m_project.execute(commandText(u"apply_preset"_s, {{u"preset"_s, preset}, {u"controller"_s, controller}}, newId()))) {
        showChoice();
        return;
    }
    const auto problem = board_words::withoutCode(m_project.problem());
    showChoice();
    m_words->showText(problem);
}
