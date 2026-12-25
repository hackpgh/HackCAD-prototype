#include "sample_gallery.h"

#include "cards.h"
#include "flow_layout.h"
#include "interface_scale.h"
#include "library_space.h"
#include "pictures.h"
#include "project_types.h"
#include "screen_part.h"
#include "settings.h"
#include "translations.h"

#include <hackcad/hc_api.h>

#include <QButtonGroup>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMetaObject>
#include <QPushButton>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <utility>

namespace {

/** The built-in types, in the order of the filter (SCR-LIB-03 E2). */
constexpr std::array<const char *, 4> TYPES{"woodworking", "print3d", "electronics", "machining"};

/** How long the space folder may take before the gallery says it is offline (R-LIB-011 C6). */
constexpr int PATIENCE_MS = 5000;

QString text(const QJsonObject &object, const char *key) { return object.value(QLatin1StringView(key)).toString(); }

SampleGallery::Sample sampleOf(const QJsonObject &object) {
    SampleGallery::Sample sample{.id = text(object, "id"),
                                 .title = text(object, "title"),
                                 .description = text(object, "description"),
                                 .owner = text(object, "owner"),
                                 .type = text(object, "type"),
                                 .date = text(object, "date"),
                                 .origin = text(object, "origin"),
                                 .state = text(object, "state"),
                                 .reason = text(object, "reason"),
                                 .file = text(object, "file"),
                                 .picture = text(object, "picture"),
                                 .includes = {}};
    for (const auto &one : object.value(QLatin1StringView("includes")).toArray())
        sample.includes << one.toString();
    return sample;
}

/** Where the cards flow: at least as high as its lines at the width it has, so that a short window does not lay the details over
 * the cards (a flowing layout's least height is that of one card). */
class CardPlace : public QWidget {
public:
    /** Asks the height of the lines again, after the cards or their size changed. */
    void fit() {
        if (layout() && width() > 0)
            setMinimumHeight(layout()->heightForWidth(width()));
    }

protected:
    void resizeEvent(QResizeEvent *event) override {
        QWidget::resizeEvent(event);
        fit();
    }
};

} // namespace

SampleGallery::SampleGallery(ProjectTypes &types, Settings &settings, QWidget *parent)
    : QWidget(parent), m_types(types), m_settings(settings),
      m_changing(
          [](const QByteArray &change, const JobToken &) {
              return hc_change_samples(change.constData()) == HC_OK ? QString() : QString::fromUtf8(hc_last_error());
          },
          [](const QByteArray &) { return true; }, // a refusal is said even when another change follows
          [this](const QByteArray &, const QString &refusal) {
              m_problem->setText(refusal);
              m_problem->setVisible(!refusal.isEmpty());
              read();
          }),
      m_reading(&SampleGallery::readShelf, [this](const Reading &reading) { return reading == this->reading(); },
                [this](const Reading &, Shelf shelf) { take(std::move(shelf)); }, QThread::LowPriority) {
    nameScreenPart(*this, QLatin1StringView("SCR-LIB-03"), tr("Sample gallery"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 8);

    auto *filter = new CardPlace; // the buttons flow too
    nameScreenPart(*filter, QLatin1StringView("SCR-LIB-03.E2"), tr("Filter by type"));
    auto *filterRow = new FlowLayout(filter); // a second line rather than buttons without room for their names
    filterRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*filterRow, 4);
    m_filters = new QButtonGroup(this);
    const auto addFilter = [&](const QString &type, const QString &name) {
        auto *button = new QPushButton(name);
        button->setObjectName(QStringLiteral("sampleFilter-") + (type.isEmpty() ? QStringLiteral("all") : type));
        button->setCheckable(true);
        button->setChecked(type.isEmpty());
        button->setProperty("type", type);
        m_filters->addButton(button);
        filterRow->addWidget(button);
    };
    addFilter({}, tr("All"));
    for (const auto *type : TYPES) {
        const auto id = QString::fromLatin1(type);
        const auto *known = m_types.type(id);
        addFilter(id, known ? known->name : id);
    }
    connect(m_filters, &QButtonGroup::buttonClicked, this, [this](QAbstractButton *button) {
        m_type = button->property("type").toString();
        showFilter();
    });
    layout->addWidget(filter);

    m_offline = quietLabel(tr("Space samples are offline"));
    m_offline->setObjectName(QStringLiteral("samplesOffline"));
    m_offline->hide();
    layout->addWidget(m_offline);
    m_empty = quietLabel(tr("No samples yet · Publish a project from Project ▸ Publish as sample project"));
    m_empty->setObjectName(QStringLiteral("noSamples"));
    m_empty->setWordWrap(true);
    m_empty->hide();
    layout->addWidget(m_empty);
    m_problem = quietLabel({});
    m_problem->setObjectName(QStringLiteral("sampleProblem"));
    m_problem->setWordWrap(true);
    m_problem->hide();
    layout->addWidget(m_problem);

    m_cardPlace = new CardPlace;
    nameScreenPart(*m_cardPlace, QLatin1StringView("SCR-LIB-03.E1"), tr("Samples"));
    m_cards = new FlowLayout(m_cardPlace);
    m_cards->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_cardPlace);
    layout->addWidget(makeDetails());
    // A flowing row's height follows its width, which the layout around it does not ask again when the cards grow.
    whenScaled(*this, [this, filter] {
        QMetaObject::invokeMethod(
            this,
            [this, filter] {
                for (auto *place : {filter, static_cast<CardPlace *>(m_cardPlace)}) {
                    place->layout()->invalidate();
                    place->fit();
                }
            },
            Qt::QueuedConnection);
    });

    connect(&settings, &Settings::spaceFolderChanged, this, &SampleGallery::read);
    connect(&settings, &Settings::profileFolderChanged, this, &SampleGallery::read);
}

