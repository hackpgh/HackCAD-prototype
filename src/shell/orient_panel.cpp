#include "orient_panel.h"

#include "interface_scale.h"
#include "print_meshes.h"
#include "printer_profiles.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "theme.h"
#include "translations.h"
#include "viewport.h"

#include <QEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLabel>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

/** The picture of a card, in points. */
constexpr int PICTURE_WIDTH = 120, PICTURE_HEIGHT = 72;

QString finishWord(const QString &finish) {
    if (finish == u"smooth"_s)
        return OrientPanel::tr("smooth");
    if (finish == u"fair"_s)
        return OrientPanel::tr("fair");
    return OrientPanel::tr("rough");
}

QString supportsText(const QJsonObject &way) {
    const int areas = way[u"supportAreas"].toInt();
    if (areas == 0)
        return OrientPanel::tr("Supports: none");
    // There are no translations, so "%n area(s)" would be shown as it stands.
    const auto area = PrinterProfiles::number(std::round(way[u"supportArea"].toDouble()));
    auto text = areas == 1 ? OrientPanel::tr("Supports: 1 area, %1 mm²").arg(area) : OrientPanel::tr("Supports: %1 areas, %2 mm²").arg(areas).arg(area);
    if (way[u"tree"].toBool())
        text += OrientPanel::tr(" · tree");
    return text;
}

/** Why the first card is recommended (E2), from the reason the core gives. */
QString whyText(const QString &reason, const QJsonObject &best) {
    const bool supported = best[u"supportAreas"].toInt() > 0;
    if (reason == u"only"_s)
        return OrientPanel::tr("This is the only flat side");
    if (reason == u"no_support"_s)
        return OrientPanel::tr("The only way without supports");
    if (reason == u"least_support"_s)
        return OrientPanel::tr("The fewest supports");
    if (reason == u"finish"_s)
        return OrientPanel::tr("The smoothest finish");
    if (reason == u"lowest"_s)
        return supported ? OrientPanel::tr("The lowest way up") : OrientPanel::tr("The lowest way up, no supports");
    if (reason == u"no_flat"_s)
        return OrientPanel::tr("The steadiest way, with supports");
    return supported ? OrientPanel::tr("Largest flat face down") : OrientPanel::tr("Largest flat face down, no supports");
}

} // namespace

OrientPanel::OrientPanel(Project &project, Viewport &viewport)
    : m_project(project), m_viewport(viewport), m_title(new QLabel), m_state(new QLabel), m_why(new QLabel), m_box(new QWidget),
      m_grid(new QGridLayout(m_box)), m_pick(new QPushButton(tr("Pick a face"))), m_close(new QPushButton(tr("Close"))),
      m_use(new QPushButton(tr("Use this"))),
      m_job([](const Asked &asked, const JobToken &token) { return Project::readApart(*asked.apart, token.flag()); },
            [this](const Asked &asked) { return asked.body == m_body; },
            [this](const Asked &asked, std::optional<QByteArray> text) { found(asked, text); }, QThread::LowPriority) {
    nameScreenPart(*this, QLatin1StringView("SCR-PRINT-02"), tr("Orient"));
    auto font = m_title->font();
    font.setBold(true);
    m_title->setFont(font);
    m_title->setObjectName(u"orientTitle"_s);
    showsWordsFrom(*m_title, WordsFrom::data);
    m_state->setObjectName(u"orientState"_s);
    m_state->setWordWrap(true);
    nameScreenPart(*m_pick, QLatin1StringView("SCR-PRINT-02.E5"), tr("Pick a face"));
    m_pick->setCheckable(true);
    m_pick->setToolTip(tr("Click a flat face of the body in the view to lie on"));
    m_close->setObjectName(u"orientClose"_s);
    m_close->setToolTip(tr("Keep the way the body lies (Esc)"));
    nameScreenPart(*m_use, QLatin1StringView("SCR-PRINT-02.E4"), tr("Use this"));
    m_use->setToolTip(tr("Lay the body as the marked card shows (Enter)"));
    m_use->setEnabled(false);
    connect(m_use, &QPushButton::clicked, this, [this] { use(m_marked); });
    nameScreenPart(*m_why, QLatin1StringView("SCR-PRINT-02.E2"), tr("Why the first card is recommended"));
    m_why->setWordWrap(true);
    showsWordsFrom(*m_why, WordsFrom::data);
    nameScreenPart(*m_box, QLatin1StringView("SCR-PRINT-02.E1"), tr("Ways to lie"));
    for (auto *button : {m_pick, m_close, m_use})
        button->setAutoDefault(false);
    setScaledSpacing(*m_grid, 6);
    setScaledMargins(*m_grid, 0);
    auto *top = new QHBoxLayout;
    top->addWidget(m_title, 1);
    top->addWidget(m_pick);
    auto *bottom = new QHBoxLayout;
    bottom->addWidget(m_why, 1);
    bottom->addWidget(m_close);
    bottom->addWidget(m_use);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 6);
    layout->addLayout(top);
    layout->addWidget(m_state);
    layout->addWidget(m_box);
    layout->addLayout(bottom);
    connect(m_pick, &QPushButton::toggled, this, [this](bool on) {
        setShown(on);
        m_state->setText(on ? tr("Click a flat face of %1 in the view").arg(m_name) : QString());
    });
    connect(m_close, &QPushButton::clicked, this, &OrientPanel::close);
    setShown(false);
    hide();
    m_viewport.addLayer(*this, Rank::ModelTool);
}

