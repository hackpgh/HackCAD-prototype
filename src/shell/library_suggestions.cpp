#include "library_suggestions.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "translations.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <memory>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr int PART = Qt::UserRole, NUMBER = Qt::UserRole + 1;

} // namespace

LibrarySuggestions::LibrarySuggestions(QWidget *parent)
    : QWidget(parent), m_list(new QListWidget), m_text(new QPlainTextEdit), m_reply(new QLineEdit), m_takeOver(new QPushButton(tr("Take over"))),
      m_close(new QPushButton(tr("Close with reply"))) {
    nameScreenPart(*this, QLatin1StringView("DLG-LIB-04.E5"), tr("Suggestions to your parts"));
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    auto *heading = new QLabel(tr("Suggestions to your parts"));
    auto bold = heading->font();
    bold.setBold(true);
    heading->setFont(bold);
    layout->addWidget(heading);
    auto *columns = new QHBoxLayout;
    m_list->setObjectName(u"suggestionList"_s);
    m_list->setAccessibleName(tr("Suggestions to your parts"));
    showsWordsFrom(*m_list, WordsFrom::data);
    setScaledFixedWidth(*m_list, 220); // as wide as the list of parts waiting above it
    connect(m_list, &QListWidget::currentRowChanged, this, &LibrarySuggestions::showChosen);
    columns->addWidget(m_list);
    auto *right = new QVBoxLayout;
    m_text->setObjectName(u"suggestionText"_s);
    m_text->setAccessibleName(tr("Suggestion"));
    m_text->setReadOnly(true); // what another member wrote, as plain text; a box that scrolls keeps the dialog's size
    setScaledMinimumSize(*m_text, {160, 60});
    showsWordsFrom(*m_text, WordsFrom::data);
    right->addWidget(m_text, 1);
    auto *row = new QHBoxLayout;
    m_takeOver->setObjectName(u"suggestionTakeOver"_s);
    connect(m_takeOver, &QPushButton::clicked, this, [this] {
        if (const auto *suggestion = chosen())
            emit changeWanted({{u"do"_s, u"takeOver"_s}, {u"id"_s, suggestion->part}, {u"number"_s, suggestion->number}});
    });
    row->addWidget(m_takeOver);
    row->addStretch(1);
    m_reply->setObjectName(u"suggestionReply"_s);
    m_reply->setAccessibleName(tr("Reply"));
    m_reply->setPlaceholderText(tr("Your answer to the member"));
    showsWordsFrom(*m_reply, WordsFrom::data);
    setScaledMinimumWidth(*m_reply, 160);
    connect(m_reply, &QLineEdit::textChanged, this, &LibrarySuggestions::showChosen);
    row->addWidget(m_reply);
    m_close->setObjectName(u"suggestionClose"_s);
    connect(m_close, &QPushButton::clicked, this, [this] {
        if (const auto *suggestion = chosen())
            emit changeWanted({{u"do"_s, u"closeSuggestion"_s},
                               {u"id"_s, suggestion->part},
                               {u"number"_s, suggestion->number},
                               {u"reply"_s, m_reply->text().trimmed()}});
        m_reply->clear();
    });
    row->addWidget(m_close);
    right->addLayout(row);
    columns->addLayout(right, 1);
    layout->addLayout(columns);
    showChosen();
}

void LibrarySuggestions::showSuggestions(const std::shared_ptr<const LibraryParts> &parts) {
    m_parts = parts;
    const auto *before = m_list->currentItem();
    const auto kept = before ? std::pair(before->data(PART).toString(), before->data(NUMBER).toString()) : std::pair<QString, QString>();
    {
        const QSignalBlocker quiet(m_list);
        m_list->clear();
        for (const auto &suggestion : m_parts ? m_parts->space().suggestions : QList<LibraryParts::Suggestion>()) {
            const auto *part = m_parts->part(suggestion.part);
            const auto name = part ? part->name : suggestion.part;
            auto *entry = new QListWidgetItem(tr("%1 · %2 · %3").arg(name, suggestion.author, suggestion.date), m_list);
            entry->setData(PART, suggestion.part);
            entry->setData(NUMBER, suggestion.number);
            entry->setData(Qt::AccessibleTextRole, suggestion.copy ? tr("%1, from %2 on %3, with a changed copy").arg(name, suggestion.author, suggestion.date)
                                                                   : tr("%1, from %2 on %3").arg(name, suggestion.author, suggestion.date));
            if (std::pair(suggestion.part, suggestion.number) == kept)
                m_list->setCurrentItem(entry);
        }
        if (!m_list->currentItem() && m_list->count() > 0)
            m_list->setCurrentRow(0);
    }
    showChosen();
}

int LibrarySuggestions::count() const { return m_list->count(); }

const LibraryParts::Suggestion *LibrarySuggestions::chosen() const {
    const auto *entry = m_list->currentItem();
    if (!entry || !m_parts)
        return nullptr;
    for (const auto &suggestion : m_parts->space().suggestions)
        if (suggestion.part == entry->data(PART).toString() && suggestion.number == entry->data(NUMBER).toString())
            return &suggestion;
    return nullptr;
}

void LibrarySuggestions::showChosen() {
    const auto *suggestion = chosen();
    m_text->setPlainText(suggestion ? suggestion->text : QString());
    m_takeOver->setEnabled(suggestion && suggestion->copy);
    m_takeOver->setToolTip(!suggestion || suggestion->copy ? tr("Opens the changed copy as a project, to edit it and publish it again")
                                                           : tr("This suggestion came without a changed copy"));
    m_close->setEnabled(suggestion && !m_reply->text().trimmed().isEmpty());
    m_close->setToolTip(m_close->isEnabled() ? tr("Answers the suggestion and closes it; the part stays as it is") : tr("Write a reply first"));
}
