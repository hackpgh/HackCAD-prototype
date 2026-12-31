#include "library_details.h"

#include "interface_scale.h"
#include "length_field.h"
#include "library_insert.h"
#include "library_space.h"
#include "lock.h"
#include "overlay_use.h"
#include "screen_part.h"
#include "seen_from.h"
#include "translations.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

namespace {

/** Where the dimensions come from, as the file says it; never a link, since a file with one is not read (R-LIB-001 C3, UXR-LIB-001 C1). */
QString sourceText(const LibraryParts::Part &part) {
    const auto source = part.sourceStated ? LibraryDetails::tr("Dimensions from %1").arg(part.source) : LibraryDetails::tr("Source not stated");
    return part.boardVersion.isEmpty() ? source : LibraryDetails::tr("Board version: %1").arg(part.boardVersion) + QLatin1Char('\n') + source;
}

QString holesText(int count) { return count == 1 ? LibraryDetails::tr("1 hole") : LibraryDetails::tr("%n holes", nullptr, count); }

/** The diameter of the circle on which all screw holes are; 0 when they are not on one about the bit. */
double boltCircle(const QList<QPointF> &holes) {
    const auto radius = [](const QPointF &at) { return std::hypot(at.x(), at.y()); };
    const double first = holes.isEmpty() ? 0 : radius(holes.front());
    return holes.size() > 1 && std::ranges::all_of(holes, [&](const QPointF &at) { return std::abs(radius(at) - first) < 0.01; }) ? 2 * first : 0;
}

} // namespace

QString LibraryDetails::cardLine(const Project &project, const LibraryParts::Part &part) {
    if (!part.sizes.isEmpty())
        return part.shownSize;
    if (!part.holes.isEmpty())
        return tr("%1 · %2").arg(part.screw.isEmpty() ? exactLength(project, part.hole) : part.screw, holesText(int(part.holes.size())));
    return part.opening > 0 ? tr("Opening %1").arg(exactLength(project, part.opening)) : tr("One size");
}