SampleGallery::~SampleGallery() = default;

/** Makes the details of the card chosen: its picture, what it has, who made it, "Start from this" and for the admin the review. */
QWidget *SampleGallery::makeDetails() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("SCR-LIB-03.E3"), tr("Sample details"));
    auto *around = new QVBoxLayout(part);
    around->setContentsMargins(0, 0, 0, 0);
    auto *frame = new QFrame;
    m_details = frame;
    frame->setFrameShape(QFrame::StyledPanel);
    frame->setObjectName(QStringLiteral("sampleDetails"));
    around->addWidget(frame);
    auto *row = new QHBoxLayout(frame);
    setScaledMargins(*row, 8);
    setScaledSpacing(*row, 10);
    m_picture = new Picture({}, {106, 66});
    row->addWidget(m_picture, 0, Qt::AlignTop);
    auto *texts = new QVBoxLayout;
    setScaledSpacing(*texts, 3);
    m_title = boldLabel({});
    m_description = new QLabel;
    m_owner = quietLabel({});
    m_owner->setObjectName(QStringLiteral("sampleOwner"));
    m_includes = quietLabel({});
    m_includes->setObjectName(QStringLiteral("sampleIncludes"));
    m_state = new QLabel;
    m_state->setObjectName(QStringLiteral("sampleState"));
    for (auto *label : {m_title, m_description, m_owner, m_includes, m_state}) {
        label->setTextFormat(Qt::PlainText);
        if (label != m_state)
            showsWordsFrom(*label, WordsFrom::data); // what the member wrote
        label->setWordWrap(true);
        texts->addWidget(label);
    }
    m_start = new QPushButton(tr("Start from this"));
    m_start->setObjectName(QStringLiteral("startFromSample"));
    connect(m_start, &QPushButton::clicked, this, [this] {
        if (const auto *chosen = sample(m_chosen))
            emit sampleWanted(chosen->file, chosen->origin == QLatin1String("builtin") ? chosen->id : QString(), chosen->title,
                              chosen->type);
    });
    texts->addWidget(m_start, 0, Qt::AlignLeft);

    m_review = new QWidget; // for the admin, on a sample that waits (R-LIB-011 C3)
    auto *review = new QHBoxLayout(m_review);
    review->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*review, 6);
    m_reason = new QLineEdit;
    m_reason->setObjectName(QStringLiteral("sampleReason"));
    m_reason->setAccessibleName(tr("Why it goes back"));
    m_reason->setPlaceholderText(tr("Why it goes back"));
    m_return = new QPushButton(tr("Return"));
    m_return->setObjectName(QStringLiteral("returnSample"));
    m_return->setEnabled(false);
    m_approve = new QPushButton(tr("Approve"));
    m_approve->setObjectName(QStringLiteral("approveSample"));
    connect(m_reason, &QLineEdit::textChanged, this, [this](const QString &reason) { m_return->setEnabled(!reason.trimmed().isEmpty()); });
    connect(m_return, &QPushButton::clicked, this, [this] { change(QStringLiteral("return")); });
    connect(m_approve, &QPushButton::clicked, this, [this] { change(QStringLiteral("approve")); });
    review->addWidget(m_reason, 1);
    review->addWidget(m_return);
    review->addWidget(m_approve);
    texts->addWidget(m_review);
    row->addLayout(texts, 1);
    frame->hide();
    return part;
}

