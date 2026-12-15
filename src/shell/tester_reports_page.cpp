#include "tester_reports_page.h"

#include "interface_scale.h"
#include "screen_part.h"

#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

/** A line under a field that says what went wrong, or that all is well. */
QLabel *stateLine(const char *name) {
    auto *line = new QLabel;
    line->setObjectName(QLatin1StringView(name));
    line->setWordWrap(true);
    line->setTextFormat(Qt::PlainText);
    line->hide();
    return line;
}

} // namespace

TesterReportsPage::TesterReportsPage(TesterReports &reports, QWidget *parent)
    : QWidget(parent), m_reports(reports), m_repository(new QLineEdit), m_badRepository(stateLine("reportRepositoryProblem")),
      m_token(new QLineEdit), m_saved(new QLabel(tr("A token is saved on this computer"))),
      m_save(new QPushButton(tr("Save token"))), m_remove(new QPushButton(tr("Remove token"))), m_state(stateLine("reportTokenState")),
      m_offline(new QWidget) {
    auto *intro = new QWidget;
    nameScreenPart(*intro, QLatin1StringView("DLG-HELP-02.E1"), tr("About tester reports"));
    auto *introLayout = new QVBoxLayout(intro);
    introLayout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*introLayout, 5);
    auto *line = new QLabel(tr("For testers: send problem reports straight to the developers. You need a GitHub token for the "
                               "repository with Issues: read and write"));
    line->setWordWrap(true);
    auto *link = new QLabel(QStringLiteral("<a href=\"https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/"
                                           "managing-your-personal-access-tokens#creating-a-fine-grained-personal-access-token\">%1</a>")
                                .arg(tr("How to make a token").toHtmlEscaped()));
    link->setObjectName(QStringLiteral("reportTokenHelp"));
    link->setOpenExternalLinks(true);
    link->setTextInteractionFlags(Qt::TextBrowserInteraction);
    introLayout->addWidget(line);
    introLayout->addWidget(link);

    nameScreenPart(*m_repository, QLatin1StringView("DLG-HELP-02.E2"), tr("Repository"));
    m_repository->setPlaceholderText(QStringLiteral("owner/name"));
    nameScreenPart(*m_token, QLatin1StringView("DLG-HELP-02.E3"), tr("Token"));
    m_token->setEchoMode(QLineEdit::Password); // A1: a password field, never read out
    m_token->setInputMethodHints(Qt::ImhHiddenText | Qt::ImhSensitiveData | Qt::ImhNoPredictiveText);
    m_token->setContextMenuPolicy(Qt::NoContextMenu);
    m_saved->setObjectName(QStringLiteral("reportTokenSaved"));
    m_saved->setBuddy(m_token); // says what the field holds: it stays empty once a token is saved
    m_saved->setForegroundRole(QPalette::PlaceholderText);
    nameScreenPart(*m_save, QLatin1StringView("DLG-HELP-02.E4"), tr("Save token"));
    nameScreenPart(*m_remove, QLatin1StringView("DLG-HELP-02.E5"), tr("Remove token"));
    m_save->setAutoDefault(false);
    m_remove->setAutoDefault(false);

    auto *saveAnyway = new QPushButton(tr("Save"));
    saveAnyway->setObjectName(QStringLiteral("reportTokenSaveAnyway"));
    saveAnyway->setAutoDefault(false);
    auto *dontSave = new QPushButton(tr("Cancel"));
    dontSave->setObjectName(QStringLiteral("reportTokenDontSave"));
    dontSave->setAutoDefault(false);
    auto *offline = new QHBoxLayout(m_offline);
    offline->setContentsMargins(0, 0, 0, 0);
    offline->addWidget(saveAnyway);
    offline->addWidget(dontSave);
    offline->addStretch();
    m_offline->hide();

    auto *form = new QFormLayout;
    form->setContentsMargins(0, 0, 0, 0);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    auto *repositoryLabel = new QLabel(tr("&Repository"));
    repositoryLabel->setBuddy(m_repository);
    form->addRow(repositoryLabel, m_repository);
    form->addRow(QString(), m_badRepository);
    auto *tokenLabel = new QLabel(tr("To&ken"));
    tokenLabel->setBuddy(m_token);
    form->addRow(tokenLabel, m_token);
    form->addRow(QString(), m_saved);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_save);
    buttons->addWidget(m_remove);
    buttons->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 12);
    layout->addWidget(intro);
    layout->addLayout(form);
    layout->addLayout(buttons);
    layout->addWidget(m_state);
    layout->addWidget(m_offline);

    m_repository->setText(m_reports.settings().reportRepository());
    connect(m_repository, &QLineEdit::editingFinished, this, &TesterReportsPage::takeRepository);
    connect(m_token, &QLineEdit::textChanged, this, [this] { m_save->setEnabled(!m_token->text().trimmed().isEmpty()); });
    connect(m_token, &QLineEdit::returnPressed, m_save, &QPushButton::click);
    connect(m_save, &QPushButton::clicked, this, [this] {
        if (m_token->text().trimmed().isEmpty())
            return;
        takeRepository();
        const auto token = m_token->text();
        m_token->clear(); // never shown again
        m_reports.saveToken(token);
    });
    connect(m_remove, &QPushButton::clicked, &m_reports, &TesterReports::removeToken);
    connect(saveAnyway, &QPushButton::clicked, &m_reports, &TesterReports::saveAnyway);
    connect(dontSave, &QPushButton::clicked, &m_reports, &TesterReports::dropPending);
    connect(&m_reports, &TesterReports::tokenStateChanged, this, &TesterReportsPage::showState);
    connect(&m_reports, &TesterReports::availabilityChanged, this, &TesterReportsPage::showState);
    connect(&m_reports.settings(), &Settings::reportRepositoryChanged, this, [this] {
        if (!m_repository->hasFocus())
            m_repository->setText(m_reports.settings().reportRepository());
    });
    m_save->setEnabled(false);
    showState();
}

