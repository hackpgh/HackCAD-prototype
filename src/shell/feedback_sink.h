/**
 * @file
 * Where problem reports go (A-RPT-1 P2, R-APP-013 C1).
 */
#pragma once

#include "report.h"

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QUrl>

/** How sending went. */
struct SendResult {
    enum Kind {
        Created,      ///< number and address say where.
        NoConnection, ///< Nothing reached the server, or nothing came back in time, or the connection was not safe.
        TokenRefused, ///< 401, or 403 that is not about waiting.
        NotFound,     ///< 404: no such repository, or the token can't see it.
        RateLimited,  ///< Wait until waitUntil.
        ServerError,  ///< 5xx, or an answer that makes no sense.
        Refused,      ///< The address is not HTTPS; nothing was sent.
        Cancelled,    ///< The member stopped it.
    };
    Kind kind = NoConnection;
    int number = 0;      ///< The new issue.
    QUrl address;        ///< Its page.
    QDateTime waitUntil; ///< When GitHub will take requests again.
    int status = 0;      ///< The HTTP status, 0 without an answer.

    /** A result of that kind. */
    static SendResult of(Kind kind, int status = 0) {
        SendResult result;
        result.kind = kind;
        result.status = status;
        return result;
    }
};

/** How checking a token went (R-APP-014 C4). */
enum class TokenCheck {
    Accepted,    ///< The token can see the repository.
    Refused,     ///< 401 or 403.
    NotFound,    ///< 404: the repository does not exist, or the token can't see it.
    Unreachable, ///< No answer, a server error, or GitHub asks to wait: the token could not be checked.
};

/**
 * Sends a report and says how it went. Never blocks: the result comes as a signal. Never repeats a request on its own
 * (R-APP-013 C5, C6). One send or check at a time.
 */
class FeedbackSink : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    /** Sends one report; finished() follows, also after cancel(). */
    virtual void send(const report::Report &report) = 0;
    /** Asks whether a token would be accepted, before it is saved; checked() follows. */
    virtual void check(const QString &token) = 0;
    /** Stops sending or checking; finished() says Cancelled, or checked() Unreachable. */
    virtual void cancel() = 0;
    /** Whether a send or a check is going on. */
    virtual bool isBusy() const = 0;

signals:
    /** A send is over. */
    void finished(const SendResult &result);
    /** A check is over. */
    void checked(TokenCheck result);
};
