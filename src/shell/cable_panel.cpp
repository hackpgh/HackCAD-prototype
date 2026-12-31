#include "cable_panel.h"

#include "length_field.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "stock_facts.h"
#include "theme.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QPushButton>
#include <QVBoxLayout>

#include <array>
#include <cstddef>

using namespace Qt::StringLiterals;

namespace {

/** The first of a list for which something holds; empty for none. */
template <typename Holds> QJsonObject firstOf(const QJsonValue &list, const Holds &holds) {
    const auto all = list.toArray();
    for (const auto &one : all)
        if (holds(one))
            return one.toObject();
    return {};
}

QPushButton *buttonOf(const QString &name, const QString &text, const QString &tip) {
    auto *button = new QPushButton(text);
    button->setObjectName(name);
    button->setToolTip(tip);
    return button;
}

} // namespace

// trace: SCR-ELEC-06.E6, R-ELEC-037.C4
CablePanel::CablePanel(Project &project)
    : m_project(project), m_words(new WrappedLabel), m_facts(new WrappedLabel), m_thickness(new LengthField(project)), m_bend(new LengthField(project)),
      m_free(buttonOf(u"cableFree"_s, tr("Free cable"), tr("It hangs or bends on its own. The design check looks at both ends of the travel."))),
      m_chain(buttonOf(u"cableChain"_s, tr("Cable chain"), tr("A chain of links leads it. HackCAD works out how long the chain has to be."))),
      m_make(buttonOf(u"cableMake"_s, tr("Make a cable"), tr("Treats the wires between these two parts as one cable, so that its bends can be checked"))),
      m_remove(buttonOf(u"cableDelete"_s, tr("Delete cable"), tr("The wires in it stay"))),
      m_add(buttonOf(u"cableAddPoint"_s, tr("Add point"), tr("A place in the model that the cable goes through"))), m_pointRows(new QVBoxLayout) {
    auto *layout = operation_panel::panelLayout(*this);
    nameScreenPart(*this, "SCR-ELEC-06.E6"_L1, tr("Cable path"));
    layout->addWidget(operation_panel::headingOf(tr("Cable")));
    m_words->setObjectName(u"cableWords"_s);
    showsWordsFrom(*m_words, WordsFrom::data);
    layout->addWidget(m_words);
    auto *form = operation_panel::formOf(*new QWidget(this));
    m_thickness->setObjectName(u"cableThickness"_s);
    m_thickness->setAccessibleName(tr("Thickness"));
    m_thickness->explain(tr("How thick the cable is, with its sheath"));
    form->addRow(tr("Thickness"), m_thickness);
    m_bend->setObjectName(u"cableBend"_s);
    m_bend->setAccessibleName(tr("Smallest bend radius"));
    m_bend->explain(tr("From the data sheet of the cable. A cable that moves often needs a larger one than a cable that stays still."));
    m_bend->setPlaceholderText(tr("not known"));
    form->addRow(tr("Smallest bend"), m_bend);
    layout->addWidget(form->parentWidget());
    auto *ways = new QHBoxLayout;
    for (auto *button : {m_free, m_chain}) {
        button->setCheckable(true);
        ways->addWidget(button);
    }
    ways->addStretch(1);
    layout->addLayout(ways);
    layout->addWidget(m_make, 0, Qt::AlignLeft);
    m_facts->setObjectName(u"cableFacts"_s);
    showsWordsFrom(*m_facts, WordsFrom::data);
    layout->addWidget(m_facts);
    m_pointRows->setContentsMargins({});
    layout->addLayout(m_pointRows);
    layout->addWidget(m_add, 0, Qt::AlignLeft);
    layout->addWidget(m_remove, 0, Qt::AlignLeft);
    hide();

    connect(m_free, &QPushButton::clicked, this, [this] { travel(u"free"_s); });
    connect(m_chain, &QPushButton::clicked, this, [this] { travel(u"chain"_s); });
    connect(m_make, &QPushButton::clicked, this, [this] { travel({}); });
    connect(m_thickness, &LengthField::lengthChanged, this, [this](double length) { change(u"thickness"_s, length); });
    connect(m_bend, &LengthField::lengthChanged, this, [this](double length) { change(u"bend"_s, length); });
    connect(m_add, &QPushButton::clicked, this, &CablePanel::addPoint);
    connect(m_remove, &QPushButton::clicked, this, [this] { emit wanted(u"delete_cable"_s, {{u"cable"_s, m_cable.value("id"_L1)}}); });
}

void CablePanel::showList(const QJsonObject &list, const QJsonObject &row) {
    const auto before = m_cable.value("id"_L1).toString() + m_from + m_to;
    // the chosen connection counts first; without one, what is still to be answered
    m_question = row.isEmpty() ? list["questions"_L1][0].toObject() : firstOf(list["questions"_L1], [&row](const QJsonValue &one) {
        const auto cable = one["cable"_L1].toString();
        return cable.isEmpty() ? one["from"_L1] == row["from"_L1] && one["to"_L1] == row["to"_L1] : cable == row["cable"_L1].toString();
    });
    const auto id = row.isEmpty() ? m_question.value("cable"_L1).toString() : row["cable"_L1].toString();
    m_cable = id.isEmpty() ? QJsonObject() : firstOf(list["cables"_L1], [&id](const QJsonValue &one) { return one["id"_L1].toString() == id; });
    m_carrier = id.isEmpty() ? QJsonObject() : firstOf(list["chains"_L1], [&id](const QJsonValue &one) { return one["cables"_L1].toArray().contains(id); });
    const auto &ends = row.isEmpty() ? m_question : row;
    m_from = ends["from"_L1].toString();
    m_to = ends["to"_L1].toString();
    setVisible(!ends.isEmpty());
    if (m_cable.isEmpty()) {
        if (before != m_from + m_to) { // what was typed for the same wires stays
            m_thickness->showNone();
            m_bend->showNone();
        }
    } else {
        m_thickness->setLength(m_cable.value("thickness"_L1).toDouble());
        if (m_cable.value("bend"_L1).isDouble())
            m_bend->setLength(m_cable.value("bend"_L1).toDouble());
        else
            m_bend->showNone();
    }
    showWords();
    showPoints();
}

