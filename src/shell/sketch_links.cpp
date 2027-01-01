#include "sketch_links.h"

#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "selection.h"
#include "sketch_command.h"
#include "theme.h"
#include "timeline.h"
#include "translations.h"

#include <QAction>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>

using namespace Qt::StringLiterals;

SourceLink readLink(const QJsonObject &link) {
    return {.sketch = link[u"sketch"].toString(),
            .name = link[u"name"].toString(),
            .partName = link[u"partName"].toString(),
            .root = link[u"root"].toString(),
            .problem = link[u"problem"].toString(),
            .placement = link[u"placement"].toObject()};
}

SourceLink linkOf(const Project &project, const QString &sketch) {
    const auto parts = project.history();
    for (const auto &part : *parts)
        for (const auto &step : part.steps)
            if (step.id == sketch)
                return step.link;
    return {};
}

QString linkWords(const SourceLink &link) {
    return link.partName.isEmpty() ? SketchLinks::tr("Linked · %1").arg(link.name) : SketchLinks::tr("Linked · %1 in %2").arg(link.name, link.partName);
}

QString linkSpoken(const SourceLink &link) {
    const auto source = link.partName.isEmpty() ? SketchLinks::tr("Linked sketch, source %1").arg(link.name)
                                                : SketchLinks::tr("Linked sketch, source %1 in %2").arg(link.name, link.partName);
    return link.problem.isEmpty() ? source : SketchLinks::tr("%1. It keeps its last shape: %2").arg(source, link.problem);
}

LinkedBy linkedBy(const Project &project, const QString &sketch, const QString &except) {
    LinkedBy found;
    const auto view = project.query(QStringLiteral("sketches"));
    for (const auto &value : QJsonDocument::fromJson(view.value_or(QByteArray())).object()[u"sketches"].toArray()) {
        const auto one = value.toObject();
        if (one[u"id"].toString() != sketch)
            continue;
        const auto by = one[u"linkedBy"].toObject();
        for (const auto &id : by[u"sketches"].toArray())
            found.sketches << id.toString();
        for (const auto &part : by[u"parts"].toArray())
            if (except.isEmpty() || part.toObject()[u"id"].toString() != except)
                found.parts << part.toObject()[u"name"].toString();
    }
    return found;
}

void drawChain(QPainter &painter, const QRectF &place, const QColor &colour) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(colour, qMax(1.0, place.height() / 7)));
    painter.setBrush(Qt::NoBrush);
    const double w = place.width() * 0.6, h = place.height() * 0.6;
    painter.drawRoundedRect(QRectF(place.left(), place.top(), w, h), h / 2, h / 2);
    painter.drawRoundedRect(QRectF(place.right() - w, place.bottom() - h, w, h), h / 2, h / 2);
    painter.restore();
}

namespace {

/** Asks SCR-SKETCH-06.S4 about what is deleted; `sketches` are the names of the sources that go. */
bool ask(QWidget *parent, const QString &what, const QString &question, const QString &sketches, const LinkedBy &linked, const QStringList &others) {
    QMessageBox box(QMessageBox::Question, SketchLinks::tr("Delete %1").arg(what), question, QMessageBox::Cancel, parent);
    box.setObjectName(QStringLiteral("SCR-SKETCH-06.S4"));
    showsWordsFrom(box, WordsFrom::data); // the names of the sketch, the parts and the steps
    auto text = SketchLinks::tr("%1. Their sketches keep their shape and no longer follow %2.").arg(linked.parts.join(u", "_s), sketches);
    if (!others.isEmpty())
        text += u'\n' + SketchLinks::tr("Not built without it: %1").arg(others.join(u", "_s));
    box.setInformativeText(text);
    auto *unlink = box.addButton(SketchLinks::tr("Unlink all and delete"), QMessageBox::DestructiveRole);
    unlink->setObjectName(QStringLiteral("unlinkAll"));
    box.setDefaultButton(QMessageBox::Cancel);
    box.exec();
    return box.clickedButton() == unlink;
}

} // namespace

bool askUnlinkAll(QWidget *parent, const QString &name, const LinkedBy &linked, const QStringList &others) {
    const auto parts = linked.parts.size();
    return ask(parent, name, parts == 1 ? SketchLinks::tr("1 part links to this sketch") : SketchLinks::tr("%1 parts link to this sketch").arg(parts), name,
               linked, others);
}

bool mayGoWith(QWidget *parent, const Project &project, const QString &what, const QStringList &sketches, const QString &part) {
    LinkedBy all;
    QStringList sources;
    const auto parts = project.history();
    for (const auto &held : *parts)
        for (const auto &step : held.steps) {
            if (step.type != u"sketch" || !sketches.contains(step.id))
                continue;
            const auto linked = linkedBy(project, step.id, part);
            if (linked.parts.isEmpty())
                continue;
            sources << step.name;
            all.parts << linked.parts;
        }
    all.parts.removeDuplicates();
    if (all.parts.isEmpty())
        return true;
    const auto question = all.parts.size() == 1 ? SketchLinks::tr("1 part links to a sketch that is deleted with %1").arg(what)
                                                : SketchLinks::tr("%1 parts link to a sketch that is deleted with %2").arg(QString::number(all.parts.size()), what);
    return ask(parent, what, question, sources.join(u", "_s), all, {});
}

