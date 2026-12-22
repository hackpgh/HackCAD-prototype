#include "report_dialog.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "translations.h"

#include <QAccessible>
#include <QClipboard>
#include <QDesktopServices>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int COUNT_FROM = 200; // E1: the counter shows from here

} // namespace

ReportDialog::ReportDialog(TesterReports &reports, QWidget *parent)
    : QDialog(parent), m_reports(reports), m_title(new QLineEdit), m_count(new QLabel), m_notes(new QPlainTextEdit),
      m_preview(new QTextEdit), m_message(new QWidget), m_messageText(new QLabel), m_send(new QPushButton(tr("Send report"))),
      m_cancel(new QPushButton(tr("Cancel"))) {
    setObjectName(QStringLiteral("DLG-HELP-01"));
    setWindowTitle(tr("Report a problem"));
    setModal(false); // the model can be turned meanwhile (A-UI-1 K2)

    const auto heading = [](const QString &text, QWidget *buddy) {
        auto *label = new QLabel(text);
        label->setBuddy(buddy);
        return label;
    };
    nameScreenPart(*m_title, QLatin1StringView("DLG-HELP-01.E1"), tr("Title"));
    m_title->setMaxLength(static_cast<int>(report::maxTitle));
    m_count->setObjectName(QStringLiteral("reportTitleCount"));
    m_count->setForegroundRole(QPalette::PlaceholderText);
    nameScreenPart(*m_notes, QLatin1StringView("DLG-HELP-01.E2"), tr("What happened?"));
    m_notes->setPlaceholderText(tr("What did you do, what did you expect, what happened instead?"));
    m_notes->setTabChangesFocus(true);
    nameScreenPart(*m_preview, QLatin1StringView("DLG-HELP-01.E3"), tr("This will be posted"));
    showsWordsFrom(*m_preview, WordsFrom::data);
    m_preview->setReadOnly(true);
    m_preview->setAcceptRichText(false);
    m_preview->setTabChangesFocus(true);
    nameScreenPart(*m_send, QLatin1StringView("DLG-HELP-01.E4"), tr("Send report"));
    m_send->setDefault(true);
    nameScreenPart(*m_cancel, QLatin1StringView("DLG-HELP-01.E5"), tr("Cancel"));
    m_cancel->setAutoDefault(false);

    m_message->setObjectName(QStringLiteral("reportMessage"));
    m_messageText->setObjectName(QStringLiteral("reportMessageText"));
    m_messageText->setWordWrap(true);
    m_messageText->setTextFormat(Qt::PlainText); // a repository name may look like HTML
    auto *message = new QHBoxLayout(m_message);
    message->setContentsMargins(0, 0, 0, 0);
    message->addWidget(m_messageText, 1);
    m_message->hide();

    auto *titleRow = new QHBoxLayout;
    titleRow->addWidget(heading(tr("&Title"), m_title));
    titleRow->addStretch();
    titleRow->addWidget(m_count);
    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(m_cancel);
    buttons->addWidget(m_send);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 10);
    layout->addLayout(titleRow);
    layout->addWidget(m_title);
    layout->addWidget(heading(tr("&What happened?"), m_notes));
    layout->addWidget(m_notes);
    layout->addWidget(heading(tr("This will be &posted"), m_preview));
    layout->addWidget(m_preview, 1);
    layout->addWidget(m_message);
    layout->addLayout(buttons);
    whenScaled(*this, [this] {
        const auto room = roomFor(*this);
        m_title->setMinimumWidth(std::min(m_title->fontMetrics().averageCharWidth() * 66, room.width() - scaled(32))); // a title reads on one line
    });
    const auto wanted = [this] {
        fitHeights();
        return naturalSize(*this);
    };
    makeRoomToHit(*this);
    fitToScreen(*this, wanted());
    fitWhenScaled(*this, wanted);

    connect(m_title, &QLineEdit::textEdited, this, &ReportDialog::typed);
    connect(m_notes, &QPlainTextEdit::textChanged, this, [this] {
        if (m_notes->toPlainText() != m_reports.notes())
            typed();
    });
    connect(m_send, &QPushButton::clicked, this, [this] {
        showSending(true);
        m_reports.send();
    });
    connect(m_cancel, &QPushButton::clicked, this, [this] {
        if (m_reports.isSending())
            m_reports.cancel(); // S1: Cancel stops the sending, and the form is back
        else
            reject();
    });
    connect(&m_reports, &TesterReports::sent, this, &ReportDialog::showResult);
    connect(&m_reports.settings(), &Settings::reportRepositoryChanged, this, &ReportDialog::showPreview);
    showDraft();
}

/** Shows as many lines of the notes and of the preview as the screen has room for, also with a message; both can be scrolled. */
void ReportDialog::fitHeights() {
    const int line = m_preview->fontMetrics().lineSpacing(), noteLine = m_notes->fontMetrics().lineSpacing();
    m_notes->setFixedHeight(noteLine * 4 + scaled(14));
    m_preview->setMinimumHeight(line * 14);
    layout()->invalidate();
    int over = layout()->totalMinimumSize().height() - roomFor(*this).height();
    if (m_message->isHidden())
        over += m_send->sizeHint().height() + layout()->spacing();
    const int lines = std::clamp((m_preview->minimumHeight() - over) / line, 2, 14);
    over -= m_preview->minimumHeight() - line * lines;
    m_preview->setMinimumHeight(line * lines);
    if (over > 0)
        m_notes->setFixedHeight(std::max(noteLine * 2 + scaled(14), m_notes->height() - over));
    layout()->activate(); // so that the window's least height is not that of before
}

