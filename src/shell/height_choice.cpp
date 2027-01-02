#include "height_choice.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

// trace: SCR-CAM-05.E6
HeightChoice::HeightChoice(QWidget *parent)
    : QWidget(parent), m_off(new QRadioButton(tr("Off"))), m_on(new QRadioButton(tr("On"))), m_words(new WrappedLabel), m_open(new QPushButton(tr("Measure the copper…"))) {
    nameScreenPart(*this, "SCR-CAM-05.E6"_L1, tr("Height map"));
    auto *column = new QVBoxLayout(this);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 6);
    column->addWidget(boldLabel(tr("Height map")));
    auto *row = new QHBoxLayout;
    setScaledSpacing(*row, 10);
    m_off->setObjectName(u"heightMapOff"_s);
    m_on->setObjectName(u"heightMapOn"_s);
    m_off->setAccessibleName(tr("Height map off"));
    m_on->setAccessibleName(tr("Height map on"));
    m_on->setToolTip(tr("Measure how high the copper lies at some points, by hand or with a probe. The isolation then follows the heights. Between the points they are estimated, so more points follow a warped board better."));
    row->addWidget(m_off);
    row->addWidget(m_on);
    row->addStretch(1);
    column->addLayout(row);
    m_words->keepAllLines();
    m_words->setObjectName(u"heightMapWords"_s);
    m_words->setTextFormat(Qt::PlainText);
    showsWordsFrom(*m_words, WordsFrom::core);
    column->addWidget(m_words);
    m_open->setObjectName(u"heightMapOpen"_s);
    column->addWidget(m_open, 0, Qt::AlignLeft);
    connect(m_on, &QRadioButton::toggled, this, &HeightChoice::switched);
    connect(m_open, &QPushButton::clicked, this, &HeightChoice::opened);
    showMap({});
}

void HeightChoice::showMap(const QJsonObject &map) {
    const bool isOn = map["on"_L1].toBool();
    const QSignalBlocker quiet(m_on);
    (isOn ? m_on : m_off)->setChecked(true);
    for (auto *choice : {m_off, m_on})
        choice->setEnabled(!map.isEmpty());
    m_open->setVisible(isOn);
    if (!isOn)
        return m_words->showText(map.isEmpty() ? QString() : tr("The cut is flat, as the blank is taken to be."));
    const int count = map["count"_L1].toInt(), size = map["size"_L1].toInt();
    QStringList said{tr("%1 of %2 points").arg(count).arg(size)};
    if (const auto problem = map["problem"_L1].toString(); !problem.isEmpty())
        said << problem;
    else if (count < size)
        said << (count == 0 && map.contains("dropped"_L1) ? map["dropped"_L1].toString() : tr("No G-code for this setup until all points are measured."));
    else if (const auto doubt = map["doubt"_L1]["text"_L1].toString(); !doubt.isEmpty())
        said << tr("No G-code for this setup yet.") + u' ' + doubt;
    else if (const auto cutAway = map["cutAway"_L1].toString(); !cutAway.isEmpty())
        said << tr("No G-code for this setup yet.") + u' ' + cutAway;
    m_words->showText(said.join(u'\n'));
}