bool mayDeletePart(QWidget *parent, const Project &project, const QString &part) {
    QStringList sketches;
    const auto parts = project.history();
    for (const auto &held : *parts)
        if (held.id == part)
            for (const auto &step : held.steps)
                sketches << step.id;
    for (const auto &one : project.parts())
        if (one.id == part)
            return mayGoWith(parent, project, one.name, sketches, part);
    return true;
}

SourceBanner::SourceBanner(QWidget *parent) : QFrame(parent), m_text(new QLabel) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-07.E3"), tr("Parts that change with this sketch"));
    setFrameShape(QFrame::StyledPanel);
    setBackgroundRole(QPalette::Base);
    setAutoFillBackground(true);
    m_text->setObjectName(QStringLiteral("changesAffect"));
    m_text->setWordWrap(true);
    auto bold = m_text->font();
    bold.setBold(true);
    m_text->setFont(bold);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 8, 4, 8, 4);
    layout->addWidget(m_text, 1);
    hide();
}

void SourceBanner::showParts(const QStringList &parts) {
    if (!parts.isEmpty()) {
        m_text->setText(parts.size() == 1 ? tr("Changes affect 1 part") : tr("Changes affect %1 parts").arg(parts.size()));
        const auto names = parts.join(u", "_s);
        showsWordsFrom(*this, WordsFrom::data); // the names of the parts
        setToolTip(names.toHtmlEscaped());
        setAccessibleDescription(names);
    }
    setVisible(!parts.isEmpty());
}

SketchLinks::SketchLinks(Project &project, Selection &selection, QObject *parent)
    : QObject(parent), m_project(project), m_selection(selection) {}

void SketchLinks::addTo(QMenu &menu, const QString &sketch) {
    const auto link = linkOf(m_project, sketch);
    if (!link)
        return;
    const auto later = [this](auto &&does) { return [this, does] { QTimer::singleShot(0, this, does); }; }; // not while the menu closes
    auto *source = menu.addAction(tr("Go to its source"), this, later([this, sketch] { goToSource(sketch); }));
    source->setObjectName(QStringLiteral("goToSource"));
    source->setToolTip(linkWords(link));
    source->setEnabled(!link.root.isEmpty());
    auto *place = menu.addAction(tr("Place again…"), this, later([this, sketch] { emit placeWanted(sketch); }));
    place->setObjectName(QStringLiteral("placeAgain"));
    place->setToolTip(tr("Move, turn or mirror it on its face"));
    auto *unlink = menu.addAction(tr("Unlink"), this, later([this, sketch] { this->unlink(sketch); }));
    unlink->setObjectName(QStringLiteral("SCR-SKETCH-07.E2"));
    unlink->setToolTip(tr("Makes it a sketch of its own, which no longer changes with its source"));
}

void SketchLinks::goToSource(const QString &sketch) {
    if (const auto link = linkOf(m_project, sketch); link)
        m_selection.set({{link.sketch.toStdString(), render::Kind::body, 0}});
}

void SketchLinks::unlink(const QString &sketch) {
    m_project.execute(commandText(QStringLiteral("unlink_sketch"), {{QStringLiteral("feature"), sketch}}, newId()));
}

QToolButton *SketchLinks::chip(const QString &sketch, const SourceLink &link) {
    auto *chip = new QToolButton;
    chip->setObjectName(QStringLiteral("sourceChip"));
    chip->setAccessibleName(linkSpoken(link));
    chip->setFocusPolicy(Qt::NoFocus); // the keys stay with the rows, whose menu has the same entries
    chip->setAutoRaise(true);
    showsWordsFrom(*chip, WordsFrom::data); // the names of the source and its part
    const auto side = scaled(12);
    const auto ratio = chip->devicePixelRatioF();
    QPixmap picture(QSize(side, side) * ratio);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    const auto colour = link.problem.isEmpty() ? chip->palette().color(QPalette::Highlight) : wrongColour(chip->palette());
    {
        QPainter painter(&picture);
        drawChain(painter, QRectF(1, side * 0.2, side - 2, side * 0.6), colour);
    }
    chip->setIcon(QIcon(picture));
    chip->setProperty("broken", !link.problem.isEmpty()); // for the tests
    chip->setToolTip((link.problem.isEmpty() ? tr("%1. Click to go to its source.").arg(linkWords(link))
                                             : tr("%1. It keeps its last shape: %2").arg(linkWords(link), link.problem))
                         .toHtmlEscaped());
    connect(chip, &QToolButton::clicked, this, [this, sketch] { QTimer::singleShot(0, this, [this, sketch] { goToSource(sketch); }); });
    return chip;
}
