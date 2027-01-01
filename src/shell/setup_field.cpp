#include "setup_field.h"

#include "cards.h"
#include "interface_scale.h"
#include "theme.h"
#include "translations.h"

#include <QButtonGroup>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

SetupField::SetupField(Kind kind, const QString &field, const QString &label, QWidget *parent) : QWidget(parent), m_field(field), m_label(label), m_words(new QLabel) {
    auto *lines = new QVBoxLayout(this);
    lines->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*lines, 3);
    auto *name = new QLabel(label);
    name->setWordWrap(true);
    if (kind == Typed) {
        auto *row = new QHBoxLayout;
        setScaledSpacing(*row, 8);
        m_row = row;
        m_edit = new QLineEdit;
        m_edit->setObjectName(u"setup-"_s + field);
        m_edit->setAccessibleName(label);
        name->setBuddy(m_edit);
        name->setWordWrap(false);
        whenScaled(*name, [name] { name->setMinimumWidth(scaled(118)); });
        m_other = quietLabel({});
        m_other->setObjectName(u"setupOther-"_s + field);
        showsWordsFrom(*m_other, WordsFrom::core);
        whenScaled(*m_other, [this] { m_other->setMinimumWidth(scaled(96)); });
        row->addWidget(name);
        row->addWidget(m_edit, 1);
        row->addWidget(m_other);
        lines->addLayout(row);
        connect(m_edit, &QLineEdit::textEdited, this, [this] {
            m_problem.clear(); // of what was there before
            showWords();
            emit typing();
        });
        connect(m_edit, &QLineEdit::editingFinished, this, &SetupField::commit);
    } else {
        lines->addWidget(name);
        m_row = new QBoxLayout(kind == ChosenInRow ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
        setScaledSpacing(*m_row, kind == ChosenInRow ? 14 : 4);
        lines->addLayout(m_row);
        m_buttons = new QButtonGroup(this);
        connect(m_buttons, &QButtonGroup::buttonClicked, this, [this](const QAbstractButton *button) { emit changed(m_field, button->property("choice").toString()); });
    }
    m_words->setObjectName(u"setupWords-"_s + field);
    m_words->setWordWrap(true);
    showsWordsFrom(*m_words, WordsFrom::core);
    lines->addWidget(m_words);
}

void SetupField::showChoices(const QJsonArray &choices, const QString &chosen) {
    if (m_buttons->buttons().isEmpty()) {
        for (const auto &one : choices) {
            auto *button = new QRadioButton(coreWords(one["text"_L1].toString()));
            const auto id = one["id"_L1].toString();
            button->setObjectName(u"setup-%1-%2"_s.arg(m_field, id));
            button->setProperty("choice", id);
            button->setAccessibleDescription(m_label);
            showsWordsFrom(*button, WordsFrom::core);
            m_buttons->addButton(button);
            m_row->addWidget(button);
        }
        if (m_row->direction() == QBoxLayout::LeftToRight)
            m_row->addStretch();
    }
    m_buttons->setExclusive(false); // none may be chosen
    for (auto *button : m_buttons->buttons())
        button->setChecked(button->property("choice").toString() == chosen);
    m_buttons->setExclusive(true);
}

void SetupField::show(const QJsonObject &value) {
    const auto text = value["text"_L1].toString();
    if (m_edit) {
        if (!isPending() && !isRefused())
            m_edit->setText(text);
        m_known = text;
        m_other->setText(value["other"_L1].toString());
    } else
        showChoices(value["choices"_L1].toArray(), text);
    m_known = text;
    m_note = value["note"_L1].toString();
    m_measure = value["measure"_L1].toString();
    showWords();
}

void SetupField::refuse(const QString &problem) {
    m_problem = problem;
    if (m_edit && problem.isEmpty())
        m_edit->setText(m_known);
    showWords();
}

void SetupField::setMarked(bool isMarked) {
    m_isMarked = isMarked;
    showWords();
}

bool SetupField::isPending() const { return m_edit && !isRefused() && m_edit->text().trimmed() != m_known; }

void SetupField::commit() {
    if (isPending())
        emit changed(m_field, m_edit->text().trimmed());
}

void SetupField::setUsual(const QString &value) {
    if (m_edit)
        m_edit->setPlaceholderText(value);
}

void SetupField::takeFocus() {
    if (m_edit)
        m_edit->setFocus(Qt::OtherFocusReason);
    else if (const auto buttons = m_buttons->buttons(); !buttons.isEmpty())
        (m_buttons->checkedButton() ? m_buttons->checkedButton() : buttons.first())->setFocus(Qt::OtherFocusReason);
}

/** Why the value was refused, else what to measure while it is missing, else where it is from. */
// trace: DLG-CAM-04.S1, R-CAM-029.C2, R-CAM-029.C5
void SetupField::showWords() {
    const bool isMissing = m_known.isEmpty();
    m_words->setText(isRefused() ? m_problem : isMissing ? (m_isMarked ? m_measure : QString()) : m_note);
    m_words->setVisible(!m_words->text().isEmpty());
    colourWords(*m_words, isRefused() || (isMissing && m_isMarked) ? wrongColour(palette()) : palette().color(QPalette::PlaceholderText));
    if (m_edit)
        m_edit->setAccessibleDescription(m_words->text());
}

namespace setup_parts {

QLabel *lines(const QString &name, const QString &text) {
    auto *label = new QLabel(text);
    label->setObjectName(name);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    return label;
}

void say(QLabel &label, const QString &words) {
    label.setText(words);
    label.setVisible(!words.isEmpty());
}

QPushButton *plainButton(const QString &text, const QString &name) {
    auto *button = new QPushButton(text);
    button->setObjectName(name);
    button->setAutoDefault(false);
    return button;
}

} // namespace setup_parts
