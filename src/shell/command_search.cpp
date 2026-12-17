#include "command_search.h"

#include "cards.h"
#include "interface_scale.h"
#include "pictures.h"
#include "screen_part.h"
#include "settings_dialog.h"
#include "theme.h"
#include "tool_words.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QKeyEvent>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QScreen>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {

constexpr int WIDTH = 526, AROUND = 10;
constexpr int PADDING = 5, GAP = 8;
constexpr QSize PICTURE(42, 30);

enum Role { Id = Qt::UserRole, Kind, Line, Place, Key, Reason, PictureName };
enum RowKind { HeadingRow = 100, BrowseRow }; ///< After those of SearchEntry.

QFont bold(QFont font) {
    font.setBold(true);
    return font;
}

/** Draws a row: the picture, the name above the line, where it belongs and the key; below, why it cannot be used. */
class RowDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        const QFontMetrics letters(option.font), smaller(smallFont(option.font));
        int height = letters.height();
        if (!index.data(Line).toString().isEmpty())
            height += smaller.height();
        if (!index.data(PictureName).toString().isEmpty())
            height = std::max(height, scaled(PICTURE).height());
        if (!index.data(Reason).toString().isEmpty())
            height += letters.height() + 2;
        return {0, height + 2 * scaled(PADDING)};
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        const auto &palette = option.palette;
        const auto text = [&](const QRect &place, const QFont &font, QPalette::ColorRole colour, const QString &words, int flags = Qt::AlignLeft) {
            painter->setFont(font);
            painter->setPen(palette.color(QPalette::Active, colour));
            painter->drawText(place, flags | Qt::AlignVCenter | Qt::TextSingleLine,
                              QFontMetrics(font).elidedText(words, Qt::ElideRight, place.width()));
        };
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const auto name = index.data(Qt::DisplayRole).toString();
        auto room = option.rect.adjusted(scaled(PADDING), scaled(PADDING), -scaled(PADDING), -scaled(PADDING));
        if (index.data(Kind).toInt() == HeadingRow) {
            if (index.row() > 0)
                painter->fillRect(QRect(option.rect.left(), option.rect.top(), option.rect.width(), scaled(1)), separatorColour(palette));
            text(room, bold(option.font), QPalette::Text, name);
            painter->restore();
            return;
        }
        if (option.state & QStyle::State_Selected) {
            painter->setPen(QPen(palette.color(QPalette::Active, QPalette::Highlight), scaled(2.0)));
            painter->setBrush(Qt::NoBrush);
            painter->drawRoundedRect(QRectF(option.rect).adjusted(scaled(1.0), scaled(1.0), -scaled(1.0), -scaled(1.0)), scaled(3.0), scaled(3.0));
        }
        const QFontMetrics letters(option.font);
        const auto reason = index.data(Reason).toString();
        const bool tool = index.data(Kind).toInt() == SearchEntry::Tool;
        const int indent = tool ? scaled(PICTURE).width() + 2 * scaled(PADDING) + scaled(1) : 0;
        if (!reason.isEmpty()) {
            text(QRect(room.left() + indent, room.bottom() - letters.height() + 1, room.width() - indent, letters.height()), option.font,
                 QPalette::Text, reason);
            room.setBottom(room.bottom() - letters.height() - scaled(2));
        }
        if (const auto picture = index.data(PictureName).toString(); !picture.isEmpty())
            drawPicture(*painter, QRectF(QPointF(room.left(), room.center().y() + 0.5 - scaled(PICTURE).height() / 2.0), scaled(PICTURE)), picture);
        room.setLeft(room.left() + indent);
        if (const auto key = index.data(Key).toString(); !key.isEmpty()) {
            const int width = std::max(letters.horizontalAdvance(key) + scaled(12), scaled(22)), height = std::min(letters.height() + scaled(4), room.height());
            const QRect cap(room.right() - width, room.center().y() - height / 2, width, height);
            painter->setPen(QPen(palette.color(QPalette::Mid), 1));
            painter->setBrush(palette.color(QPalette::Window));
            painter->drawRoundedRect(QRectF(cap).adjusted(0.5, 0.5, -0.5, -0.5), scaled(3.0), scaled(3.0));
            text(cap, option.font, QPalette::Text, key, Qt::AlignHCenter);
            room.setRight(cap.left() - scaled(GAP));
        }
        if (const auto place = index.data(Place).toString(); !place.isEmpty()) {
            const int width = std::min(letters.horizontalAdvance(place) + scaled(2), room.width() / 2);
            text(QRect(room.right() - width, room.top(), width, room.height()), option.font, QPalette::PlaceholderText, place, Qt::AlignRight);
            room.setRight(room.right() - width - scaled(GAP));
        }
        const auto line = index.data(Line).toString();
        const auto smaller = smallFont(option.font);
        if (line.isEmpty()) {
            text(room, tool ? bold(option.font) : option.font, QPalette::Text, name);
        } else {
            const int above = letters.height(), both = above + QFontMetrics(smaller).height();
            const int top = room.top() + (room.height() - both) / 2;
            text(QRect(room.left(), top, room.width(), above), bold(option.font), QPalette::Text, name);
            text(QRect(room.left(), top + above, room.width(), both - above), smaller, QPalette::PlaceholderText, line);
        }
        painter->restore();
    }
};

} // namespace

