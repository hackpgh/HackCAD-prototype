#include "tool_card.h"

#include "interface_scale.h"
#include "pictures.h"
#include "theme.h"
#include "tool_button.h"
#include "tool_words.h"

#include <QAction>
#include <QApplication>
#include <QKeySequence>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QScreen>
#include <QVBoxLayout>

#include <algorithm>

namespace {

/** The picture of the card, drawn at its size for the pixels of the screen. */
class CardPicture : public QWidget {
public:
    explicit CardPicture(QWidget *parent) : QWidget(parent) {}
    void show(const QString &picture, const QString &name) {
        m_picture = picture;
        m_name = name;
        setFixedSize(scaled(ToolCard::PICTURE));
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        drawToolPicture(painter, QRectF(rect()), m_picture, m_name);
    }

private:
    QString m_picture, m_name;
};

} // namespace

ToolCard::ToolCard(QWidget *parent)
    : QFrame(parent, Qt::ToolTip | Qt::FramelessWindowHint), m_picture(new CardPicture(this)), m_name(new QLabel), m_brief(new QLabel),
      m_key(new QLabel), m_why(new QLabel) {
    setObjectName(QStringLiteral("toolCard"));
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Window);
    setAutoFillBackground(true);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 8, 8, 8, 8);
    setScaledSpacing(*layout, 2);
    layout->addWidget(m_picture, 0, Qt::AlignHCenter);
    auto bold = m_name->font();
    bold.setBold(true);
    m_name->setFont(bold);
    for (auto *label : {m_name, m_brief, m_key, m_why}) {
        label->setAlignment(Qt::AlignHCenter);
        layout->addWidget(label);
    }
    for (auto *label : {m_key, m_why}) {
        label->setFont(smallFont(label->font()));
        label->setForegroundRole(QPalette::PlaceholderText);
    }
    m_why->setWordWrap(true);
    hide();
}

void ToolCard::showFor(const ToolButton &button) {
    const auto *action = button.defaultAction();
    if (!action)
        return;
    const auto id = action->objectName().mid(int(qstrlen("tool-")));
    const auto words = wordsOf(id);
    const auto key = action->shortcut().toString(QKeySequence::NativeText);
    setProperty("tool", id);
    setProperty("picture", words.picture);
    setProperty("brief", words.brief);
    setProperty("key", key);
    static_cast<CardPicture *>(m_picture)->show(words.picture, action->iconText());
    m_name->setText(action->iconText());
    m_brief->setText(words.brief);
    m_key->setText(key.isEmpty() ? QString() : tr("Key %1").arg(key));
    m_key->setVisible(!key.isEmpty());
    // The tooltip of a tool says why it cannot be used, or what it needs; of one that can it is its name.
    const auto why = action->toolTip();
    m_why->setText(why);
    m_why->setVisible(!why.isEmpty() && why != action->iconText());
    m_why->setMaximumWidth(std::max(scaled(PICTURE.width() + 40), m_brief->sizeHint().width()));
    adjustSize();

    auto at = button.mapToGlobal(QPoint(0, button.height() + scaled(2)));
    if (const auto *screen = button.screen()) {
        const auto room = screen->availableGeometry();
        at.setX(std::clamp(at.x(), room.left(), std::max(room.left(), room.right() - width())));
        if (at.y() + height() > room.bottom())
            at.setY(button.mapToGlobal(QPoint()).y() - height() - scaled(2));
    }
    move(at);
    show();
    raise();
}
