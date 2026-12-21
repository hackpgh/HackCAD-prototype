#include "form_rows.h"

#include "interface_scale.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>

QHBoxLayout *newFormRow() {
    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 8);
    return row;
}

void addFormRow(QGridLayout &form, const QString &word, QWidget &part, QLayout *row, const QWidget *top) {
    const int line = form.rowCount();
    auto *label = new QLabel(word);
    label->setBuddy(&part);
    if (top)
        whenScaled(*label, [label, top] { label->setMinimumHeight(top->sizeHint().height()); });
    form.addWidget(label, line, 0, Qt::AlignRight | (top ? Qt::AlignTop : Qt::AlignVCenter));
    form.addLayout(row, line, 1);
}