LibraryDetails::LibraryDetails(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_name(new QLabel), m_picture(new QLabel), m_source(new QLabel), m_check(new QLabel), m_router(new QLabel), m_sizes(new QComboBox),
      m_mode(new QComboBox), m_sizeRow(new QFormLayout), m_settings(new QFormLayout), m_explanation(new QLabel), m_insert(new QPushButton(tr("Insert"))),
      m_bringBack(new QPushButton), m_owner(new QLabel), m_suggest(new QPushButton(tr("Suggest change"))), m_send(new QPushButton(tr("Send"))),
      m_ownerLine(new QWidget), m_suggestion(new QWidget), m_suggestText(new QPlainTextEdit), m_copy(new QComboBox),
      m_insertAs(new QWidget), m_shape(nullptr), m_seen(new SeenFrom(project)) {
    nameScreenPart(*this, QLatin1StringView("SCR-LIB-01.E4"), tr("Part details"));
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    auto *back = new QPushButton(tr("Back to the parts"));
    back->setObjectName(QStringLiteral("libraryBack"));
    connect(back, &QPushButton::clicked, this, &LibraryDetails::closed);
    layout->addWidget(back, 0, Qt::AlignLeft);

    auto font = m_name->font();
    font.setBold(true);
    m_name->setFont(font);
    m_name->setWordWrap(true);
    m_name->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_name);
    showsWordsFrom(*m_name, WordsFrom::data);
    m_picture->setObjectName(QStringLiteral("libraryPicture"));
    m_picture->setAlignment(Qt::AlignCenter);
    setScaledFixedSize(*m_picture, {180, 116});
    layout->addWidget(m_picture, 0, Qt::AlignHCenter);

    m_sizes->setObjectName(QStringLiteral("librarySize"));
    m_sizes->setAccessibleName(tr("Size"));
    showsWordsFrom(*m_sizes, WordsFrom::data);
    m_sizeRow->addRow(tr("Size:"), m_sizes);
    connect(m_sizes, &QComboBox::currentIndexChanged, this, [this] {
        if (!m_sketch.isEmpty())
            m_choices.insert(m_id, {.size = size(), .side = m_seen->side(), .inner = m_seen->inner()});
        showSize();
        emit pictureWanted(m_id, size());
    });
    layout->addLayout(m_sizeRow);
    m_router->setObjectName(QStringLiteral("routerPattern"));
    m_router->setWordWrap(true);
    m_router->setTextInteractionFlags(Qt::TextSelectableByMouse);
    connect(&project, &Project::unitsChanged, this, &LibraryDetails::showRouter);
    layout->addWidget(m_router);
    layout->addLayout(m_settings);

    auto *insertForm = new QFormLayout;
    m_mode->setObjectName(QStringLiteral("libraryMode"));
    m_mode->setAccessibleName(tr("Insert as"));
    connect(m_mode, &QComboBox::currentIndexChanged, this, &LibraryDetails::showMode);
    insertForm->addRow(tr("Insert as:"), m_mode);
    m_explanation->setObjectName(QStringLiteral("libraryModeLine"));
    m_explanation->setWordWrap(true);
    m_explanation->setForegroundRole(QPalette::PlaceholderText);
    insertForm->addRow(m_explanation); // one line under the choice (SCR-LIB-02 E3)
    insertForm->setContentsMargins(0, 0, 0, 0);
    nameScreenPart(*m_insertAs, QLatin1StringView("SCR-LIB-02.E3"), tr("Insert as"));
    m_insertAs->setLayout(insertForm);
    layout->addWidget(m_insertAs);
    m_shape = makeShape();
    layout->addWidget(m_shape);
    m_insert->setObjectName(QStringLiteral("libraryInsert"));
    connect(m_insert, &QPushButton::clicked, this, [this] { emit insertWanted(insertion()); });
    layout->addWidget(m_insert, 0, Qt::AlignRight);
    m_bringBack->setObjectName(QStringLiteral("libraryBringBack"));
    m_bringBack->setToolTip(tr("Puts the version before this one back on the shelf; this one is kept too"));
    connect(m_bringBack, &QPushButton::clicked, this, [this] {
        if (const auto version = earlierVersion(); !version.isEmpty())
            emit bringBackWanted(m_id, version);
    });
    layout->addWidget(m_bringBack, 0, Qt::AlignRight);
    layout->addWidget(makeOwner());

    m_source->setObjectName(QStringLiteral("librarySource"));
    m_source->setWordWrap(true);
    m_source->setTextFormat(Qt::PlainText);
    m_source->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_source);
    nameScreenPart(*m_check, QLatin1StringView("SCR-LIB-01.E5"), tr("Check note"));
    m_check->setText(tr("Check against the maker's datasheet before you cut."));
    m_check->setWordWrap(true);
    m_check->setForegroundRole(QPalette::PlaceholderText);
    layout->addWidget(m_check);
    layout->addStretch(1);
}

QWidget *LibraryDetails::makeShape() {
    auto *shape = new QWidget;
    nameScreenPart(*shape, QLatin1StringView("SCR-LIB-01.E9"), tr("Shape for the sketch"));
    auto *layout = new QVBoxLayout(shape);
    setScaledMargins(*layout, 0);
    layout->addWidget(m_seen);
    auto *add = new QPushButton(tr("Add to this sketch"));
    add->setObjectName(QStringLiteral("addShape"));
    add->setToolTip(tr("Copies the lines into the sketch, to edit and to cut with"));
    auto *reference = new QPushButton(tr("Show as reference"));
    reference->setObjectName(QStringLiteral("referenceShape"));
    reference->setToolTip(tr("Shows the lines to line up with; they are never part of the sketch"));
    for (const auto &[button, use] : {std::pair{add, OverlayUse::add}, std::pair{reference, OverlayUse::reference}}) {
        layout->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, use = use] {
            if (const auto chosen = m_seen->shape())
                emit shapeWanted(*chosen, use);
        });
    }
    auto *line = new QLabel(tr("Only its shape comes in, the part is not added to the project"));
    line->setObjectName(QStringLiteral("shapeLine"));
    line->setWordWrap(true);
    line->setForegroundRole(QPalette::PlaceholderText);
    layout->addWidget(line);
    const auto follow = [this, add, reference] {
        const bool isKnown = m_seen->shape().has_value();
        add->setEnabled(isKnown);
        reference->setEnabled(isKnown);
    };
    follow();
    connect(m_seen, &SeenFrom::changed, this, follow);
    connect(m_seen, &SeenFrom::chosen, this, [this] {
        m_choices.insert(m_id, {.size = size(), .side = m_seen->side(), .inner = m_seen->inner()});
    });
    shape->hide();
    return shape;
}

