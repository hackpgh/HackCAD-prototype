/**
 * @file
 * Problem reports of testers: the draft, the token and the sending, for the menu, DLG-HELP-01 and DLG-HELP-02.
 */
#pragma once

#include "credential_store.h"
#include "feedback_sink.h"
#include "report.h"
#include "settings.h"

#include <QObject>
#include <QString>

#include <functional>

/**
 * Keeps what a tester typed until it is sent or the app ends (R-APP-014 C6), knows whether a token is saved, and sends a
 * report only when asked. Nothing here is written to disk but the repository, which is a setting.
 */
class TesterReports : public QObject {
    Q_OBJECT
public:
    /** Where saving a token stands, for DLG-HELP-02. */
    enum class TokenState {
        Idle,     ///< Nothing to say.
        Checking, ///< GitHub is being asked.
        Saved,    ///< S1.
        Refused,  ///< S2: nothing was saved.
        NotFound, ///< The repository can't be seen with this token: nothing was saved.
        Offline,  ///< S3: GitHub could not be asked; saveAnyway() or dropPending().
        NoStore,  ///< S4: this computer has no credential store.
    };

    /** All must live longer. */
    TesterReports(Settings &settings, CredentialStore &store, FeedbackSink &sink, QObject *parent = nullptr);

    /** Whether Help ▸ Report a problem is there: a token is saved (R-APP-014 C3). */
    bool isOn() const { return m_on; }
    /** The settings, for the repository. */
    Settings &settings() { return m_settings; }

    /** What the app says about itself in a report; asked each time the preview is made. */
    void setDetails(std::function<report::Details()> details) { m_details = std::move(details); }
    /** The title typed so far. */
    const QString &title() const { return m_title; }
    /** The notes typed so far. */
    const QString &notes() const { return m_notes; }
    /** Keeps what was typed. */
    void setDraft(const QString &title, const QString &notes);
    /** The report of the draft, or why there is none. */
    report::Built build() const;
    /** All that will be posted (R-APP-014 C5); empty without a title. */
    QString preview() const;

    /** Sends the draft; sent() follows. Only from the member's click (A-UI-1 K3). */
    void send();
    /** Stops sending; sent() follows with Cancelled. */
    void cancel();
    /** Whether a report is on its way. */
    bool isSending() const { return m_sending; }

    /** Where saving a token stands. */
    TokenState tokenState() const { return m_tokenState; }
    /** Whether this computer can keep a token. */
    bool hasStore() { return m_store.isAvailable(); }
    /** Checks the token with GitHub and saves it when accepted (R-APP-014 C4). */
    void saveToken(const QString &token);
    /** Saves the token that could not be checked. */
    void saveAnyway();
    /** Forgets the token that could not be checked. */
    void dropPending();
    /** Removes the saved token; the menu item goes at once. */
    void removeToken();

signals:
    /** isOn() is different. */
    void availabilityChanged(bool on);
    /** tokenState() is different. */
    void tokenStateChanged();
    /** A send is over. */
    void sent(const SendResult &result);

private:
    void setOn(bool on);
    void setTokenState(TokenState state);
    void store(const QString &token);
    void checked(TokenCheck result);

    Settings &m_settings;
    CredentialStore &m_store;
    FeedbackSink &m_sink;
    std::function<report::Details()> m_details;
    QString m_title, m_notes;
    QString m_pending; ///< A token while it is checked, or while the tester decides; in memory only.
    bool m_on = false;
    bool m_sending = false;
    bool m_checking = false;
    TokenState m_tokenState = TokenState::Idle;
};