SearchField::SearchField(QWidget *parent) : QLineEdit(parent) {
    setReadOnly(true);
    setFocusPolicy(Qt::TabFocus); // a click opens the search, and the focus goes back to where it was
    setContextMenuPolicy(Qt::NoContextMenu);
    setCursor(Qt::PointingHandCursor);
    whenScaled(*this, [this] { showWords(); });
}

void SearchField::setWords(const QString &words, const QString &keys, const QString &brief) {
    m_words = {words + QStringLiteral("   ") + keys, words, brief + QStringLiteral("   ") + keys, brief};
    m_keys = keys;
    showWords();
}

void SearchField::setLeastWidth(int width) {
    if (width == m_least)
        return;
    m_least = width;
    updateGeometry();
    showWords();
}

QSize SearchField::minimumSizeHint() const { return {m_least, QLineEdit::minimumSizeHint().height()}; }

void SearchField::paintEvent(QPaintEvent *event) {
    QLineEdit::paintEvent(event);
    if (!isIcon())
        return;
    QPainter painter(this); // a magnifying glass in the middle, in the colour of the words it stands for
    painter.setRenderHint(QPainter::Antialiasing);
    const double size = std::min(width(), height()) * 0.42, line = std::max(1.0, scaled(1.5));
    const QPointF middle = QRectF(rect()).center();
    const double ring = size * 0.36;
    const QPointF glass = middle - QPointF(size * 0.14, size * 0.14);
    painter.setPen(QPen(palette().color(QPalette::PlaceholderText), line, Qt::SolidLine, Qt::RoundCap));
    painter.drawEllipse(glass, ring, ring);
    const double out = ring / std::sqrt(2.0);
    painter.drawLine(glass + QPointF(out, out), middle + QPointF(size / 2, size / 2));
}

void SearchField::resizeEvent(QResizeEvent *event) {
    QLineEdit::resizeEvent(event);
    showWords();
}

void SearchField::showWords() {
    if (m_words.isEmpty())
        return;
    setToolTip(isIcon() ? m_words[1] + QStringLiteral("   ") + m_keys : m_words[1]);
    if (isIcon()) {
        setPlaceholderText({});
        return;
    }
    const int room = width() - scaled(12); // within the border, with the place of the text cursor
    const auto fits = [&](const QString &words) { return interfaceScale() == 1 || fontMetrics().horizontalAdvance(words) <= room; };
    const auto found = std::find_if(m_words.cbegin(), m_words.cend() - 1, fits);
    if (placeholderText() != *found)
        setPlaceholderText(*found);
}

/** Whether a key types a letter. */
static bool types(const QKeyEvent &event) {
    const auto text = event.text();
    return !text.isEmpty() && text.front().isPrint() && !(event.modifiers() & (Qt::ControlModifier | Qt::MetaModifier));
}