void LibraryDetails::setSketch(const QString &sketch) {
    if (sketch == m_sketch)
        return;
    const bool wasOpen = !m_sketch.isEmpty();
    m_sketch = sketch;
    m_choices.clear();
    m_insertAs->setVisible(sketch.isEmpty());
    m_insert->setVisible(sketch.isEmpty());
    m_shape->setVisible(!sketch.isEmpty());
    if (sketch.isEmpty())
        m_seen->forget();
    if (wasOpen && !m_id.isEmpty()) {
        showPart(m_parts, m_id); // as it is at first
        emit pictureWanted(m_id, size());
    } else {
        askShape();
    }
}

ShapeChoice LibraryDetails::shapeChoice(const QString &part) const { return m_choices.value(part); }

void LibraryDetails::rememberShape(const QString &part, const ShapeChoice &choice) {
    m_choices.insert(part, choice);
    if (part == m_id)
        askShape();
}

void LibraryDetails::askShape() {
    if (m_sketch.isEmpty() || !m_parts || !m_parts->part(m_id))
        return;
    auto args = LibraryInsert::arguments(*m_parts, insertion());
    args.remove(QStringLiteral("as")); // nothing is inserted
    const auto choice = shapeChoice(m_id);
    m_seen->ask(m_sketch, args, choice.side, choice.inner);
}

void LibraryDetails::showPart(std::shared_ptr<const LibraryParts> parts, const QString &id) {
    m_parts = std::move(parts);
    if (m_id != id)
        m_suggestion->hide(); // a suggestion is to one part
    m_id = id; // not std::exchange: the rail passes part(), which is m_id itself

    const auto *part = m_parts ? m_parts->part(id) : nullptr;
    if (!part)
        return;
    m_name->setText(part->name);
    m_picture->clear();
    {
        const QSignalBlocker quiet(m_sizes);
        m_sizes->clear();
        m_sizes->addItems(part->sizes);
        const auto last = shapeChoice(id).size;
        m_sizes->setCurrentText(part->sizes.contains(last) ? last : part->shownSize);
        m_sizes->setEnabled(part->sizes.size() > 1);
        m_sizeRow->setRowVisible(m_sizes, !part->sizes.isEmpty());
    }
    showRouter();
    const auto earlier = earlierVersion();
    m_bringBack->setVisible(!earlier.isEmpty());
    m_bringBack->setText(tr("Bring back version %1").arg(earlier));
    showOwner(*part);
    m_source->setText(sourceText(*part));
    m_source->setToolTip(part->sourceStated ? part->source : QString());
    m_bought = part->bought;
    m_stands = part->foot.has_value();
    m_cut = part->process == QLatin1String("cut");
    m_check->setVisible(m_bought || m_cut);
    m_check->setText(part->isModule ? tr("Boards with this name differ between makers. Measure yours.") : tr("Check against the maker's datasheet before you cut."));
    {
        const QSignalBlocker quiet(m_mode);
        m_mode->clear();
        m_mode->addItem(tr("Reference"), QStringLiteral("reference"));
        if (!part->machine) { // a machine is a Reference only (R-LIB-012 C1)
            m_mode->addItem(tr("Part"), QStringLiteral("part"));
            m_mode->addItem(tr("Footprint"), QStringLiteral("footprint"));
            if (part->mount)
                m_mode->addItem(part->foot ? tr("Part + standoffs") : tr("Part + mount"), QStringLiteral("mount"));
        }
        m_mode->setEnabled(m_mode->count() > 1);
        m_mode->setCurrentIndex(std::max(0, m_mode->findData(part->mode))); // preset as the part says (R-LIB-004 C4)
    }
    showMode();
    showSize();
}

/** The screw, the holes and the opening of a router base or an insert plate, each on a line (R-LIB-016 C1). */
void LibraryDetails::showRouter() {
    const auto *part = m_parts ? m_parts->part(m_id) : nullptr;
    QStringList lines;
    if (part && !part->screw.isEmpty())
        lines << tr("Screw: %1").arg(part->screw);
    if (part && !part->holes.isEmpty()) {
        lines << tr("%1 of %2").arg(holesText(int(part->holes.size())), exactLength(m_project, part->hole));
        if (const double circle = boltCircle(part->holes); circle > 0)
            lines << tr("Bolt circle: %1").arg(exactLength(m_project, circle));
    }
    if (part && part->opening > 0)
        lines << tr("Centre opening: %1").arg(exactLength(m_project, part->opening));
    m_router->setText(lines.join(u'\n'));
    m_router->setVisible(!lines.isEmpty());
}

