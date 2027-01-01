#include "linked_banner.h"

#include "cards.h"
#include "interface_scale.h"
#include "link_texts.h"
#include "rebuild_state.h"
#include "screen_part.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QBoxLayout>
#include <QDateTime>
#include <QEvent>
#include <QLabel>
#include <QPushButton>

using namespace Qt::StringLiterals;

// trace: SCR-ELEC-04.E2, E5, A1, R-ELEC-021.C8
LinkedBanner::LinkedBanner(QWidget *parent) : QFrame(parent), m_sign(new QLabel), m_words(new WrappedLabel), m_more(new WrappedLabel) {
    nameScreenPart(*this, "SCR-ELEC-04.E2"_L1, tr("A board from KiCad"));
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    whenScaled(*m_sign, [this] { drawSign(); });
    m_words->setObjectName(u"linkedWords"_s);
    makeBold(*m_words, 0);
    m_more->setObjectName(u"linkedMore"_s);
    showsWordsFrom(*m_more, WordsFrom::core);
    auto *texts = new QVBoxLayout;
    setScaledSpacing(*texts, 2);
    texts->addWidget(m_words);
    texts->addWidget(m_more);
    auto *row = new QHBoxLayout(this);
    setScaledMargins(*row, 8, 4, 8, 4);
    setScaledSpacing(*row, 8);
    row->addWidget(m_sign);
    row->addLayout(texts, 1);
    const auto button = [this, row](const QString &name, const QString &words, auto wanted) {
        auto *made = new QPushButton(words);
        made->setObjectName(name);
        made->setAutoDefault(false);
        row->addWidget(made);
        connect(made, &QPushButton::clicked, this, [this, wanted] { emit(this->*wanted)(QString(m_layout)); });
        return made;
    };
    m_changes = button(u"linkedChanges"_s, tr("Show changes"), &LinkedBanner::changesWanted);
    m_locate = button(u"linkedLocate"_s, tr("Locate file"), &LinkedBanner::locateWanted);
    m_retry = button(u"linkedRetry"_s, tr("Try again"), &LinkedBanner::retryWanted);
    button(u"linkedDismiss"_s, tr("Dismiss"), &LinkedBanner::dismissed);
    hide();
}

void LinkedBanner::drawSign() {
    const auto kind = m_isTrouble ? StepMark::Kind::Failed : StepMark::Kind::Check;
    m_sign->setPixmap(markIcon(kind).pixmap(scaled(QSize(18, 18)), m_sign->devicePixelRatioF()));
}

void LinkedBanner::changeEvent(QEvent *event) {
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        QMetaObject::invokeMethod(this, &LinkedBanner::drawSign, Qt::QueuedConnection); // a label keeps its picture
}

QString LinkedBanner::said() const { return isHidden() ? QString() : m_words->text(); }

void LinkedBanner::tell(const LinkedBoard *board, const QString &lost) {
    using Notice = LinkedBoard::Notice;
    if (!board || board->notice == Notice::None) {
        m_layout.clear();
        hide();
        return;
    }
    const auto before = said() + m_more->text();
    const bool isReloaded = board->notice == Notice::Reloaded;
    m_layout = board->layout;
    m_isTrouble = !isReloaded;
    m_words->showText(isReloaded ? link_texts::reloadText(*board) : link_texts::troubleText(*board, QDateTime::currentDateTime()));
    m_more->showText(isReloaded ? lost : QString());
    m_changes->setVisible(isReloaded && !board->changes.isEmpty());
    m_locate->setVisible(board->notice == Notice::Missing);
    m_retry->setVisible(board->notice == Notice::Unreadable || board->notice == Notice::Away);
    m_retry->setText(board->notice == Notice::Away ? tr("Reload") : tr("Try again"));
    drawSign();
    const auto said = m_more->text().isEmpty() ? m_words->text() : m_words->text() + u' ' + m_more->text();
    setAccessibleDescription(said);
    show();
    if (m_words->text() + m_more->text() != before) {
        QAccessibleAnnouncementEvent event(this, said);
        QAccessible::updateAccessibility(&event);
    }
}