bool SearchField::event(QEvent *event) {
    if (event->type() == QEvent::ShortcutOverride && types(*static_cast<QKeyEvent *>(event))) {
        event->accept(); // the letter is for the search and not the key of a tool
        return true;
    }
    return QLineEdit::event(event);
}

void SearchField::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton)
        emit searchWanted({});
}

void SearchField::keyPressEvent(QKeyEvent *event) {
    const bool enter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter || event->key() == Qt::Key_Space;
    if (enter || types(*event))
        emit searchWanted(enter ? QString() : event->text());
    else
        event->ignore();
}

CommandSearch::CommandSearch(Project &project, const ProjectTypes &types, Settings &settings, ToolRegister &tools, QWidget *parent)
    : QFrame(parent, Qt::Popup), m_project(project), m_types(types), m_settings(settings), m_tools(tools), m_field(new QLineEdit),
      m_list(new QListWidget) {
    setObjectName(QStringLiteral("SCR-SHELL-03"));
    setAccessibleName(tr("Command search"));
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, AROUND);
    setScaledSpacing(*layout, 6);
    nameScreenPart(*m_field, QLatin1StringView("SCR-SHELL-03.E1"), tr("Search tools, parts, settings, help"));
    m_field->setPlaceholderText(m_field->accessibleName());
    m_field->installEventFilter(this);
    layout->addWidget(m_field);
    nameScreenPart(*m_list, QLatin1StringView("SCR-SHELL-03.E2"), tr("Results"));
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setFocusPolicy(Qt::NoFocus); // the focus stays in the field, so that typing goes on
    m_list->setMouseTracking(true);
    m_list->setItemDelegate(new RowDelegate(m_list));
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    layout->addWidget(m_list, 1);
    setFocusProxy(m_field);

    connect(m_field, &QLineEdit::textChanged, this, &CommandSearch::showResults);
    connect(m_list, &QListWidget::itemEntered, this, [this](QListWidgetItem *item) {
        if (item->flags() & Qt::ItemIsSelectable)
            m_list->setCurrentItem(item);
    });
    connect(m_list, &QListWidget::itemClicked, this, &CommandSearch::choose);
    connect(m_list, &QListWidget::currentItemChanged, this, &CommandSearch::announce);
}

void CommandSearch::openOver(const QWidget &field, const QString &toolsAt, const QString &text) {
    m_toolsAt = toolsAt;
    const auto &window = *field.window();
    const auto wide = std::max(scaled(WIDTH), fontMetrics().averageCharWidth() * 66); // for large letters
    const int width = std::min(wide, window.width() - 2 * scaled(AROUND));
    const auto middle = field.mapTo(&window, field.rect().center());
    m_top = field.mapTo(&window, QPoint(0, 0)).y() - scaled(AROUND);
    const int left = std::clamp(middle.x() - width / 2, scaled(AROUND), window.width() - scaled(AROUND) - width);
    setFixedWidth(width);
    move(window.mapToGlobal(QPoint(left, m_top)));
    m_entries = allEntries();
    m_field->setText(text);
    m_field->deselect();
    showResults(); // also when the text is as before
    show();
    m_field->setFocus(Qt::PopupFocusReason);
    announce();
}

/** Everything that can be found, the tools of the project first. */
QList<SearchEntry> CommandSearch::allEntries() const {
    QList<SearchEntry> entries;
    for (const auto &craft : m_tools.groups())
        for (const auto &id : craft.tools)
            entries << toolEntry(id);
    QStringList shelves;
    const auto addShelves = [&](const QString &owner, const QList<ProjectTypes::Named> &list, bool here) {
        for (const auto &shelf : list) {
            if (shelves.contains(shelf.id))
                continue;
            shelves << shelf.id;
            SearchEntry entry;
            entry.kind = SearchEntry::Library;
            entry.id = shelf.id;
            entry.name = shelf.name;
            entry.place = owner;
            entry.reason = tr("Nothing is on this shelf yet");
            entry.isHere = here;
            entries << entry;
        }
    };
    const auto used = m_project.usedType(m_types.profiles());
    for (const auto &type : m_types.types())
        addShelves(type.name, type.shelves, type.id == used);
    for (const auto &set : m_types.toolSets())
        addShelves(set.name, set.shelves, m_project.toolSets().contains(set.id));
    if (m_more)
        entries << m_more();
    return entries + SettingsDialog::searchEntries();
}

