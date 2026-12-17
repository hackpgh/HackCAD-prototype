#include "picture_offer.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "settings.h"
#include "tool_bar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStringList>

#include <algorithm>

PictureOffer::PictureOffer(Settings &settings, ToolBar &bar, QWidget *parent) : QFrame(parent), m_settings(settings), m_bar(bar) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-05.E6"), tr("Offer to hide the pictures"));
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::AlternateBase);
    setAutoFillBackground(true);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 8, 3, 8, 3);
    setScaledSpacing(*layout, 8);
    layout->addWidget(new QLabel(tr("You know these tools now. Hide the pictures to see more of your model?")));
    auto *hide = new QPushButton(tr("Hide pictures"));
    hide->setObjectName(QStringLiteral("hidePictures"));
    auto *keep = new QPushButton(tr("Keep them"));
    keep->setObjectName(QStringLiteral("keepPictures"));
    layout->addWidget(hide);
    layout->addWidget(keep);
    layout->addStretch();
    connect(hide, &QPushButton::clicked, this, [this] { answer(true); });
    connect(keep, &QPushButton::clicked, this, [this] { answer(false); });
    connect(&settings, &Settings::toolUsesChanged, this, &PictureOffer::check);
    connect(&settings, &Settings::picturesChanged, this, &PictureOffer::check);
    connect(&bar, &ToolBar::toolsShown, this, &PictureOffer::check);
    setVisible(false);
}

/**
 * Shows the offer when it is due, FL-SHELL-06 N1 to N5; once shown it stays until it is answered, or the member chose. Where the
 * row has no picture card to show (a low window shows the names; a narrow one may have every tool in its menu), it waits until
 * there is one again.
 */
void PictureOffer::check() {
    const auto tools = m_bar.hasCards() ? m_bar.shownTools() : QStringList();
    if (m_settings.picturesOffered() || m_settings.hasPictureChoice() || !m_settings.showsPictures() || tools.isEmpty()) {
        setVisible(false);
        return;
    }
    if (isHidden() && std::all_of(tools.begin(), tools.end(), [this](const QString &tool) { return m_settings.toolUses(tool) >= USES; }))
        setVisible(true);
}

void PictureOffer::answer(bool hide) {
    m_settings.setPicturesOffered();
    if (hide)
        m_settings.setShowsPictures(false);
    setVisible(false);
}