void SampleGallery::showEvent(QShowEvent *event) {
    read(); // a sample may have been published or approved meanwhile
    QWidget::showEvent(event);
}

SampleGallery::Reading SampleGallery::reading() const {
    return {.space = m_settings.spaceFolder(), .member = m_settings.memberFolder(), .who = LibrarySpace::who()};
}

void SampleGallery::read() { m_reading.start(reading()); }

SampleGallery::Shelf SampleGallery::readShelf(const Reading &reading, const JobToken &token) {
    const QJsonObject asked{{QStringLiteral("space"), reading.space},
                            {QStringLiteral("member"), reading.member},
                            {QStringLiteral("who"), reading.who},
                            {QStringLiteral("patienceMs"), PATIENCE_MS}};
    Shelf shelf;
    const char *found = nullptr;
    if (hc_read_samples(QJsonDocument(asked).toJson(QJsonDocument::Compact).constData(), &found) != HC_OK || !found) {
        shelf.state = QStringLiteral("offline");
        return shelf;
    }
    const auto read = QJsonDocument::fromJson(QByteArray(found)).object();
    shelf.state = text(read, "state");
    shelf.admin = read.value(QLatin1StringView("admin")).toBool();
    for (const auto &one : read.value(QLatin1StringView("samples")).toArray()) {
        auto sample = sampleOf(one.toObject());
        if (token.isCancelled())
            return shelf;
        if (sample.origin != QLatin1String("builtin") && !sample.picture.isEmpty() && !shelf.pictures.contains(sample.picture))
            shelf.pictures.insert(sample.picture, QImage(sample.picture));
        shelf.samples << std::move(sample);
    }
    return shelf;
}

const SampleGallery::Sample *SampleGallery::sample(const QString &key) const {
    const auto found = std::ranges::find_if(m_shelf.samples, [&](const Sample &one) { return one.key() == key; });
    return found == m_shelf.samples.end() ? nullptr : &*found;
}

void SampleGallery::take(Shelf shelf) {
    m_shelf = std::move(shelf);
    m_offline->setVisible(m_shelf.state == QLatin1String("offline"));
    if (!sample(m_chosen))
        m_chosen.clear();
    showCards();
}

