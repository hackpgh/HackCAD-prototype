#include "tester_reports.h"

#include <algorithm>

namespace {

void wipe(QString &secret) {
    std::fill(secret.begin(), secret.end(), QChar());
    secret.clear();
}

} // namespace

TesterReports::TesterReports(Settings &settings, CredentialStore &store, FeedbackSink &sink, QObject *parent)
    : QObject(parent), m_settings(settings), m_store(store), m_sink(sink) {
    m_on = m_store.isAvailable() && m_store.hasToken();
    connect(&m_sink, &FeedbackSink::finished, this, [this](const SendResult &result) {
        if (!m_sending)
            return;
        m_sending = false;
        if (result.kind == SendResult::Created) { // only now is the text gone
            m_title.clear();
            m_notes.clear();
        }
        emit sent(result);
    });
    connect(&m_sink, &FeedbackSink::checked, this, &TesterReports::checked);
}

void TesterReports::setDraft(const QString &title, const QString &notes) {
    m_title = title;
    m_notes = notes;
}

report::Built TesterReports::build() const {
    return report::build({m_title.toStdString(), m_notes.toStdString()}, m_details ? m_details() : report::Details{});
}

QString TesterReports::preview() const {
    const auto built = build();
    return built.report ? QString::fromStdString(report::preview(*built.report, m_settings.reportRepository().toStdString()))
                        : QString();
}

void TesterReports::send() {
    const auto built = build();
    if (!built.report || m_sending || m_sink.isBusy())
        return;
    m_sending = true;
    m_sink.send(*built.report);
}

void TesterReports::cancel() {
    if (m_sending)
        m_sink.cancel();
}

void TesterReports::saveToken(const QString &token) {
    if (m_sink.isBusy())
        return;
    wipe(m_pending);
    if (!m_store.isAvailable())
        return setTokenState(TokenState::NoStore); // R-APP-014 C2: there is nowhere else
    m_pending = token.trimmed();
    if (m_pending.isEmpty())
        return setTokenState(TokenState::Idle);
    m_checking = true;
    setTokenState(TokenState::Checking);
    m_sink.check(m_pending);
}

void TesterReports::checked(TokenCheck result) {
    if (!m_checking)
        return;
    m_checking = false;
    switch (result) {
    case TokenCheck::Accepted:
        store(m_pending);
        break;
    case TokenCheck::Refused:
        wipe(m_pending);
        setTokenState(TokenState::Refused);
        break;
    case TokenCheck::NotFound:
        wipe(m_pending);
        setTokenState(TokenState::NotFound);
        break;
    case TokenCheck::Unreachable:
        setTokenState(TokenState::Offline); // the token waits for the tester's answer
        break;
    }
}

void TesterReports::saveAnyway() {
    if (m_tokenState == TokenState::Offline && !m_pending.isEmpty())
        store(m_pending);
}

void TesterReports::dropPending() {
    wipe(m_pending);
    if (m_tokenState == TokenState::Offline)
        setTokenState(TokenState::Idle);
}

void TesterReports::store(const QString &token) {
    const bool stored = m_store.store(token);
    wipe(m_pending);
    setOn(stored && m_store.hasToken());
    setTokenState(stored ? TokenState::Saved : TokenState::NoStore);
}

void TesterReports::removeToken() {
    m_store.remove();
    setOn(false);
    setTokenState(TokenState::Idle);
}

void TesterReports::setOn(bool on) {
    if (on == m_on)
        return;
    m_on = on;
    emit availabilityChanged(on);
}

void TesterReports::setTokenState(TokenState state) {
    m_tokenState = state;
    emit tokenStateChanged();
}