void ReportDialog::showDraft() {
    if (m_title->text() != m_reports.title())
        m_title->setText(m_reports.title());
    if (m_notes->toPlainText() != m_reports.notes())
        m_notes->setPlainText(m_reports.notes());
    showSending(m_reports.isSending());
    showPreview();
}

void ReportDialog::reject() {
    m_reports.cancel();
    QDialog::reject();
}

/** Keeps what was typed and shows the report again (I2). */
void ReportDialog::typed() {
    m_reports.setDraft(m_title->text(), m_notes->toPlainText());
    if (!m_reports.isSending())
        m_message->hide();
    showPreview();
}

void ReportDialog::showPreview() {
    const auto length = m_title->text().size();
    m_count->setText(tr("%1 of %2").arg(length).arg(report::maxTitle));
    m_count->setVisible(length >= COUNT_FROM);

    const auto built = m_reports.build();
    m_preview->clear();
    m_send->setEnabled(built.report && !m_reports.isSending());
    if (!built.report) {
        m_preview->setPlaceholderText(QString::fromStdString(built.refusal));
        return;
    }
    // Plain text only, whatever the tester typed; the title in bold as on GitHub.
    const auto all = m_reports.preview();
    const auto title = QString::fromStdString(built.report->title);
    QTextCursor cursor(m_preview->document());
    QTextCharFormat bold;
    bold.setFontWeight(QFont::Bold);
    cursor.insertText(title, bold);
    cursor.insertText(all.mid(title.size()), QTextCharFormat());
    m_preview->moveCursor(QTextCursor::Start);
}

/** S1: the fields are locked while the report is on its way. */
void ReportDialog::showSending(bool sending) {
    m_title->setReadOnly(sending);
    m_notes->setReadOnly(sending);
    m_send->setEnabled(!sending && m_reports.build().report);
    if (sending)
        showMessage(tr("Sending…"), {});
    else if (m_messageText->text() == tr("Sending…"))
        m_message->hide();
}

void ReportDialog::showResult(const SendResult &result) {
    showSending(false);
    const auto copy = [this] {
        auto *button = messageButton(tr("Copy report"), "reportCopy");
        connect(button, &QPushButton::clicked, this, &ReportDialog::copyReport);
        return button;
    };
    const auto again = [this] {
        auto *button = messageButton(tr("Try again"), "reportAgain");
        connect(button, &QPushButton::clicked, m_send, &QPushButton::click);
        return button;
    };
    const auto settings = [this](const QString &text, const char *name) {
        auto *button = messageButton(text, name);
        connect(button, &QPushButton::clicked, this, &ReportDialog::settingsWanted);
        return button;
    };
    switch (result.kind) {
    case SendResult::Created: {
        auto *open = messageButton(tr("Open it"), "reportOpen");
        const auto address = result.address;
        connect(open, &QPushButton::clicked, this, [address] {
            if (address.scheme() == QLatin1StringView("https"))
                QDesktopServices::openUrl(address);
        });
        auto *close = messageButton(tr("Close"), "reportClose");
        connect(close, &QPushButton::clicked, this, &QDialog::accept);
        showDraft(); // the text was sent, so the form is empty again
        showMessage(tr("Thanks! Report #%1 was created").arg(result.number), {open, close});
        return;
    }
    case SendResult::Cancelled:
        m_message->hide();
        return;
    case SendResult::NoConnection:
    case SendResult::Refused:
        return showMessage(tr("Can't reach GitHub. Your text is safe"), {again(), copy()});
    case SendResult::TokenRefused:
        return showMessage(tr("GitHub didn't accept your token. It may have expired"),
                           {settings(tr("Change token"), "reportChangeToken"), copy()});
    case SendResult::NotFound:
        return showMessage(tr("Can't find %1, or your token can't see it").arg(m_reports.settings().reportRepository()),
                           {settings(tr("Open settings"), "reportOpenSettings")});
    case SendResult::RateLimited:
        return showMessage(tr("GitHub asks us to wait until %1")
                               .arg(QLocale().toString(result.waitUntil.toLocalTime().time(), QLocale::ShortFormat)),
                           {copy()});
    case SendResult::ServerError:
        return showMessage(tr("GitHub had a problem (%1). Your text is safe").arg(result.status), {again(), copy()});
    }
}

/** A message above the buttons, with its own buttons; the first gets the focus, and the message is announced (A1). */
void ReportDialog::showMessage(const QString &text, const QList<QPushButton *> &buttons) {
    auto *layout = m_message->layout();
    while (layout->count() > 1) {
        auto *item = layout->takeAt(1);
        item->widget()->hide();
        item->widget()->deleteLater(); // it may be the button that was just clicked
        delete item;
    }
    m_messageText->setText(text);
    for (auto *button : buttons)
        layout->addWidget(button);
    m_message->show();
    if (!buttons.isEmpty())
        buttons.first()->setFocus(Qt::OtherFocusReason);
    QAccessibleEvent announced(m_messageText, QAccessible::Alert);
    QAccessible::updateAccessibility(&announced);
}

QPushButton *ReportDialog::messageButton(const QString &text, const char *name) {
    auto *button = new QPushButton(text);
    button->setObjectName(QLatin1StringView(name));
    button->setAutoDefault(false);
    return button;
}

/** The report as it would be posted, for pasting elsewhere. */
void ReportDialog::copyReport() {
    if (const auto built = m_reports.build(); built.report)
        QGuiApplication::clipboard()->setText(QString::fromStdString(built.report->title + "\n\n" + built.report->body));
}
