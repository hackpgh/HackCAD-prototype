#include "text_fields.h"

#include "font_letters.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "settings.h"
#include "theme.h"

#include <QComboBox>
#include <QFormLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr int MOST_CHARACTERS = 200; ///< The core takes no more.

QJsonObject outlinesOf(const Project &project, const QJsonObject &args) {
    return QJsonDocument::fromJson(project.query(u"text_outlines"_s, QJsonDocument(args).toJson(QJsonDocument::Compact)).value_or(QByteArray())).object();
}

} // namespace

TextFields::TextFields(Project &project, Settings &settings, LostFont lost, QObject *parent)
    : QObject(parent), m_project(project), m_settings(settings), m_lost(lost), m_words(new QLineEdit), m_font(new QComboBox), m_note(new QLabel) {
    m_words->setPlaceholderText(tr("Type your text"));
    m_words->setAccessibleName(tr("Text"));
    m_words->setMaxLength(MOST_CHARACTERS);
    m_words->installEventFilter(this);
    m_font->setAccessibleName(tr("Font"));
    m_font->setToolTip(tr("%1 comes with HackCAD and looks the same on every computer").arg(font_letters::builtIn()));
    m_font->installEventFilter(this);
    m_note->setWordWrap(true);
    connect(m_words, &QLineEdit::textChanged, this, [this] {
        if (!m_filling)
            changed();
    });
    connect(m_font, &QComboBox::currentTextChanged, this, [this](const QString &font) {
        if (m_filling)
            return;
        if (font_letters::isInstalled(font))
            m_settings.setArtFont(font); // SCR-SKETCH-05.E2: it remembers the last one
        changed();
    });
}

void TextFields::addTo(QFormLayout &form, const QString &wordsName) {
    m_form = &form;
    const auto add = [&](const QString &name, QWidget *field) {
        auto *label = new QLabel(name);
        label->setBuddy(field);
        auto *row = rowOf(field);
        form.addRow(label, row);
        return row;
    };
    m_wordsRow = add(wordsName.isEmpty() ? tr("Text") : wordsName, m_words);
    m_fontRow = add(tr("Font"), m_font);
    form.addRow(m_note);
}

void TextFields::show(bool shown) {
    m_shown = shown;
    m_form->setRowVisible(m_wordsRow, shown);
    m_form->setRowVisible(m_fontRow, shown);
    m_form->setRowVisible(m_note, shown && !m_note->text().isEmpty());
}

void TextFields::reset() { load({}, {}); }

void TextFields::load(const QString &words, const QString &font) {
    m_filling = true;
    if (!m_isFilled) { // the fonts of a computer are many: they are read when a panel needs them first
        font_letters::fill(*m_font);
        m_isFilled = true;
    }
    m_keptWords = words;
    m_keptFont = font;
    m_words->setText(words);
    const auto last = m_settings.artFont();
    font_letters::choose(*m_font, !font.isEmpty() ? font : font_letters::isInstalled(last) && !last.isEmpty() ? last : font_letters::builtIn());
    m_filling = false;
    renew();
}

void TextFields::changed() {
    renew();
    emit edited();
}

/** The font whose characters are used: the built-in one for a font that is not here, once the words are others. */
QString TextFields::usedFont() const {
    const auto font = m_font->currentText();
    const bool isReplaced = m_lost == LostFont::Replaces && !font_letters::isInstalled(font) && (font != m_keptFont || m_words->text() != m_keptWords);
    return isReplaced ? font_letters::builtIn() : font;
}

// trace: R-SKT-042.C5, C8
void TextFields::renew() {
    const auto font = m_font->currentText(), words = m_words->text();
    const auto letters = font_letters::lettersOf(usedFont(), words);
    m_hasLetters = letters.has_value();
    m_letters = letters.value_or(QJsonArray());
    QString note;
    if (!font_letters::isInstalled(font)) {
        note = m_lost == LostFont::Refuses ? tr("This computer doesn't have %1. Pick another font to change the words.").arg(font)
             : words == m_keptWords        ? tr("This computer doesn't have %1. If you change the words, %2 is used instead.").arg(font, font_letters::builtIn())
                                           : tr("This computer doesn't have %1. %2 is used instead.").arg(font, font_letters::builtIn());
    } else if (!words.isEmpty()) {
        QJsonObject asked{{u"words"_s, words}, {u"font"_s, font}};
        if (m_hasLetters)
            asked.insert("letters"_L1, m_letters);
        QStringList missing;
        for (const auto &character : outlinesOf(m_project, asked)["missing"_L1].toArray())
            missing << character.toString();
        const bool isBuiltIn = font == font_letters::builtIn();
        if (missing.size() == 1)
            note = isBuiltIn ? tr("%1 isn't in this font; it is left out").arg(missing.first())
                             : tr("%1 isn't in this font; shown in the built-in font").arg(missing.first());
        else if (!missing.isEmpty())
            note = isBuiltIn ? tr("%1 aren't in this font; they are left out").arg(missing.join(u' '))
                             : tr("%1 aren't in this font; shown in the built-in font").arg(missing.join(u' '));
    }
    m_note->setText(note);
    m_note->setStyleSheet(u"color: %1"_s.arg(checkColour(m_words->palette()).name()));
    if (m_form)
        m_form->setRowVisible(m_note, m_shown && !note.isEmpty());
}

QString TextFields::note() const { return m_note->text(); }

QString TextFields::problem() const {
    if (m_words->text().trimmed().isEmpty())
        return tr("Type the text first.");
    if (m_lost == LostFont::Refuses && !font_letters::isInstalled(m_font->currentText()) && m_words->text() != m_keptWords)
        return m_note->text();
    return {};
}

void TextFields::addArguments(QJsonObject &args) const {
    args.insert("words"_L1, m_words->text());
    args.insert("font"_L1, usedFont());
    if (m_hasLetters)
        args.insert("letters"_L1, m_letters);
}

QJsonArray TextFields::outlines(const QString &align) const {
    QJsonObject args{{u"align"_s, align}};
    addArguments(args);
    return m_words->text().isEmpty() ? QJsonArray() : outlinesOf(m_project, args)["outlines"_L1].toArray();
}

bool TextFields::eventFilter(QObject *watched, QEvent *event) {
    if (!isEnter(watched, event))
        return QObject::eventFilter(watched, event);
    emit entered();
    return true;
}
