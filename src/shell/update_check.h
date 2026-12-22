/**
 * @file
 * Asks for a newer version of HackCAD, only when the member turned it on (R-APP-020 C1, C3).
 */
#pragma once

#include <QList>
#include <QNetworkAccessManager>
#include <QObject>
#include <QSslCertificate>
#include <QString>
#include <QUrl>

#include <chrono>

class QNetworkReply;
class Settings;

/**
 * The update check: one request to the latest release of the repository, when the app starts and the member turned it on.
 * It sends the app's version and the kind of system and nothing else: no account, no token, no language, no cookie.
 * What it finds goes to Settings::setNewerVersion(). Besides the report sink, the only part of the app that uses the network.
 */
class UpdateCheck : public QObject {
    Q_OBJECT
public:
    /** Where to ask, and what this app is. The tests give their own server and certificate. */
    struct Options {
        QUrl api = QUrl(QStringLiteral("https://api.github.com"));
        QString repository = QStringLiteral("hackpgh/HackCAD-prototype");
        QString version;                          ///< Of this app, such as 0.4.0.
        QString system = systemType();            ///< Such as macos-arm64.
        std::chrono::milliseconds timeout{15000}; ///< Without an answer for this long, it gives up until the next start.
        QList<QSslCertificate> extraAuthorities;  ///< Trusted beside the system's; only tests have any.
    };

    /** A check that writes what it finds to the settings, which must live longer. */
    UpdateCheck(Settings &settings, Options options, QObject *parent = nullptr);
    ~UpdateCheck() override;

    /** Asks once, when the member turned the check on; otherwise does nothing at all. False when it did not ask. */
    bool start();
    /** The kind of system, as the release files name it: macos-arm64, windows-x64, linux-x64 and so on. */
    static QString systemType();
    /** Whether a release tag, such as v0.5.0, names a later version than this one. */
    static bool isNewer(const QString &tag, const QString &version);

signals:
    /** The answer came, or none will. */
    void finished();

private:
    void answered(QNetworkReply *reply);

    Settings &m_settings;
    Options m_options;
    QNetworkAccessManager m_network;
    QNetworkReply *m_reply = nullptr;
};
