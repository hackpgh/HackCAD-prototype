#include "sketch_turning.h"

#include "project.h"
#include "step_edit.h"
#include "sketch_canvas.h"
#include "sketch_command.h"
#include "turned_parts.h"
#include "turning_picture.h"

#include <QJsonDocument>

#include <algorithm>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

SketchTurning::SketchTurning(Project &project, QObject *parent) : QObject(parent), m_project(project) {}

void SketchTurning::setSketch(const std::optional<SketchState> &sketch) {
    const auto wanted = sketch && TurningPicture::isFor(*sketch) ? sketch->id : QString();
    if (wanted.isEmpty() && !isOpen())
        return;
    if (std::exchange(m_sketch, wanted) != wanted) {
        m_square.clear();
        m_create.clear();
    }
    const auto isDrawn = [](const QJsonValue &one) { return !TurningPicture::isCentreLine(one.toObject()); };
    m_isEmpty = !isOpen() || std::none_of(sketch->entities.begin(), sketch->entities.end(), isDrawn);
    read();
}

void SketchTurning::read() {
    m_state = {};
    if (isOpen()) {
        QJsonObject more;
        if (const auto length = m_square.isEmpty() ? std::nullopt : lengthOf(m_square, m_create))
            more.insert(u"square"_s, *length);
        m_state = turned_parts::read(m_project, m_sketch, more);
        if (isTurned()) { // the step has it, and its own station counts
            const auto text = m_project.query(u"step_settings"_s, QJsonDocument(QJsonObject{{u"feature"_s, step()}}).toJson());
            const auto step = QJsonDocument::fromJson(text.value_or(QByteArray())).object();
            const auto settings = step["settings"_L1].toObject();
            m_square = settings.contains("square"_L1) ? settingText(m_project, settings, step["formulas"_L1].toObject(), u"square"_s) : QString();
            m_create.clear();
            if (!more.isEmpty())
                m_state = turned_parts::read(m_project, m_sketch);
        }
    }
    emit changed();
}

std::optional<double> SketchTurning::lengthOf(const QString &formula, const QList<NewParameter> &create) const {
    QJsonObject args{{u"formula"_s, bare(formula)}, {u"kind"_s, u"length"_s}, {u"owner"_s, m_sketch}};
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    const auto text = m_project.query(u"expression"_s, QJsonDocument(args).toJson());
    const auto value = QJsonDocument::fromJson(text.value_or(QByteArray()))["value"_L1];
    return value.isDouble() ? std::optional(value.toDouble()) : std::nullopt;
}

QString SketchTurning::problem() const {
    if (const auto why = m_state["problem"_L1].toString(); !why.isEmpty())
        return why; // such as a blank that is gone
    return faults().at(0)["says"_L1].toString();
}

QStringList SketchTurning::problems() const {
    QStringList all{problem()};
    for (const auto &fault : faults())
        all << fault["says"_L1].toString();
    all.removeAll(QString());
    all.removeDuplicates();
    return all;
}

QString SketchTurning::send(const QString &command, const QJsonObject &args) {
    return m_project.execute(commandText(command, args, newId())) ? QString() : m_project.problem();
}

// trace: R-WOOD-013.C5
QString SketchTurning::setSquare(const QString &formula, const QList<NewParameter> &create) {
    if (isTurned()) {
        QJsonObject args{{u"feature"_s, step()}};
        if (formula.isEmpty())
            args.insert(u"round"_s, true);
        else
            args.insert(u"square"_s, bare(formula));
        if (!create.isEmpty())
            args.insert(u"create"_s, createArgument(create));
        return send(u"edit_turning"_s, args); // which reads the state again
    }
    m_square = formula;
    m_create = create;
    read();
    return {};
}

// trace: R-WOOD-013.C4
QString SketchTurning::revolve() {
    if (!isOpen() || isTurned())
        return {};
    QJsonObject args{{u"sketch"_s, m_sketch}};
    if (!m_square.isEmpty())
        args.insert(u"square"_s, bare(m_square));
    if (!m_create.isEmpty())
        args.insert(u"create"_s, createArgument(m_create));
    return send(u"add_turning"_s, args);
}
