#include "library_space.h"

#include "flow_layout.h"
#include "interface_scale.h"
#include "screen_part.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

// Tool buttons: they are as wide as their text, where push buttons ask for a width of their own that leaves no room for three chips
// and the badge on a narrow rail at a large scale.
QToolButton *chip(const QString &text, const QString &name) {
    auto *button = new QToolButton;
    button->setText(text);
    button->setObjectName(name);
    button->setCheckable(true);
    button->setChecked(true);
    button->setAutoRaise(true);
    return button;
}

} // namespace

LibrarySpace::LibrarySpace(QWidget *parent)
    : QWidget(parent), m_mine(chip(tr("My library"), QStringLiteral("originMember"))), m_space(chip(tr("Space"), QStringLiteral("originSpace"))),
      m_builtIn(chip(tr("Built-in"), QStringLiteral("originBuiltIn"))), m_review(new QToolButton), m_offline(new QWidget), m_sent(new QLabel) {
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);

    auto *chips = new QWidget;
    nameScreenPart(*chips, QLatin1StringView("SCR-LIB-01.E8"), tr("Libraries shown"));
    auto *row = new FlowLayout(chips); // a second line rather than a wider rail at a large scale
    setScaledMargins(*row, 0);
    setScaledSpacing(*row, 4);
    m_mine->setToolTip(tr("Show the parts of your own library"));
    m_space->setToolTip(tr("Show the parts of the space library, which everyone in the space shares"));
    m_builtIn->setToolTip(tr("Show the parts that come with HackCAD"));
    for (auto *button : {m_mine, m_space, m_builtIn})
        connect(button, &QToolButton::toggled, this, &LibrarySpace::originsChanged);
    row->addWidget(m_mine);
    row->addWidget(m_space);
    // I1: the way to the parts waiting for the admin and to the suggestions for their owner, while there are any.
    nameScreenPart(*m_review, QLatin1StringView("DLG-LIB-04.I1"), tr("Review the parts sent to the space library"));
    m_review->hide();
    connect(m_review, &QToolButton::clicked, this, &LibrarySpace::reviewWanted);
    row->addWidget(m_review);
    row->addWidget(m_builtIn);
    layout->addWidget(chips);

    // S4: the space folder cannot be reached.
    m_offline->setObjectName(QStringLiteral("spaceOffline"));
    auto *offline = new QHBoxLayout(m_offline);
    setScaledMargins(*offline, 0);
    auto *line = new QLabel(tr("Space library offline · parts already used in projects still work"));
    line->setWordWrap(true);
    line->setForegroundRole(QPalette::PlaceholderText);
    offline->addWidget(line, 1);
    auto *retry = new QPushButton(tr("Retry"));
    retry->setToolTip(tr("Read the space folder again"));
    connect(retry, &QPushButton::clicked, this, &LibrarySpace::retryWanted);
    offline->addWidget(retry, 0, Qt::AlignTop);
    m_offline->hide();
    layout->addWidget(m_offline);

    // S5: the member's own parts that wait for approval or came back.
    m_sent->setObjectName(QStringLiteral("spaceSent"));
    m_sent->setWordWrap(true);
    m_sent->setTextFormat(Qt::PlainText);
    m_sent->hide();
    layout->addWidget(m_sent);
}

void LibrarySpace::showSpace(const LibraryParts::Space &space, const QString &who) {
    m_space->setEnabled(space.state != QLatin1String("none"));
    m_space->setToolTip(space.state == QLatin1String("none") ? tr("No space folder is chosen: Settings > Files")
                                                             : tr("Show the parts of the space library, which everyone in the space shares"));
    m_offline->setVisible(space.state == QLatin1String("offline"));

    int waiting = 0;
    QStringList sent;
    for (const auto &request : space.requests) {
        if (request.state == QLatin1String("waiting"))
            ++waiting;
        if (request.owner == who)
            sent << (request.state == QLatin1String("returned") ? tr("%1: returned · %2").arg(request.name, request.reason)
                                                                 : tr("%1: Waiting for approval").arg(request.name));
    }
    // The admin's parts waiting, and for the owner of parts the open suggestions to them (R-LIB-010 C3).
    const int forAdmin = space.admin ? waiting : 0, suggested = int(space.suggestions.size());
    m_review->setVisible(space.state == QLatin1String("reached") && forAdmin + suggested > 0);
    m_review->setText(QString::number(forAdmin + suggested));
    QStringList says;
    if (forAdmin > 0)
        says << (waiting == 1 ? tr("1 part waits for your approval") : tr("%n parts wait for your approval", nullptr, waiting));
    if (suggested > 0)
        says << (suggested == 1 ? tr("1 suggestion to your parts") : tr("%n suggestions to your parts", nullptr, suggested));
    m_review->setToolTip(says.join(u'\n'));
    m_sent->setVisible(!sent.isEmpty());
    m_sent->setText(sent.join(u'\n'));
}

bool LibrarySpace::shows(const QString &origin) const {
    if (origin == QLatin1String("member"))
        return m_mine->isChecked();
    if (origin == QLatin1String("space"))
        return m_space->isChecked();
    return origin != QLatin1String("builtIn") || m_builtIn->isChecked();
}

QString LibrarySpace::who() {
    const auto user = qEnvironmentVariable("USER");
    return user.isEmpty() ? qEnvironmentVariable("USERNAME") : user;
}