/** A card for each sample, with its picture, title, owner and type (E1). */
void SampleGallery::showCards() {
    while (auto *item = m_cards->takeAt(0)) {
        if (auto *widget = item->widget()) {
            widget->hide();
            widget->setParent(nullptr);
            widget->deleteLater(); // later, because it may be what was clicked
        }
        delete item;
    }
    for (const auto &one : std::as_const(m_shelf.samples)) {
        const auto *type = m_types.type(one.type);
        const auto typeName = type ? type->name : one.type;
        const bool builtIn = one.origin == QLatin1String("builtin");
        const auto owner = one.state == QLatin1String("shown")     ? one.owner
                           : one.state == QLatin1String("waiting") ? tr("Waiting for approval")
                                                                   : tr("Returned");
        auto *card = pictureCard(builtIn ? one.picture : QString(), one.title, {owner, typeName});
        card->setObjectName(QStringLiteral("sample-") + one.id);
        for (const auto &[key, value] : {std::pair{"title", one.title}, {"origin", one.origin}, {"type", one.type}, {"state", one.state}})
            card->setProperty(key, value);
        card->setAccessibleName(tr("%1, by %2, %3").arg(one.title, one.owner, typeName));
        if (auto *picture = card->findChild<Picture *>()) {
            picture->setObjectName(QStringLiteral("picture"));
            if (!builtIn)
                picture->setImage(m_shelf.pictures.value(one.picture));
        }
        for (auto *label : card->findChildren<QLabel *>())
            showsWordsFrom(*label, WordsFrom::data); // the title is the member's
        card->setToolTip(tr("%1 · %2").arg(one.owner, typeName));
        connect(card, &QPushButton::clicked, this, [this, key = one.key()] { choose(key); });
        m_cards->addWidget(card);
    }
    showFilter();
}

/** Shows the cards of the type of the filter, and the details while their card shows. */
void SampleGallery::showFilter() {
    int shown = 0;
    for (int i = 0; i < m_cards->count(); ++i) {
        auto *card = m_cards->itemAt(i)->widget();
        const bool fits = m_type.isEmpty() || card->property("type").toString() == m_type;
        card->setVisible(fits);
        shown += fits ? 1 : 0;
    }
    m_empty->setVisible(shown == 0);
    const auto *chosen = sample(m_chosen);
    if (chosen && !m_type.isEmpty() && chosen->type != m_type)
        m_chosen.clear();
    static_cast<CardPlace *>(m_cardPlace)->fit();
    choose(m_chosen);
}

/** Shows the details of a sample (E3); an empty key for none. */
void SampleGallery::choose(const QString &key) {
    m_chosen = key;
    const auto *chosen = sample(key);
    m_details->setVisible(chosen);
    if (!chosen)
        return;
    const auto *type = m_types.type(chosen->type);
    if (chosen->origin == QLatin1String("builtin"))
        m_picture->setName(chosen->picture);
    else
        m_picture->setImage(m_shelf.pictures.value(chosen->picture));
    m_title->setText(chosen->title);
    m_description->setText(chosen->description);
    m_description->setVisible(!chosen->description.isEmpty());
    m_owner->setText(tr("By %1 · %2").arg(chosen->owner, type ? type->name : chosen->type));
    QStringList parts{tr("the parts and their settings")};
    for (const auto &one : chosen->includes)
        parts << (one == QLatin1String("plates")   ? tr("print plates")
                  : one == QLatin1String("pinMap") ? tr("the pin map")
                                                   : tr("copies of linked files"));
    m_includes->setText(tr("Includes %1").arg(QLocale().createSeparatedList(parts)));
    const bool waits = chosen->state == QLatin1String("waiting");
    m_state->setText(waits ? tr("Waiting for the admin's approval")
                     : chosen->state == QLatin1String("returned") ? tr("Returned: %1").arg(chosen->reason)
                                                                    : QString());
    m_state->setVisible(!m_state->text().isEmpty());
    m_review->setVisible(waits && m_shelf.admin && chosen->origin == QLatin1String("space"));
    m_reason->clear();
}

/** Approves the sample chosen, or returns it with the reason, on a thread beside the window, and reads again. */
void SampleGallery::change(const QString &what) {
    const auto *chosen = sample(m_chosen);
    if (!chosen)
        return;
    QJsonObject change{{QStringLiteral("do"), what}, {QStringLiteral("space"), m_settings.spaceFolder()}, {QStringLiteral("id"), chosen->id}};
    if (what == QLatin1String("return"))
        change.insert(QStringLiteral("reason"), m_reason->text().trimmed());
    m_changing.start(QJsonDocument(change).toJson(QJsonDocument::Compact));
}