SearchEntry CommandSearch::toolEntry(const QString &id) const {
    const auto words = wordsOf(id);
    const auto *action = m_tools.action(id);
    SearchEntry entry;
    entry.id = id;
    entry.name = m_tools.name(id);
    entry.line = words.line;
    entry.otherNames = words.otherNames;
    if (action->iconText() != entry.name)
        entry.otherNames << action->iconText();
    entry.key = action->shortcut().toString(QKeySequence::NativeText);
    entry.picture = words.picture;
    entry.reason = !m_tools.isBuilt(id) ? tr("Comes in a later version") : !m_tools.whyNot(id).isEmpty() ? m_tools.whyNot(id) : m_tools.needs(id);

    auto sets = m_project.toolSets();
    if (const auto *type = m_types.type(m_project.usedType(m_types.profiles())))
        sets << type->toolSets;
    entry.isHere = m_tools.tools({}).contains(id)
                   || std::any_of(sets.begin(), sets.end(), [&](const QString &set) { return m_tools.tools(set).contains(id); });
    QStringList places;
    if (!entry.isHere)
        for (const auto &craft : m_tools.groups())
            if (craft.tools.contains(id))
                places << craft.name;
    if (!m_toolsAt.isEmpty())
        places << m_toolsAt;
    entry.place = places.join(QStringLiteral(" · "));
    return entry;
}

/** Lists what has the text of the field, or the recent tools when there is none. */
void CommandSearch::showResults() {
    const auto text = m_field->text().trimmed();
    m_list->clear();
    if (text.isEmpty())
        return showRecent();
    const auto found = search(m_entries, text);
    const QString headings[] = {tr("Tools"), tr("Library"), tr("Settings"), tr("Help")};
    for (qsizetype i = 0; i < found.size(); ++i) {
        if (i == 0 || found[i].kind != found[i - 1].kind)
            addHeading(headings[found[i].kind]);
        addRow(found[i]);
    }
    if (!found.isEmpty())
        return finishRows(tr("%n result(s)", nullptr, int(found.size())));
    const auto nothing = tr("Nothing matches “%1”").arg(text);
    addHeading(nothing);
    auto *browse = new QListWidgetItem(tr("Browse all tools"), m_list);
    browse->setData(Kind, BrowseRow);
    finishRows(nothing);
}

/** Lists the tools that were used last. */
void CommandSearch::showRecent() {
    for (const auto &id : m_settings.recentTools()) {
        if (!m_tools.action(id))
            continue; // a space may have taken it away
        if (m_list->count() == 0)
            addHeading(tr("Recent"));
        addRow(toolEntry(id));
    }
    const int tools = std::max(m_list->count() - 1, 0);
    finishRows(tools == 0 ? tr("Type to search") : tr("%n recent tool(s)", nullptr, tools));
}

/** Lists all tools by craft. */
void CommandSearch::showAllTools() {
    m_field->clear();
    m_list->clear();
    int tools = 0;
    for (const auto &craft : m_tools.groups()) {
        if (!craft.tools.isEmpty())
            addHeading(craft.name);
        for (const auto &id : craft.tools) {
            addRow(toolEntry(id));
            ++tools;
        }
    }
    finishRows(tr("%n tool(s)", nullptr, tools));
}

void CommandSearch::addHeading(const QString &text) {
    auto *item = new QListWidgetItem(text, m_list);
    item->setData(Kind, HeadingRow);
    item->setFlags(Qt::ItemIsEnabled); // which Up and Down pass over
    item->setToolTip(QFontMetrics(bold(font())).horizontalAdvance(text) > width() - 2 * scaled(AROUND) - 2 * scaled(PADDING) ? text : QString());
}

void CommandSearch::addRow(const SearchEntry &entry) {
    auto *item = new QListWidgetItem(entry.name, m_list);
    item->setData(Id, entry.id);
    item->setData(Kind, int(entry.kind));
    item->setData(Line, entry.line);
    item->setData(Place, entry.place);
    item->setData(Key, entry.key);
    item->setData(Reason, entry.reason);
    item->setData(PictureName, entry.picture);
    QStringList words{entry.name, entry.line, entry.place, entry.key, entry.reason};
    words.removeAll(QString());
    item->setData(Qt::AccessibleTextRole, words.join(QStringLiteral(", ")));
    item->setToolTip(entry.line);
}