// trace: SCR-ELEC-06.S4, R-ELEC-037.C4, R-ELEC-037.C5
void CablePanel::showWords() {
    const bool isCable = !m_cable.isEmpty(), isAsked = !m_question.isEmpty();
    const auto way = m_cable.value("way"_L1).toString(), name = m_cable.value("name"_L1).toString();
    m_words->showText(isAsked ? tr("The %1 moves. How does its cable travel?").arg(m_question.value("moves"_L1).toString()) : name);
    m_free->setVisible(isAsked || isCable);
    m_chain->setVisible(isAsked || isCable);
    m_free->setChecked(way == "free"_L1);
    m_chain->setChecked(way == "chain"_L1);
    m_make->setVisible(!isCable && !isAsked);
    m_add->setVisible(isCable && m_cable.value("model_line"_L1).toArray().size() > 1);
    m_remove->setVisible(isCable);
    const auto length = [this](const QJsonValue &value) { return lengthWords(m_project, value.toDouble()); };
    QString facts;
    if (const auto problem = m_carrier.value("problem"_L1).toString(); !problem.isEmpty())
        facts = problem;
    else if (!m_carrier.isEmpty())
        facts = tr("Cable chain: %1 long, %2 links, bent to %3, for %4 of travel. The radius is a common size that HackCAD assumes. Check the length with the chain that you buy.")
                    .arg(length(m_carrier.value("length"_L1)), QString::number(m_carrier.value("links"_L1).toInt()), length(m_carrier.value("radius"_L1)), length(m_carrier.value("travel"_L1)));
    else if (m_cable.value("radius"_L1).isDouble())
        facts = tr("Its tightest bend is %1.").arg(length(m_cable.value("radius"_L1)));
    else if (isCable && m_cable.value("length"_L1).isNull())
        facts = tr("An end of it is not in the model yet.");
    m_facts->showText(facts);
}

/** One row of three fields for each point; they are few, and a list that is read again makes them anew. */
// trace: R-ELEC-037.C2
void CablePanel::showPoints() {
    if (m_points) {
        m_points->hide();
        m_points->deleteLater(); // this can come from one of its fields
    }
    m_points = new QWidget;
    auto *rows = operation_panel::panelLayout(*m_points);
    const auto points = m_cable.value("points"_L1).toArray();
    for (qsizetype i = 0; i < points.size(); ++i) {
        auto *row = new QHBoxLayout;
        const std::array axes{tr("X"), tr("Y"), tr("Z")};
        for (std::size_t axis = 0; axis < axes.size(); ++axis) {
            auto *field = new LengthField(m_project);
            field->setObjectName(u"cablePoint_%1_%2"_s.arg(i).arg(axis));
            field->setAccessibleName(tr("Point %1, %2").arg(i + 1).arg(axes[axis]));
            field->setLength(points[i][qsizetype(axis)].toDouble());
            row->addWidget(field, 1);
            connect(field, &LengthField::lengthChanged, this, [this, points, i, axis](double value) {
                auto moved = points;
                auto point = moved[i].toArray();
                point[qsizetype(axis)] = value;
                moved[i] = point;
                change(u"points"_s, moved);
            });
        }
        auto *remove = buttonOf(u"cablePointDelete_%1"_s.arg(i), tr("Delete"), {});
        remove->setAccessibleName(tr("Delete point %1").arg(i + 1));
        row->addWidget(remove);
        connect(remove, &QPushButton::clicked, this, [this, points, i] {
            auto fewer = points;
            fewer.removeAt(i);
            change(u"points"_s, fewer);
        });
        rows->addLayout(row);
    }
    m_points->setVisible(!points.isEmpty());
    m_pointRows->addWidget(m_points);
}

/** Halfway between the last point and the far end, from where it is moved. */
void CablePanel::addPoint() {
    auto points = m_cable.value("points"_L1).toArray();
    const auto line = m_cable.value("model_line"_L1).toArray();
    const auto last = points.isEmpty() ? line.first() : points.last(), end = line.last();
    QJsonArray middle;
    for (int axis = 0; axis < 3; ++axis)
        middle << (last[axis].toDouble() + end[axis].toDouble()) / 2;
    points << middle;
    change(u"points"_s, points);
}

void CablePanel::travel(const QString &way) {
    m_thickness->read(); // a button can be pressed while a field has the keys
    m_bend->read();
    if (!m_cable.isEmpty()) {
        change(u"way"_s, way);
        return;
    }
    if (m_thickness->length() <= 0) {
        showWords(); // the button that was clicked is not on
        emit told(tr("Type how thick the cable is first."));
        return;
    }
    emit wanted(u"add_cable"_s, {{u"from"_s, m_from},
                                 {u"to"_s, m_to},
                                 {u"thickness"_s, m_thickness->length()},
                                 {u"bend"_s, m_bend->length() > 0 ? QJsonValue(m_bend->length()) : QJsonValue()},
                                 {u"way"_s, way}});
    showWords(); // it can be refused
}

/** Changes one thing of the cable; without one the field only keeps what was typed. */
void CablePanel::change(const QString &key, const QJsonValue &value) {
    if (m_cable.isEmpty())
        return;
    emit wanted(u"edit_cable"_s, {{u"cable"_s, m_cable.value("id"_L1)}, {key, value}});
    showWords();
}
