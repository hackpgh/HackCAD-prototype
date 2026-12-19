#include "name_field.h"

#include "interface_scale.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>

#include <utility>

NameField::NameField(const QString &name, const QRect &row, Keep keep, QWidget *parent)
    : QFrame(parent), m_edit(new QLineEdit(name)), m_reason(new QLabel), m_old(name), m_keep(std::move(keep)) {
    setObjectName(QStringLiteral("nameField"));
    setFrameShape(QFrame::NoFrame);
    setAutoFillBackground(true);
    setBackgroundRole(QPalette::Base);
    m_edit->setObjectName(QStringLiteral("newName"));
    m_edit->setAccessibleName(tr("New name of %1").arg(name));
    m_reason->setObjectName(QStringLiteral("nameReason"));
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
    place(row);
    show();
    raise();
    m_edit->selectAll();
    m_edit->setFocus(Qt::OtherFocusReason);
}

void NameField::place(const QRect &row) {
    const int width = qMax(row.width(), scaled(120));
    m_edit->setFixedHeight(qMax(row.height(), m_edit->minimumSizeHint().height()));
    setGeometry(row.left(), row.top(), width, sizeHint().height());
    adjustSize();
    resize(width, height());
}

QString NameField::reason() const { return m_reason->isVisible() ? m_reason->text() : QString(); }

void NameField::cancel() {
    if (m_closing)
        return;
    m_closing = true;
    hide();
    emit closed();
    deleteLater();
}

/** Takes the name, or shows why not and stays open (C6). */
void NameField::enter() {
    const auto name = m_edit->text().trimmed();
    if (name.isEmpty()) {
        say(tr("A name can't be empty"));
        return;
    }
    if (name != m_old)
        if (const auto why = m_keep(name); !why.isEmpty()) {
            say(why);
            return;
        }
    cancel();
}

/** Shows a reason under the field and makes it heard (C11); none for an empty one. */
void NameField::say(const QString &why) {
    if (why == reason())
        return;
    m_reason->setText(why);
    m_reason->setVisible(!why.isEmpty());
    m_edit->setAccessibleDescription(why);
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
            cancel(); // a click elsewhere keeps the old name (C4)
        break;
    }
    default:
        break;
    }
    return QFrame::eventFilter(watched, event);
}