OrientPanel::~OrientPanel() = default;

void OrientPanel::open(const QString &body) {
    showGhost(-1);
    m_body = body;
    m_name = body;
    m_title->setText(tr("Orient %1").arg(body));
    m_pick->setChecked(false);
    clearCards();
    show();
    ask(0);
}

void OrientPanel::close() {
    if (!isOpen())
        return;
    m_job.cancel();
    showGhost(-1);
    m_body.clear();
    m_comparing = false;
    m_pick->setChecked(false);
    clearCards();
    hide();
    emit finished();
}

void OrientPanel::ask(int face) {
    QJsonObject args{{u"body"_s, m_body}};
    if (face > 0)
        args.insert(u"face"_s, face);
    QString reason;
    auto apart = m_project.queryApart(u"print_orient"_s, QJsonDocument(args).toJson(QJsonDocument::Compact), &reason);
    if (!apart) {
        m_state->setText(reason);
        return;
    }
    m_comparing = true;
    m_state->setText(face > 0 ? tr("Looking at that face…") : tr("Comparing the ways %1 can lie…").arg(m_name)); // S1: the panel stays usable
    m_job.start({.body = m_body, .face = face, .apart = std::move(apart)});
}

void OrientPanel::found(const Asked &asked, const std::optional<QByteArray> &text) {
    m_comparing = false;
    const auto json = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
    if (json.contains(u"name"_s)) {
        m_name = json[u"name"].toString();
        m_title->setText(tr("Orient %1").arg(m_name));
    }
    if (json.contains(u"message"_s) || !text) {
        m_state->setText(json[u"message"].toString(tr("The ways to lie could not be compared.")));
        return;
    }
    if (asked.face > 0) {
        m_pick->setChecked(false);
        auto *card = addCard(json[u"picked"].toObject(), tr("Your face"));
        m_cards.move(m_cards.size() - 1, 0); // first, before the others
        std::rotate(m_ways.rbegin(), m_ways.rbegin() + 1, m_ways.rend());
        std::rotate(m_ghosts.rbegin(), m_ghosts.rbegin() + 1, m_ghosts.rend());
        placeCards();
        mark(0);
        m_state->setText(tr("Use this to lie on the face you picked."));
        card->setFocus();
        return;
    }
    clearCards();
    const auto ways = json[u"candidates"].toArray();
    const auto reason = json[u"reason"].toString();
    for (qsizetype i = 0; i < ways.size(); ++i)
        addCard(ways[i].toObject(), i == 0 ? tr("✓ Recommended") : QString());
    placeCards();
    m_why->setText(ways.isEmpty() ? QString() : whyText(reason, ways[0].toObject()));
    mark(0);
    if (reason == u"only"_s)
        m_state->setText(tr("This is the only flat side.")); // S2
    else if (reason == u"no_flat"_s)
        m_state->setText(tr("No flat side · expect supports")); // S3
    else
        m_state->setText(ways.size() == 1 ? tr("1 way to lie · Enter uses it, Esc keeps how it lies")
                                          : tr("%1 ways to lie · Enter uses the marked card, Esc keeps how it lies").arg(ways.size()));
    if (!m_cards.isEmpty())
        m_cards.front()->setFocus();
}

void OrientPanel::clearCards() {
    for (auto *card : std::as_const(m_cards))
        card->deleteLater();
    m_cards.clear();
    m_ways.clear();
    m_ghosts.clear();
    m_why->clear();
    mark(-1);
}

void OrientPanel::placeCards() {
    for (auto *card : std::as_const(m_cards))
        m_grid->removeWidget(card);
    for (qsizetype i = 0; i < m_cards.size(); ++i) {
        m_grid->addWidget(m_cards[i], int(i / 2), int(i % 2)); // two side by side
        m_cards[i]->setAccessibleName(tr("Way %1").arg(i + 1));
    }
}

void OrientPanel::mark(qsizetype card) {
    m_marked = card >= 0 && card < m_cards.size() ? card : -1;
    for (qsizetype i = 0; i < m_cards.size(); ++i) {
        m_cards[i]->setFrameShape(i == m_marked ? QFrame::Box : QFrame::StyledPanel);
        m_cards[i]->setLineWidth(i == m_marked ? 2 : 1);
    }
    m_use->setEnabled(m_marked >= 0);
}

QString OrientPanel::sentenceOf(const QJsonObject &way) const {
    const auto size = way[u"size"].toObject();
    return tr("Lies %1 × %2 mm on the bed, %3 mm high, %4, finish %5.")
        .arg(PrinterProfiles::number(size[u"x"].toDouble()), PrinterProfiles::number(size[u"y"].toDouble()),
             PrinterProfiles::number(way[u"height"].toDouble()), supportsText(way).toLower(), finishWord(way[u"finish"].toString()));
}

