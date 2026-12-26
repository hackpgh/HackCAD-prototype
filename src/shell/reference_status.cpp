#include "reference_status.h"

#include "cards.h"
#include "interface_scale.h"
#include "picture_button.h"
#include "project.h"
#include "screen_part.h"
#include "short_label.h"
#include "sketch_mode.h"
#include "sketch_overlays.h"
#include "status_block.h"
#include "translations.h"
#include "viewport.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

ReferenceStatus::ReferenceStatus(const ModeHost &host, StatusBlock &block, const SketchMode &sketch)
    : m_project(host.project), m_view(host.viewport), m_block(block), m_sketch(sketch), m_layout(new QVBoxLayout(this)) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-08.E2"), tr("References"));
    m_layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_layout, 7);
    m_layout->addWidget(boldLabel(tr("References")));
    connect(&m_sketch, &SketchMode::changed, this, &ReferenceStatus::read);
    connect(&m_project, &Project::changed, this, &ReferenceStatus::read); // another name of a part
    block.add(*this, {[this] {
        const int count = int(m_rows.size());
        return QList<StatusBlock::Count>{{count, tr("%1 REF").arg(count), count == 1 ? tr("1 reference") : tr("%1 references").arg(count)}};
    }, this});
    read();
}

QString ReferenceStatus::partOf(const QString &sketch) const {
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (feature.id == sketch)
                return part.name;
    return {};
}

void ReferenceStatus::read() {
    QList<Row> rows;
    if (const auto &sketch = m_sketch.sketch())
        for (const auto &one : sketch->overlays)
            rows << Row{one.id, one.sketch, one.name, one.lost ? QString() : partOf(one.sketch), one.hidden, one.lost};
    if (rows == m_rows)
        return;
    m_rows = std::move(rows);
    build();
    m_block.refresh();
}

/** Makes the rows again; the keys stay on the same button of the same row, or go back to the view when that row is gone. */
void ReferenceStatus::build() {
    QString focusedRow, focusedButton;
    if (auto *focus = window()->focusWidget(); focus && isAncestorOf(focus)) {
        focusedRow = focus->parentWidget()->objectName();
        focusedButton = focus->objectName();
    }
    while (auto *item = m_layout->takeAt(1)) { // after the title
        item->widget()->hide();
        item->widget()->setObjectName({});
        item->widget()->deleteLater(); // a button of it may be what changed the reference
        delete item;
    }
    for (const auto &row : std::as_const(m_rows))
        m_layout->addWidget(rowFor(row));
    if (focusedRow.isEmpty())
        return;
    auto *row = findChild<QWidget *>(focusedRow);
    auto *button = row ? row->findChild<QWidget *>(focusedButton) : nullptr;
    (button ? button : static_cast<QWidget *>(&m_view))->setFocus(Qt::OtherFocusReason);
}

QWidget *ReferenceStatus::rowFor(const Row &row) {
    auto *line = new QWidget;
    line->setObjectName(QStringLiteral("reference-row-") + row.id);
    auto *across = new QHBoxLayout(line);
    across->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*across, 4);
    auto *words = new QVBoxLayout;
    words->setSpacing(0);
    auto *name = new ShortLabel(ShortLabel::Takes);
    name->setObjectName(QStringLiteral("referenceName"));
    name->showText(row.name);
    showsWordsFrom(*name, WordsFrom::data);
    auto *source = new ShortLabel(ShortLabel::Takes);
    source->setObjectName(QStringLiteral("referenceSource"));
    makeQuiet(*source, true);
    source->showText(row.isLost ? tr("Source lost") : row.sketch.isEmpty() ? tr("Library part") : tr("%1 · linked").arg(row.source));
    for (auto *label : {name, source}) {
        label->setEnabled(!row.isHidden); // grey
        words->addWidget(label);
    }
    across->addLayout(words, 1);
    auto *side = new QHBoxLayout;
    setScaledSpacing(*side, 4);
    across->addLayout(side);

    const auto add = [this, side](QPushButton *button, const char *id, const QString &spoken, const QString &tip, auto does) {
        button->setObjectName(QLatin1StringView(id));
        button->setAccessibleName(spoken);
        button->setToolTip(tip);
        button->setFocusPolicy(Qt::TabFocus); // a click leaves the keys with the view
        connect(button, &QPushButton::clicked, this, does);
        side->addWidget(button);
    };
    auto &overlays = m_sketch.overlays();
    const auto id = row.id;
    add(new PictureButton({}, [isOpen = !row.isHidden](QPainter &painter, const QPalette &palette) { drawEye(painter, palette, isOpen); }, nullptr),
        "referenceShown", row.isHidden ? tr("Show reference %1").arg(row.name) : tr("Hide reference %1").arg(row.name),
        row.isHidden ? tr("Show it in the sketch") : tr("Hide it. The rules on it stay in force"),
        [&overlays, id, hides = !row.isHidden] { overlays.setHidden(id, hides); });
    add(new QPushButton(tr("Copy into sketch")), "referenceCopy", tr("Copy reference %1 into the sketch").arg(row.name),
        tr("Its lines become lines of this sketch, and the reference goes"), [&overlays, id] { overlays.copy(id); });
    add(new QPushButton(tr("Remove")), "referenceRemove", tr("Remove reference %1").arg(row.name), tr("Undo brings it back"),
        [&overlays, id] { overlays.remove(id); });
    return line;
}