/** Highlights the first row and makes the popup as high as the rows need, if the window has the room. */
void CommandSearch::finishRows(const QString &announcement) {
    m_summary = announcement;
    int rows = 0;
    for (int i = 0; i < m_list->count(); ++i)
        rows += m_list->sizeHintForRow(i);
    for (int i = 0; i < m_list->count(); ++i)
        if (m_list->item(i)->flags() & Qt::ItemIsSelectable) {
            m_list->setCurrentRow(i);
            break;
        }
    m_list->scrollToTop();
    const int least = 2 * scaled(AROUND) + m_field->sizeHint().height();
    const int room = std::max(window()->parentWidget()->window()->height() - m_top - 3 * scaled(AROUND), least);
    m_list->setVisible(rows > 0);
    setFixedHeight(std::min(least + (rows > 0 ? scaled(6) + rows + scaled(2) : scaled(2)), room));
    announce();
}

/** Goes some results down, or up when the number is less than 0, past the headings and not beyond the ends. */
void CommandSearch::step(int by) {
    int row = m_list->currentRow(), next = row;
    for (int left = std::abs(by); left > 0; --left) {
        do
            next += by > 0 ? 1 : -1;
        while (next >= 0 && next < m_list->count() && !(m_list->item(next)->flags() & Qt::ItemIsSelectable));
        if (next < 0 || next >= m_list->count())
            break;
        row = next;
    }
    if (row < 0)
        return;
    m_list->setCurrentRow(row);
    if (row == 1)
        m_list->scrollToTop(); // with the heading
}

void CommandSearch::choose(QListWidgetItem *item) {
    if (!item || !(item->flags() & Qt::ItemIsSelectable))
        return;
    const auto id = item->data(Id).toString();
    switch (item->data(Kind).toInt()) {
    case BrowseRow: showAllTools(); break;
    case SearchEntry::Tool:
        if (!m_tools.action(id)) {
            if (item->data(Reason).toString().isEmpty()) {
                hide();
                emit moreWanted(id);
            }
        } else if (m_tools.isBuilt(id) && m_tools.held().isEmpty()) { // otherwise the row says why not
            hide();
            emit toolWanted(id);
        }
        break;
    case SearchEntry::Setting:
        if (item->data(Reason).toString().isEmpty()) { // otherwise the row says why it cannot be changed
            hide();
            emit settingWanted(id);
        }
        break;
    default: break;
    }
}

/** Tells screen readers how many results there are and which one is highlighted. */
void CommandSearch::announce() {
    if (!isVisible())
        return;
    const auto *item = m_list->currentItem();
    const auto text = item ? tr("%1. %2").arg(m_summary, item->data(Qt::AccessibleTextRole).isValid()
                                                             ? item->data(Qt::AccessibleTextRole).toString()
                                                             : item->text())
                           : m_summary;
    if (m_field->accessibleDescription() == text)
        return;
    m_field->setAccessibleDescription(text);
    QAccessibleAnnouncementEvent event(m_field, text);
    QAccessible::updateAccessibility(&event);
}

/** The keys that work in the list, though the field has the focus. */
bool CommandSearch::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_field && event->type() == QEvent::KeyPress) {
        switch (static_cast<QKeyEvent *>(event)->key()) {
        case Qt::Key_Down: step(1); return true;
        case Qt::Key_Up: step(-1); return true;
        case Qt::Key_PageDown: step(5); return true;
        case Qt::Key_PageUp: step(-5); return true;
        case Qt::Key_Return:
        case Qt::Key_Enter: choose(m_list->currentItem()); return true;
        case Qt::Key_Escape: hide(); return true;
        case Qt::Key_Tab:
        case Qt::Key_Backtab: return true; // there is nothing else to go to
        default: break;
        }
    }
    return QFrame::eventFilter(watched, event);
}
