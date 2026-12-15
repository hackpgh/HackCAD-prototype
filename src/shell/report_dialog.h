/**
 * @file
 * Help ▸ Report a problem, DLG-HELP-01.
 */
#pragma once

#include "tester_reports.h"

#include <QDialog>

class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTextEdit;
class QWidget;

/**
 * The form for a problem report, with the whole report as it will be posted below it. Not modal: the model can still be
 * turned while a report is written or sent. Closing it keeps the text (R-APP-014 C6).
 */
class ReportDialog : public QDialog {
    Q_OBJECT
public:
    /** A form for the reports, which must live longer. */
    explicit ReportDialog(TesterReports &reports, QWidget *parent = nullptr);

    /** Shows the draft as it is now; for when the dialog opens again. */
    void showDraft();

signals:
    /** The tester wants to change the token or the repository, on DLG-HELP-02. */
    void settingsWanted();

public slots:
    /** Esc and Cancel: stops sending, and closes. The text stays. */
    void reject() override;

private:
    void fitHeights();
    void typed();
    void showPreview();
    void showSending(bool sending);
    void showResult(const SendResult &result);
    void showMessage(const QString &text, const QList<QPushButton *> &buttons);
    QPushButton *messageButton(const QString &text, const char *name);
    void copyReport();

    TesterReports &m_reports;
    QLineEdit *m_title;
    QLabel *m_count;
    QPlainTextEdit *m_notes;
    QTextEdit *m_preview;
    QWidget *m_message;
    QLabel *m_messageText;
    QPushButton *m_send;
    QPushButton *m_cancel;
};