QWidget *LibraryDetails::makeOwner() {
    auto *owner = new QWidget;
    auto *rows = new QVBoxLayout(owner);
    setScaledMargins(*rows, 0);
    nameScreenPart(*m_ownerLine, QLatin1StringView("SCR-LIB-01.E6"), tr("Owner"));
    auto *line = new QHBoxLayout(m_ownerLine);
    setScaledMargins(*line, 0);
    m_owner->setObjectName(QStringLiteral("libraryOwner"));
    m_owner->setWordWrap(true);
    m_owner->setTextFormat(Qt::PlainText);
    showsWordsFrom(*m_owner, WordsFrom::data);
    line->addWidget(m_owner, 1);
    m_suggest->setObjectName(QStringLiteral("librarySuggest"));
    connect(m_suggest, &QPushButton::clicked, this, [this] {
        m_suggestion->show();
        m_suggest->setEnabled(false);
        m_suggestText->setFocus();
    });
    line->addWidget(m_suggest);
    rows->addWidget(m_ownerLine);

    // What is suggested: a text for the owner, and a part of the open project as the changed copy if there is one (R-LIB-010 C2).
    m_suggestion->setObjectName(QStringLiteral("librarySuggestion"));
    auto *form = new QFormLayout(m_suggestion);
    form->setContentsMargins(0, 0, 0, 0);
    m_suggestText->setObjectName(QStringLiteral("suggestText"));
    m_suggestText->setAccessibleName(tr("Suggestion"));
    m_suggestText->setPlaceholderText(tr("What should change, and why"));
    m_suggestText->setTabChangesFocus(true);
    setScaledMinimumSize(*m_suggestText, {0, 60});
    showsWordsFrom(*m_suggestText, WordsFrom::data);
    connect(m_suggestText, &QPlainTextEdit::textChanged, this, [this] { m_send->setEnabled(!m_suggestText->toPlainText().trimmed().isEmpty()); });
    form->addRow(m_suggestText);
    m_copy->setObjectName(QStringLiteral("suggestCopy"));
    m_copy->setToolTip(tr("A part of the open project that shows the change; the owner can open it with Take over"));
    showsWordsFrom(*m_copy, WordsFrom::data);
    form->addRow(tr("Changed copy:"), m_copy);
    auto *buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto *cancel = new QPushButton(tr("Cancel"));
    connect(cancel, &QPushButton::clicked, this, [this] {
        m_suggestion->hide();
        m_suggest->setEnabled(true);
    });
    buttons->addWidget(cancel);
    m_send->setObjectName(QStringLiteral("suggestSend"));
    m_send->setEnabled(false);
    connect(m_send, &QPushButton::clicked, this, [this] {
        emit suggestWanted(m_id, m_suggestText->toPlainText().trimmed(), m_copy->currentData().toString());
        m_suggestText->clear();
        m_suggestion->hide();
        m_suggest->setEnabled(true);
    });
    buttons->addWidget(m_send);
    form->addRow(buttons);
    m_suggestion->hide();
    rows->addWidget(m_suggestion);
    setProjectParts({});
    return owner;
}

void LibraryDetails::setProjectParts(const QList<QPair<QString, QString>> &parts) {
    const auto chosen = m_copy->currentData().toString();
    m_copy->clear();
    m_copy->addItem(tr("None"), QString());
    for (const auto &[id, name] : parts)
        m_copy->addItem(name, id);
    m_copy->setCurrentIndex(std::max(0, m_copy->findData(chosen)));
}

void LibraryDetails::showOwner(const LibraryParts::Part &part) {
    const bool shared = part.origin == QLatin1String("space");
    m_ownerLine->setVisible(shared);
    if (!shared)
        m_suggestion->hide();
    const auto owner = part.owner.trimmed();
    m_owner->setText(owner.isEmpty() ? tr("Shared by a member of the space") : tr("Shared by %1").arg(owner));
    QString why;
    if (owner.isEmpty())
        why = tr("The part's file does not name its owner, so nobody would read a suggestion");
    else if (owner == LibrarySpace::who().trimmed())
        why = tr("It is your own part: change it and publish it again");
    m_suggest->setEnabled(why.isEmpty() && m_suggestion->isHidden());
    m_suggest->setToolTip(why.isEmpty() ? tr("Send %1 a suggestion, with a changed copy if you made one").arg(owner) : why);
}

