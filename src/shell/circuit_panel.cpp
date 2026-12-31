#include "circuit_panel.h"

#include "interface_scale.h"
#include "titled_column.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonValue>
#include <QLabel>
#include <QLayoutItem>
#include <QStringList>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

/** An entry of a list by one of its fields; an empty one when there is none. */
QJsonObject entryOf(const QJsonValue &list, QStringView field, const QString &wanted) {
    const auto all = list.toArray();
    for (const auto &one : all)
        if (one.toObject()[field].toString() == wanted)
            return one.toObject();
    return {};
}

} // namespace

CircuitPanel::CircuitPanel() : m_title(new QLabel) {
    setObjectName(u"circuitPanel"_s);
    auto *layout = titledColumn(*this, *m_title, u"circuitTitle"_s);
    m_title->setWordWrap(true);
    m_title->setTextFormat(Qt::PlainText);
    m_rows = new QVBoxLayout;
    setScaledSpacing(*m_rows, 2);
    layout->addLayout(m_rows);
}

// trace: UXR-ELEC-001.C2
void CircuitPanel::tell(const CircuitMark &mark, const QJsonObject &circuit, const QList<QPair<QString, QJsonObject>> &boards) {
    const auto before = m_told;
    m_told.clear();
    if (!mark.part.isEmpty())
        tellPart(mark.part, circuit, boards);
    else if (!mark.net.isEmpty())
        tellNet(mark, circuit);
    else
        m_told << tr("Circuit") << tr("Click a part or a line. It lights up in every view and in the model tree, and its connections are listed here.");
    if (m_told == before)
        return;
    m_title->setText(m_told.first());
    while (auto *item = m_rows->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (const auto &words : m_told.mid(1)) {
        auto *row = new QLabel(words);
        row->setObjectName(u"circuitRow"_s);
        row->setTextFormat(Qt::PlainText);
        row->setWordWrap(true);
        m_rows->addWidget(row);
    }
}

void CircuitPanel::tellPart(const QString &part, const QJsonObject &circuit, const QList<QPair<QString, QJsonObject>> &boards) {
    const auto found = entryOf(circuit[u"parts"], u"designator", part);
    const auto value = found[u"value"].toString();
    m_told << (value.isEmpty() ? part : tr("%1 · %2", "a part and its value").arg(part, value));
    QHash<QString, QString> nets; // by pin
    const auto all = circuit[u"nets"].toArray();
    for (const auto &net : all) {
        const auto pins = net[u"pins"].toArray();
        for (const auto &pin : pins)
            nets.insert(pin.toString(), net[u"shown"].toString());
    }
    const auto pins = found[u"pins"].toArray();
    for (const auto &pin : pins) {
        const auto number = pin[u"number"].toString(), name = pin[u"name"].toString();
        const auto net = nets.value(part + u'.' + number);
        const auto called = name.isEmpty() || name == number ? tr("Pin %1").arg(number) : tr("Pin %1 (%2)").arg(number, name);
        m_told << (net.isEmpty() ? tr("%1: not connected").arg(called) : tr("%1: net %2").arg(called, net));
    }
    for (const auto &[board, contents] : boards) {
        const auto placed = entryOf(contents[u"parts"], u"part", part);
        if (placed.isEmpty()) {
            m_told << tr("%1: %2 is not on this board").arg(board, part);
            continue;
        }
        QStringList holes;
        const auto legs = placed[u"legs"].toArray();
        for (const auto &leg : legs)
            holes << leg[u"hole"].toString();
        if (!holes.isEmpty())
            m_told << tr("%1: %2", "a board and the holes of a part").arg(board, holes.join(u", "_s));
    }
}

void CircuitPanel::tellNet(const CircuitMark &mark, const QJsonObject &circuit) {
    const auto net = entryOf(circuit[u"nets"], u"id", mark.net);
    m_told << tr("Net %1").arg(net[u"shown"].toString());
    if (mark.pins.size() == 2)
        m_told << tr("The connection between %1 and %2").arg(mark.pins.first(), mark.pins.last());
    QStringList pins;
    const auto joined = net[u"pins"].toArray();
    for (const auto &pin : joined)
        pins << pin.toString();
    m_told << (pins.isEmpty() ? tr("No pin is on this net yet") : tr("Joins %1").arg(pins.join(u", "_s)));
}
