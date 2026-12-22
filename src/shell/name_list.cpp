#include "name_list.h"

#include "popups.h"
#include "screen_part.h"
#include "translations.h"

#include <QEvent>
#include <QLineEdit>
#include <QRegularExpression>
#include <QScrollBar>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>

namespace {

constexpr int MOST_NAMES = 8; ///< How many names the list shows at once.

/** The parameter name that is being typed before the cursor; nothing when there is none to offer. */
std::optional<QString> wordBefore(const QLineEdit &line) {
    static const QRegularExpression last(QStringLiteral("[\\p{L}_][\\p{L}\\p{M}\\p{N}_]*(\\.[\\p{L}\\p{M}\\p{N}_]*)?$"));
    static const QRegularExpression afterNumber(QStringLiteral("[\\d.]\\s*$")); // what follows a number is a unit
    const auto before = line.text().left(line.cursorPosition());
    const auto match = last.match(before);
    if (!match.hasMatch())
        return before.trimmed() == QLatin1StringView("=") ? std::optional(QString()) : std::nullopt;
    if (before.left(match.capturedStart()).contains(afterNumber))
        return {};
    return match.captured();
}

} // namespace

NameList::NameList(QLineEdit &line, std::function<QList<NameShown>()> names, QWidget *parent)
    : QListWidget(parent), m_line(line), m_names(std::move(names)) {
    standOver(*this);
    nameScreenPart(*this, QLatin1StringView("SCR-PARAM-02.E2"), tr("Parameters"));
    showsWordsFrom(*this, WordsFrom::data);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setTextElideMode(Qt::ElideRight);
    setUniformItemSizes(true);
    connect(this, &QListWidget::itemClicked, this, &NameList::insert);
}

void NameList::offer() {
    clear();
    const auto word = wordBefore(m_line);
    int beginning = 0;
    if (word) {
        const auto add = [&](const NameShown &one) {
            const auto value = one.value.result.shown;
            auto *item = new QListWidgetItem(one.name + QStringLiteral("   ") + value, this);
            item->setData(Qt::UserRole, one.name);
            item->setData(Qt::AccessibleTextRole, QString(one.name + QStringLiteral(", ") + value));
        };
        const auto names = m_names();
        for (const auto &one : names)
            if (one.name.startsWith(*word, Qt::CaseInsensitive))
                add(one);
        beginning = count();
        for (const auto &one : names)
            if (!one.name.startsWith(*word, Qt::CaseInsensitive) && one.name.contains(*word, Qt::CaseInsensitive))
                add(one);
    }
    if (!count()) {
        hide();
        return;
    }
    // A name that only has the letters somewhere must be chosen: Enter after a new name shall not put another one there.
    setCurrentRow(beginning ? 0 : -1);
    const int frame = 2 * frameWidth();
    const int bar = count() > MOST_NAMES ? verticalScrollBar()->sizeHint().width() : 0;
    const int widest = std::min(sizeHintForColumn(0) + frame + bar + 4, 2 * m_line.width());
    setFixedSize(std::max(m_line.width(), widest), sizeHintForRow(0) * std::min(count(), MOST_NAMES) + frame);
    showBelow(*this, onScreen(m_line));
    for (QWidget *above = &m_line; above && !above->isWindow(); above = above->parentWidget())
        above->installEventFilter(this); // a second time changes nothing
}

/** Goes along when the line moves, because what it stands in is laid out anew or scrolls. */
void NameList::follow() {
    if (m_line.visibleRegion().isEmpty())
        hide();
    else
        move(pointBelow(*m_line.window(), size(), onScreen(m_line)));
}

bool NameList::eventFilter(QObject *watched, QEvent *event) {
    if (isVisible() && (event->type() == QEvent::Move || event->type() == QEvent::Resize))
        follow();
    return QListWidget::eventFilter(watched, event);
}

/** Puts the chosen name in the place of the word before the cursor. */
void NameList::insert() {
    const auto *item = currentItem();
    const auto word = wordBefore(m_line);
    hide();
    if (!item || !word)
        return;
    const auto name = item->data(Qt::UserRole).toString();
    m_line.setSelection(m_line.cursorPosition() - int(word->size()), int(word->size()));
    m_line.insert(name);
    emit inserted();
}

bool NameList::pressed(int key) {
    if (!isVisible())
        return false;
    const int row = currentRow();
    switch (key) {
    case Qt::Key_Down: setCurrentRow((row + 1) % count()); return true;
    case Qt::Key_Up: setCurrentRow((std::max(row, 0) + count() - 1) % count()); return true;
    case Qt::Key_Tab:
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (!currentItem() || wordBefore(m_line) == currentItem()->data(Qt::UserRole).toString()) { // a whole name needs no second Enter
            hide();
            return false;
        }
        insert();
        return true;
    case Qt::Key_Escape: hide(); return true;
    default: return false;
    }
}
