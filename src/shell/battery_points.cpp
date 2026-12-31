#include "battery_points.h"

#include "operation_panel_parts.h"
#include "screen_part.h"
#include "translations.h"

#include <QCheckBox>
#include <QJsonObject>
#include <QLabel>
#include <QList>
#include <QVBoxLayout>

#include <array>
#include <cstddef>
#include <utility>

using namespace Qt::StringLiterals;

BatteryPoints::BatteryPoints() : m_layout(operation_panel::panelLayout(*this)) {
    nameScreenPart(*this, "SCR-ELEC-09.E3"_L1, tr("Battery checklist"));
    hide();
}

void BatteryPoints::showRows(const QJsonArray &rows) {
    if (m_boxes) {
        m_boxes->hide();
        m_boxes->deleteLater(); // this can come from a click on one of them
    }
    m_boxes = new QWidget;
    operation_panel::panelLayout(*m_boxes);
    bool isAny = false;
    for (const auto &row : rows) {
        if (row["kind"_L1].toString() != "battery"_L1 || row["state"_L1].toString() != "points"_L1)
            continue;
        QStringList confirmed;
        const auto points = row["confirmed"_L1].toArray();
        for (const auto &point : points)
            confirmed << point.toString();
        add(row["feature"_L1].toString(), row["name"_L1].toString(), confirmed);
        isAny = true;
    }
    m_layout->addWidget(m_boxes);
    setVisible(isAny);
}

// trace: SCR-ELEC-09.E3, SCR-ELEC-09.I3
void BatteryPoints::add(const QString &battery, const QString &name, const QStringList &confirmed) {
    auto *heading = operation_panel::headingOf(name);
    showsWordsFrom(*heading, WordsFrom::data);
    m_boxes->layout()->addWidget(heading);
    const std::array<std::pair<QString, QString>, 3> points{{{u"protected"_s, tr("Protected cell")}, {u"fuse"_s, tr("Fuse fitted")}, {u"edges"_s, tr("No sharp edges near the pocket")}}};
    const std::array<QString, 3> tips{tr("The cell has a protection circuit, which stops it from being emptied or charged too far. The maker says whether it has one."),
                                      tr("A fuse close to the battery ends the current when a wire is damaged."),
                                      tr("You looked at the printed pocket: nothing that can cut or press into the cell.")};
    QList<QCheckBox *> boxes;
    for (std::size_t i = 0; i < points.size(); ++i) {
        auto *box = new QCheckBox(points[i].second);
        box->setObjectName(u"battery_"_s + points[i].first);
        box->setToolTip(tips[i]);
        box->setAccessibleName(tr("%1: %2").arg(name, points[i].second));
        box->setChecked(confirmed.contains(points[i].first));
        m_boxes->layout()->addWidget(box);
        boxes << box;
    }
    for (auto *box : std::as_const(boxes))
        connect(box, &QCheckBox::clicked, this, [this, battery, boxes, points] {
            QStringList ticked;
            for (std::size_t i = 0; i < points.size(); ++i)
                if (boxes[qsizetype(i)]->isChecked())
                    ticked << points[i].first;
            emit this->confirmed(battery, ticked);
        });
}
