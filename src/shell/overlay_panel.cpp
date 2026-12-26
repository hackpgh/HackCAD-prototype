#include "overlay_panel.h"

#include "cards.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_overlays.h"
#include "translations.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QToolButton>
#include <QVBoxLayout>

#include <vector>

OverlayPanel::OverlayPanel(SketchOverlays &overlays, QWidget *parent) : QWidget(parent), m_overlays(overlays), m_rows(new QVBoxLayout) {
    nameScreenPart(*this, QLatin1StringView("SCR-SKETCH-02.E9"), tr("References"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    auto *title = new QLabel(tr("References"));
    title->setObjectName(QStringLiteral("overlaysTitle"));
    makeBold(*title, 0);
    layout->addWidget(title);
    setScaledSpacing(*m_rows, 2);
    layout->addLayout(m_rows);
    hide();
}

void OverlayPanel::show(const std::vector<SketchState::Overlay> &overlays) {
    setVisible(!overlays.empty());
    if (overlays == m_shown)
        return;
    m_shown = overlays;
    while (auto *row = m_rows->takeAt(0)) {
        row->widget()->hide();
        row->widget()->deleteLater(); // a button of it may be what changed the reference
        delete row;
    }
    for (const auto &overlay : overlays)
        addRow(overlay);
}

void OverlayPanel::addRow(const SketchState::Overlay &overlay) {
    auto *row = new QWidget;
    row->setObjectName(QStringLiteral("overlay-row-") + overlay.id);
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    auto *name = new QLabel(overlay.lost ? tr("%1 · source lost").arg(overlay.name) : overlay.name);
    name->setObjectName(QStringLiteral("overlayName"));
    name->setTextFormat(Qt::PlainText);
    name->setWordWrap(true);
    if (overlay.sketch.isEmpty())
        showsWordsFrom(*name, WordsFrom::core); // the part, its size and the side it is seen from
    if (overlay.lost)
        name->setToolTip(tr("The sketch that this reference shows is gone. Copy its lines into the sketch, or remove it"));
    layout->addWidget(name, 1);
    auto *shown = new QToolButton;
    shown->setObjectName(QStringLiteral("overlayShown"));
    shown->setText(overlay.hidden ? tr("Show") : tr("Hide"));
    shown->setAccessibleName(overlay.hidden ? tr("Show reference %1").arg(overlay.name) : tr("Hide reference %1").arg(overlay.name));
    shown->setToolTip(tr("The rules on a hidden reference stay in force"));
    shown->setFocusPolicy(Qt::StrongFocus);
    connect(shown, &QToolButton::clicked, this, [this, id = overlay.id, hides = !overlay.hidden] { m_overlays.setHidden(id, hides); });
    layout->addWidget(shown);
    auto *more = new QToolButton;
    more->setObjectName(QStringLiteral("overlayMore"));
    more->setText(QStringLiteral("⋯"));
    more->setAccessibleName(tr("More for reference %1").arg(overlay.name));
    more->setToolTip(tr("Copy into sketch, move, turn, mirror or remove"));
    more->setFocusPolicy(Qt::StrongFocus);
    connect(more, &QToolButton::clicked, this, [this, more, id = overlay.id] {
        auto *menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose);
        menu->setObjectName(QStringLiteral("overlayMenu"));
        m_overlays.addTo(*menu, id, {}, {});
        menu->popup(more->mapToGlobal(QPoint(0, more->height())));
    });
    layout->addWidget(more);
    m_rows->addWidget(row);
}
