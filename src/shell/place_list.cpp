#include "place_list.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QListWidget>
#include <QSignalBlocker>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

PlaceList::PlaceList(const QString &name, const QString &spoken, QWidget *parent) : QWidget(parent), m_line(new WrappedLabel), m_list(operation_panel::rowList(name + u"List"_s, spoken)) {
    auto *column = new QVBoxLayout(this);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 4);
    m_line->keepAllLines();
    m_line->setObjectName(name);
    column->addWidget(m_line);
    showsWordsFrom(*m_list, WordsFrom::core);
    column->addWidget(m_list);
    connect(m_list, &QListWidget::currentRowChanged, this, &PlaceList::choose);
    connect(m_list, &QListWidget::itemClicked, this, &PlaceList::choose); // again, after the view was moved
    hide();
}

void PlaceList::showPlaces(const QString &line, const QJsonArray &places) {
    m_line->showText(line);
    if (places != m_places) { // else what is chosen stays so
        const QSignalBlocker quiet(m_list);
        m_places = places;
        m_list->clear();
        for (const auto &one : places)
            m_list->addItem(one["text"_L1].toString());
        operation_panel::fitRows(*m_list);
    }
    setVisible(!places.isEmpty());
}

void PlaceList::choose() {
    if (const auto at = m_places[m_list->currentRow()]["at"_L1].toObject(); m_list->currentRow() >= 0 && !at.isEmpty())
        emit chosen(at);
}