QString LibraryDetails::earlierVersion() const {
    const auto *part = m_parts ? m_parts->part(m_id) : nullptr;
    if (!part || !m_parts->space().admin || part->origin != QLatin1String("space"))
        return {};
    auto earlier = m_parts->space().earlier.value(m_id);
    earlier.removeAll(part->version);
    return earlier.isEmpty() ? QString() : earlier.last();
}

QString LibraryDetails::size() const { return m_sizes->currentText(); }

void LibraryDetails::setPicture(const QString &id, const QString &size, const QImage &picture) {
    if (id != m_id || size != this->size())
        return;
    if (picture.isNull()) {
        m_picture->setText(tr("No picture: the part does not build in this size"));
        return;
    }
    m_picture->setPixmap(QPixmap::fromImage(picture));
}

void LibraryDetails::setInsertable(bool insertable) {
    m_insert->setEnabled(insertable);
    m_insert->setToolTip(insertable ? tr("Puts the part into the model, on a part of its own; or drag its picture onto a face")
                                    : tr("Open or start a project to insert parts into it"));
}

QString LibraryDetails::explanation(const QString &mode, bool bought, bool cut, bool stands) {
    if (mode == QLatin1String("reference"))
        return tr("Reference: shows the part to model around it · not in the parts list, not exported");
    if (mode == QLatin1String("footprint"))
        return tr("Footprint: cuts its holes into the part it sits on · in the parts list, not exported");
    if (mode == QLatin1String("mount"))
        return stands ? tr("Part + standoffs: adds a standoff under each hole, as a step of its own that can be changed · in the parts list, not exported")
                      : tr("Part + mount: cuts its holes and adds what holds it, as a step of its own that can be changed · in the parts list, not exported");
    if (bought)
        return tr("Part: a body of its own, bought · in the parts list, not exported");
    return cut ? tr("Part: a body of its own, cut to length · in the parts list and exported")
               : tr("Part: a body of its own · in the parts list and exported");
}

void LibraryDetails::showMode() { m_explanation->setText(explanation(m_mode->currentData().toString(), m_bought, m_cut, m_stands)); }

LibraryInsertion LibraryDetails::insertion() const {
    LibraryInsertion chosen{.part = m_id, .size = size(), .mode = m_mode->currentData().toString(), .settings = {}};
    for (auto field = m_fields.constBegin(); field != m_fields.constEnd(); ++field)
        if (const auto text = field.value()->text().trimmed(); !text.isEmpty() && text != m_shown.value(field.key()))
            chosen.settings.insert(field.key(), text);
    return chosen;
}

void LibraryDetails::showSize() {
    while (m_settings->rowCount() > 0)
        m_settings->removeRow(0);
    m_fields.clear();
    m_shown.clear();
    if (!m_parts)
        return;
    for (const auto &setting : m_parts->settings(m_id, size())) {
        if (setting.isLocked) { // shown with a lock (SCR-LIB-02 E2)
            auto *value = new QLabel(setting.text);
            value->setTextInteractionFlags(Qt::TextSelectableByMouse);
            auto *row = new QHBoxLayout;
            auto *lock = new QLabel;
            lock->setPixmap(lockIcon(*this).pixmap(scaled(12)));
            lock->setToolTip(tr("Locked: the part keeps this setting as it is"));
            row->addWidget(lock);
            row->addWidget(value, 1);
            m_settings->addRow(tr("%1:").arg(setting.name), row);
            continue;
        }
        auto *value = new QLineEdit(setting.text);
        value->setAccessibleName(setting.name);
        showsWordsFrom(*value, WordsFrom::data);
        m_fields.insert(setting.name, value);
        m_shown.insert(setting.name, setting.text);
        m_settings->addRow(tr("%1:").arg(setting.name), value);
        connect(value, &QLineEdit::textChanged, this, &LibraryDetails::askShape);
    }
    askShape();
}