void TesterReportsPage::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && !m_state->text().isEmpty() && !m_changingColour) {
        m_changingColour = true; // the theme changed: the green follows it
        showState();
        m_changingColour = false;
    }
}

/** Takes the repository if its name has the right form; otherwise says so and keeps the old one (S5). */
void TesterReportsPage::takeRepository() {
    const bool good = m_reports.settings().setReportRepository(m_repository->text());
    m_badRepository->setText(tr("Use the form owner/name"));
    m_badRepository->setVisible(!good);
}

void TesterReportsPage::showState() {
    using State = TesterReports::TokenState;
    const auto state = m_reports.tokenState();
    const bool noStore = state == State::NoStore || !m_reports.hasStore();
    m_saved->setVisible(m_reports.isOn());
    m_remove->setVisible(m_reports.isOn()); // E5: only when one is stored
    m_token->setEnabled(!noStore && state != State::Checking);
    m_offline->setVisible(state == State::Offline);

    QString text;
    QColor colour;
    switch (state) {
    case State::Idle:
        break;
    case State::Checking:
        text = tr("Checking the token with GitHub…");
        break;
    case State::Saved:
        text = tr("✓ Ready. Help ▸ Report a problem is now in the menu");
        // A green that reads on the light and on the dark theme
        colour = palette().color(QPalette::Window).lightness() < 128 ? QColor(0x81c784) : QColor(0x2e7d32);
        break;
    case State::Refused:
        text = tr("GitHub didn't accept this token");
        break;
    case State::NotFound:
        text = tr("Can't find %1, or this token can't see it").arg(m_reports.settings().reportRepository());
        break;
    case State::Offline:
        text = tr("Can't check the token now. Save it anyway?");
        break;
    case State::NoStore:
        break;
    }
    if (noStore)
        text = tr("This computer has no safe place for the token, so reports are off");
    auto palette = this->palette();
    if (colour.isValid())
        palette.setColor(QPalette::WindowText, colour);
    m_state->setPalette(palette);
    m_state->setText(text);
    m_state->setVisible(!text.isEmpty());
}