QFrame *OrientPanel::addCard(const QJsonObject &way, const QString &badge) {
    auto *card = new QFrame;
    card->setObjectName(u"wayCard"_s);
    card->setAccessibleDescription(sentenceOf(way)); // A1: one sentence a card
    card->setFrameShape(QFrame::StyledPanel);
    card->setFocusPolicy(Qt::StrongFocus);
    card->setToolTip(tr("Click to mark, double-click to use"));
    card->installEventFilter(this);
    auto *layout = new QVBoxLayout(card);
    setScaledMargins(*layout, 4);
    setScaledSpacing(*layout, 2);
    auto *picture = new QLabel;
    picture->setObjectName(u"wayPicture"_s);
    const auto body = m_viewport.bodies().find(m_body.toStdString());
    const auto at = print_meshes::placementOf(way[u"at"]);
    if (body && at) {
        const QSize size(scaled(PICTURE_WIDTH), scaled(PICTURE_HEIGHT));
        auto image = print_meshes::standingPicture(*body, *at, size * devicePixelRatioF(), palette().color(QPalette::Highlight),
                                                   palette().color(QPalette::Mid));
        image.setDevicePixelRatio(devicePixelRatioF());
        picture->setPixmap(QPixmap::fromImage(image));
    }
    layout->addWidget(picture);
    if (!badge.isEmpty()) {
        auto *label = new QLabel(badge);
        nameScreenPart(*label, QLatin1StringView("SCR-PRINT-02.E3"), badge);
        showsWordsFrom(*label, WordsFrom::data);
        auto colours = label->palette();
        colours.setColor(QPalette::WindowText, rightColour(colours));
        label->setPalette(colours);
        auto font = label->font();
        font.setBold(true);
        label->setFont(font);
        layout->addWidget(label);
    }
    auto *facts = new QLabel(tr("Finish: %1").arg(finishWord(way[u"finish"].toString())) + u'\n' + supportsText(way) + u'\n' +
                             tr("%1 mm high").arg(PrinterProfiles::number(way[u"height"].toDouble())));
    facts->setObjectName(u"wayFacts"_s);
    layout->addWidget(facts);
    m_cards << card;
    m_ways.push_back(way);
    m_ghosts.emplace_back();
    return card;
}

void OrientPanel::use(qsizetype card) {
    if (card < 0 || card >= m_cards.size())
        return;
    const auto down = m_ways.at(std::size_t(card))[u"down"].toArray();
    showGhost(-1);
    if (!m_project.execute(commandText(u"set_orientation"_s, {{u"body"_s, m_body}, {u"down"_s, down}}, {})))
        return m_state->setText(m_project.problem());
    close();
}

/** The body standing as the card has it, where it is now on the ground, in place of the body itself. */
void OrientPanel::showGhost(qsizetype card) {
    if (card < 0 || card >= m_cards.size())
        return m_viewport.setStandIn(std::nullopt);
    const auto id = m_body.toStdString();
    const auto *body = m_viewport.bodies().find(id);
    auto at = print_meshes::placementOf(m_ways.at(std::size_t(card))[u"at"]);
    if (!body || !at)
        return;
    auto &ghost = m_ghosts.at(std::size_t(card));
    if (!ghost) {
        const auto lying = print_meshes::placedBody(*body, *at)->bounds;
        (*at)[9] += (body->bounds.low.x + body->bounds.high.x - lying.low.x - lying.high.x) / 2; // where the body is
        (*at)[10] += (body->bounds.low.y + body->bounds.high.y - lying.low.y - lying.high.y) / 2;
        ghost = print_meshes::placedBody(*body, *at);
    }
    auto scene = m_viewport.bodies();
    scene.set(id, ghost);
    m_viewport.setStandIn(std::move(scene));
}

bool OrientPanel::click(const QPointF &at) {
    if (!m_pick->isChecked() || !isOpen())
        return false;
    const auto hit = m_viewport.scene().pick(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, {at.x(), at.y()},
                                             scaled(render::Scene::REACH));
    if (!hit || hit->item.body != m_body.toStdString() || hit->item.kind != render::Kind::face) {
        m_state->setText(tr("Click a flat face of %1").arg(m_name));
        return true;
    }
    ask(int(hit->item.number));
    return true;
}

bool OrientPanel::eventFilter(QObject *watched, QEvent *event) {
    for (qsizetype i = 0; i < m_cards.size(); ++i) {
        const bool onCard = watched == m_cards[i] || m_cards[i]->isAncestorOf(qobject_cast<QWidget *>(watched));
        if (!onCard)
            continue;
        if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::FocusIn)
            mark(i);
        if (event->type() == QEvent::MouseButtonDblClick) {
            use(i);
            return true;
        }
        if (event->type() == QEvent::Enter || event->type() == QEvent::FocusIn)
            showGhost(i); // I2
        else if (event->type() == QEvent::Leave && watched == m_cards[i])
            showGhost(-1);
    }
    return QWidget::eventFilter(watched, event);
}

void OrientPanel::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape)
        return close(); // I3: keeps how it lies
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        return use(m_marked); // I3
    QWidget::keyPressEvent(event);
}
