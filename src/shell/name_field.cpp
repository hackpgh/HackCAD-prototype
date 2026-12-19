#include "name_field.h"

#include "interface_scale.h"
#include "project.h"
#include "sketch_command.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAccessibleWidget>
#include <QEvent>
#include <QFocusEvent>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

/** A reason under a field is an alert for screen readers (R-APP-029 C5). */
QAccessibleInterface *alerts(const QString &, QObject *object) {
    if (object && object->isWidgetType() && object->property("alert").toBool())
        return new QAccessibleWidget(static_cast<QWidget *>(object), QAccessible::AlertMessage);
    return nullptr;
}

} // namespace

NameField::NameField(const QString &name, const QRect &row, Keep keep, QWidget *parent)
    : QFrame(parent), m_edit(new QLineEdit(name)), m_reason(new QLabel), m_old(name), m_keep(std::move(keep)) {
    setObjectName(QStringLiteral("nameField"));
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Base);
    m_edit->setObjectName(QStringLiteral("newName"));
    m_edit->setAccessibleName(tr("New name of %1").arg(name));
    m_reason->setObjectName(QStringLiteral("nameReason"));
    build();
    place(row);
    show();
    raise();
    m_edit->selectAll();
    m_edit->setFocus(Qt::OtherFocusReason);
}

NameField::NameField(Keep keep, QWidget *parent) : QFrame(parent), m_edit(new QLineEdit), m_reason(new QLabel), m_keep(std::move(keep)), m_stays(true) {
    setObjectName(QStringLiteral("propertiesNameField"));
    auto *label = new QLabel(tr("&Name"));
    label->setObjectName(QStringLiteral("propertiesNameLabel"));
    label->setBuddy(m_edit);
    m_edit->setObjectName(QStringLiteral("propertiesName"));
    m_edit->setAccessibleName(tr("Name"));
    m_reason->setObjectName(QStringLiteral("propertiesNameReason"));
    build();
    static_cast<QVBoxLayout *>(layout())->insertWidget(0, label);
}

/** What both kinds have: the field, and the reason under it. */
void NameField::build() {
    static const bool installed = [] { // once for the application
        QAccessible::installFactory(alerts);
        return true;
    }();
    Q_UNUSED(installed)
    setFrameShape(QFrame::NoFrame);
    m_reason->setProperty("alert", true);
    m_reason->setWordWrap(true);
    m_reason->setForegroundRole(QPalette::PlaceholderText);
    m_reason->hide();
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(scaled(2));
    layout->addWidget(m_edit);
    layout->addWidget(m_reason);
    m_edit->installEventFilter(this);
    connect(m_edit, &QLineEdit::textEdited, this, [this] { say({}); }); // a new name is checked again on Enter
}

void NameField::place(const QRect &row) {
    const int width = qMax(row.width(), scaled(120));
    m_edit->setFixedHeight(qMax(row.height(), m_edit->minimumSizeHint().height()));
    setGeometry(row.left(), row.top(), width, sizeHint().height());
    adjustSize();
    resize(width, height());
}

void NameField::showName(const QString &name, bool another) {
    const bool typing = !another && m_edit->hasFocus() && m_edit->text() != m_old;
    m_old = name;
    if (another)
        say({});
    if (!typing)
        m_edit->setText(name);
}

QString NameField::reason() const { return m_reason->isVisible() ? m_reason->text() : QString(); }

void NameField::cancel() {
    if (m_stays) {
        m_edit->setText(m_old);
        say({});
        return;
    }
    if (m_closing)
        return;
    m_closing = true;
    hide();
    emit closed();
    deleteLater();
}

/** Takes the name, or shows why not and stays open (R-APP-028 C6); true when it took it, or the name is the old one. */
bool NameField::enter() {
    const auto name = m_edit->text().trimmed();
    if (name.isEmpty()) {
        say(tr("A name can't be empty"));
        return false;
    }
    if (name != m_old)
        if (const auto why = m_keep(name); !why.isEmpty()) {
            say(why);
            return false;
        }
    if (m_stays) {
        m_old = name;
        m_edit->setText(name);
        return true;
    }
    cancel();
    return true;
}

/** The focus left the field: over a row it keeps the old name (R-APP-028 C4); in the panel a changed name is kept, a refused one goes (R-APP-029 C3). */
void NameField::leave() {
    if (!m_stays) {
        cancel();
        return;
    }
    if (m_edit->text() == m_old || enter())
        return;
    const auto why = m_reason->text();
    m_edit->setText(m_old);
    say(why); // the reason stays to say why the name went back
}

/** Shows a reason under the field and makes it heard (R-APP-028 C11); none for an empty one. */
void NameField::say(const QString &why) {
    if (why == reason())
        return;
    m_reason->setText(why);
    m_reason->setAccessibleName(why);
    m_reason->setVisible(!why.isEmpty());
    m_edit->setAccessibleDescription(why);
    if (!m_stays)
        resize(width(), sizeHint().height());
    if (why.isEmpty())
        return;
    QAccessibleAnnouncementEvent event(m_edit, why);
    QAccessible::updateAccessibility(&event);
}

bool NameField::eventFilter(QObject *watched, QEvent *event) {
    if (watched != m_edit)
        return QFrame::eventFilter(watched, event);
    switch (event->type()) {
    case QEvent::ShortcutOverride: // Esc and Enter are the field's, not those of the window (#269)
    case QEvent::KeyPress: {
        auto &key = static_cast<QKeyEvent &>(*event);
        const bool done = key.key() == Qt::Key_Escape || key.key() == Qt::Key_Return || key.key() == Qt::Key_Enter;
        if (!done)
            break;
        key.accept();
        if (event->type() == QEvent::KeyPress) {
            if (key.key() == Qt::Key_Escape)
                cancel();
            else
                enter();
        }
        return true;
    }
    case QEvent::FocusOut: {
        const auto reason = static_cast<QFocusEvent &>(*event).reason();
        if (reason != Qt::ActiveWindowFocusReason && reason != Qt::PopupFocusReason)
            leave();
        break;
    }
    default:
        break;
    }
    return QFrame::eventFilter(watched, event);
}

QString renameIn(Project &project, const QString &id, const QString &name) {
    const auto &parts = project.parts();
    const bool isPart = std::any_of(parts.begin(), parts.end(), [&](const auto &part) { return part.id == id; });
    const QJsonObject args{{isPart ? QStringLiteral("part") : QStringLiteral("feature"), id}, {QStringLiteral("name"), name}};
    if (project.execute(commandText(isPart ? QStringLiteral("rename_part") : QStringLiteral("rename_feature"), args, newId())))
        return {};
    return project.problem();
}
