#include "filament_panel.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QApplication>
#include <QColorDialog>
#include <QComboBox>
#include <QDrag>
#include <QGridLayout>
#include <QIcon>
#include <QJsonValue>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QVBoxLayout>

#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>

namespace {

const QString MIME = QStringLiteral("application/x-hackcad-filament-slot");
const QString ID = QStringLiteral("id");
const QString SLOT = QStringLiteral("slot");
const QString COLOUR = QStringLiteral("colour");
const QString MATERIAL = QStringLiteral("material");
constexpr int SWATCH = 16;

/** The digit of a key from 1 to 9, without Ctrl, Alt or Meta, if it is one. */
std::optional<int> digitOf(const QKeyEvent &key) {
    if (key.modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier))
        return {};
    if (key.key() >= Qt::Key_1 && key.key() <= Qt::Key_9)
        return key.key() - Qt::Key_0;
    return {};
}

/** A weight for people: "about 34 g", or "under 1 g". */
QString gramsText(double grams) {
    if (grams < 1)
        return FilamentPanel::tr("under 1 g");
    return FilamentPanel::tr("about %1 g").arg(std::llround(grams));
}

} // namespace

QPixmap swatchOf(const QColor &colour, int side) {
    QPixmap picture(side, side);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setPen(QColor(0, 0, 0, 140));
    painter.setBrush(colour);
    painter.drawRect(0, 0, side - 1, side - 1);
    return picture;
}

FilamentSwatch::FilamentSwatch(int slot, QWidget *parent) : QToolButton(parent), m_slot(slot) {
    setObjectName(QStringLiteral("filamentSwatch%1").arg(slot));
    setAccessibleName(tr("Colour of slot %1").arg(slot));
    setToolTip(tr("Click to choose the colour; drag onto a body, or with Shift onto a face"));
    setAutoRaise(true);
    setIconSize({scaled(SWATCH), scaled(SWATCH)});
}

void FilamentSwatch::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton)
        m_pressed = event->position().toPoint();
    QToolButton::mousePressEvent(event);
}

void FilamentSwatch::mouseMoveEvent(QMouseEvent *event) {
    if (!m_pressed || (event->position().toPoint() - *m_pressed).manhattanLength() < QApplication::startDragDistance())
        return QToolButton::mouseMoveEvent(event);
    m_pressed.reset();
    setDown(false);
    auto *drag = new QDrag(this);
    drag->setMimeData(FilamentPanel::dragData(m_slot));
    drag->setPixmap(icon().pixmap(iconSize()));
    drag->exec(Qt::CopyAction);
}

void FilamentSwatch::mouseReleaseEvent(QMouseEvent *event) {
    m_pressed.reset();
    QToolButton::mouseReleaseEvent(event);
}

FilamentPanel::FilamentPanel(QWidget *parent)
    : QWidget(parent), m_grid(new QGridLayout), m_oneColour(new QLabel), m_notes(new QLabel), m_bodies(new QListWidget) {
    setObjectName(QStringLiteral("filamentPanel"));
    auto *filaments = new QWidget;
    nameScreenPart(*filaments, QLatin1StringView("SCR-PRINT-01.E2"), tr("Filaments"));
    filaments->setLayout(m_grid);
    setScaledMargins(*m_grid, 0);
    setScaledSpacing(*m_grid, 4);
    m_oneColour->setObjectName(QStringLiteral("oneColourNote"));
    m_oneColour->setWordWrap(true);
    m_oneColour->setText(tr("This printer prints one colour at a time. Bodies are grouped by colour on separate plates."));
    auto amber = m_oneColour->palette();
    amber.setColor(QPalette::WindowText, checkColour(amber));
    m_oneColour->setPalette(amber);
    m_oneColour->hide();
    m_notes->setObjectName(QStringLiteral("slotNotes"));
    m_notes->setWordWrap(true);
    m_notes->hide();
    nameScreenPart(*m_bodies, QLatin1StringView("SCR-PRINT-01.E3"), tr("Bodies to print"));
    showsWordsFrom(*m_bodies, WordsFrom::data);
    m_bodies->setContextMenuPolicy(Qt::CustomContextMenu);
    m_bodies->setIconSize({scaled(SWATCH), scaled(SWATCH)});
    m_bodies->setToolTip(tr("1 to 9 put the marked body on that slot"));
    m_bodies->installEventFilter(this);

    auto *title = new QLabel(tr("Filaments"));
    auto *bodies = new QLabel(tr("Bodies"));
    for (auto *label : {title, bodies}) {
        auto font = label->font();
        font.setBold(true);
        label->setFont(font);
    }
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 6);
    layout->addWidget(title);
    layout->addWidget(filaments);
    layout->addWidget(m_oneColour);
    layout->addWidget(bodies);
    layout->addWidget(m_bodies);
    layout->addWidget(m_notes);

    connect(m_bodies, &QListWidget::currentItemChanged, this, [this] {
        if (!m_showing)
            emit bodyMarked(markedBody());
    });
    connect(m_bodies, &QListWidget::customContextMenuRequested, this, [this](const QPoint &at) {
        if (auto *item = m_bodies->itemAt(at)) {
            m_bodies->setCurrentItem(item);
            popupSlotMenu(item->data(Qt::UserRole).toString(), m_bodies->viewport()->mapToGlobal(at), this);
        }
    });
}

QMimeData *FilamentPanel::dragData(int slot) {
    auto *data = new QMimeData;
    data->setData(MIME, QByteArray::number(slot));
    return data;
}

std::optional<int> FilamentPanel::slotIn(const QMimeData &data) {
    if (!data.hasFormat(MIME))
        return {};
    bool read = false;
    const int slot = data.data(MIME).toInt(&read);
    if (!read || slot < 1)
        return {};
    return slot;
}

QJsonObject FilamentPanel::filamentOf(int slot) const {
    for (const auto &value : m_map[QLatin1String("filaments")].toArray())
        if (value.toObject()[SLOT].toInt() == slot)
            return value.toObject();
    return {};
}

QColor FilamentPanel::colourOf(int slot) const { return QColor(filamentOf(slot)[COLOUR].toString()); }

QString FilamentPanel::gramsOf(int slot) const {
    for (const auto &row : m_rows)
        if (row.slot == slot)
            return row.grams->text();
    return {};
}

void FilamentPanel::showMap(const QJsonObject &map, const QJsonObject &bed) {
    m_map = map;
    m_fits.clear();
    for (const auto &value : bed[QLatin1String("bodies")].toArray())
        m_fits.insert(value[ID].toString(), value[QLatin1String("fits")].toBool());
    m_showing = true;
    buildRows();
    showRows();
    showBodies();
    m_oneColour->setVisible(map[QLatin1String("oneColour")].toBool());
    m_showing = false;
}

/** Builds the rows again when other slots are listed. */
void FilamentPanel::buildRows() {
    const auto filaments = m_map[QLatin1String("filaments")].toArray();
    bool same = int(m_rows.size()) == filaments.size();
    for (std::size_t i = 0; same && i < m_rows.size(); ++i)
        same = m_rows[i].slot == filaments[qsizetype(i)].toObject()[SLOT].toInt();
    if (same)
        return;
    for (auto &row : m_rows) {
        for (QWidget *part : {static_cast<QWidget *>(row.swatch), static_cast<QWidget *>(row.material), static_cast<QWidget *>(row.grams)})
            part->deleteLater();
        m_grid->removeWidget(row.swatch);
        m_grid->removeWidget(row.material);
        m_grid->removeWidget(row.grams);
    }
    m_rows.clear();
    for (const auto &value : filaments) {
        const int slot = value.toObject()[SLOT].toInt();
        auto *number = new QLabel(QString::number(slot));
        number->setObjectName(QStringLiteral("filamentNumber%1").arg(slot));
        auto *swatch = new FilamentSwatch(slot);
        auto *material = new QComboBox;
        material->setObjectName(QStringLiteral("filamentMaterial%1").arg(slot));
        material->setAccessibleName(tr("Material of slot %1").arg(slot));
        showsWordsFrom(*material, WordsFrom::data);
        auto *grams = new QLabel;
        grams->setObjectName(QStringLiteral("filamentGrams%1").arg(slot));
        const int line = int(m_rows.size());
        m_grid->addWidget(number, line, 0);
        m_grid->addWidget(swatch, line, 1);
        m_grid->addWidget(material, line, 2);
        m_grid->addWidget(grams, line, 3);
        connect(swatch, &QToolButton::clicked, this, [this, slot] { pickColour(slot); });
        connect(material, &QComboBox::currentTextChanged, this, [this, slot](const QString &text) {
            if (!m_showing)
                emit filamentChosen(slot, text, filamentOf(slot)[COLOUR].toString());
        });
        connect(swatch, &QObject::destroyed, number, &QObject::deleteLater);
        m_rows.push_back(Row{.slot = slot, .swatch = swatch, .material = material, .grams = grams});
    }
}

void FilamentPanel::showRows() {
    QStringList materials;
    for (const auto &value : m_map[QLatin1String("materials")].toArray())
        materials << value.toObject()[QLatin1String("name")].toString();
    for (auto &row : m_rows) {
        const auto filament = filamentOf(row.slot);
        const QColor colour(filament[COLOUR].toString());
        row.swatch->setIcon(QIcon(swatchOf(colour, scaled(SWATCH))));
        if (row.material->count() != materials.size()) {
            row.material->clear();
            row.material->addItems(materials);
        }
        row.material->setCurrentText(filament[MATERIAL].toString());
        row.grams->setText(gramsText(filament[QLatin1String("grams")].toDouble()));
        const bool onPrinter = filament[QLatin1String("onPrinter")].toBool(true);
        row.grams->setToolTip(onPrinter ? QString() : tr("This slot is not on the printer"));
    }
}

void FilamentPanel::showBodies() {
    const QString marked = markedBody();
    m_bodies->clear();
    QStringList notes;
    const auto palette = m_bodies->palette();
    for (const auto &value : m_map[QLatin1String("bodies")].toArray()) {
        const auto body = value.toObject();
        const auto name = body[QLatin1String("name")].toString();
        const int slot = body[SLOT].toInt();
        QString text = tr("%1 · slot %2").arg(name).arg(slot);
        const int quantity = body[QLatin1String("quantity")].toInt(1);
        if (quantity > 1)
            text += tr(" · × %1").arg(quantity);
        if (const auto fits = m_fits.find(body[ID].toString()); fits != m_fits.end())
            text += *fits ? tr(" · fits") : tr(" · too big");
        auto *item = new QListWidgetItem(QIcon(swatchOf(QColor(body[COLOUR].toString()), scaled(SWATCH))), text);
        item->setData(Qt::UserRole, body[ID].toString());
        if (body.contains(QLatin1String("message"))) {
            item->setText(text + QLatin1Char('\n') + tr("slot %1 is not on this printer").arg(slot));
            item->setForeground(checkColour(palette));
        }
        m_bodies->addItem(item);
        if (body[QLatin1String("lostFaces")].toInt() > 0)
            notes << tr("%1: a face with a slot of its own is gone, so that slot was dropped.").arg(name);
    }
    m_notes->setText(notes.join(QLatin1Char('\n')));
    m_notes->setVisible(!notes.isEmpty());
    markBody(marked);
}

void FilamentPanel::markBody(const QString &id) {
    const bool showing = std::exchange(m_showing, true);
    QListWidgetItem *found = nullptr;
    for (int i = 0; i < m_bodies->count() && !found; ++i)
        if (m_bodies->item(i)->data(Qt::UserRole).toString() == id)
            found = m_bodies->item(i);
    m_bodies->setCurrentItem(found);
    m_showing = showing;
}

QString FilamentPanel::markedBody() const {
    const auto *item = m_bodies->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

QMenu *FilamentPanel::popupSlotMenu(const QString &body, const QPoint &global, QWidget *parent) {
    auto *menu = new QMenu(parent);
    menu->setObjectName(QStringLiteral("slotMenu"));
    menu->setAttribute(Qt::WA_DeleteOnClose);
    for (const auto &value : m_map[QLatin1String("filaments")].toArray()) {
        const auto filament = value.toObject();
        const int slot = filament[SLOT].toInt();
        auto *action = menu->addAction(QIcon(swatchOf(QColor(filament[COLOUR].toString()), scaled(SWATCH))),
                                       tr("%1 · %2").arg(slot).arg(filament[MATERIAL].toString()));
        action->setObjectName(QStringLiteral("slot%1").arg(slot));
        connect(action, &QAction::triggered, this, [this, body, slot] { emit slotChosen(body, slot); });
    }
    menu->popup(global);
    return menu;
}

void FilamentPanel::pickColour(int slot) {
    const auto filament = filamentOf(slot);
    auto *dialog = new QColorDialog(QColor(filament[COLOUR].toString()), this);
    dialog->setObjectName(QStringLiteral("filamentColour"));
    dialog->setWindowTitle(tr("Colour of slot %1").arg(slot));
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog, &QColorDialog::colorSelected, this, [this, slot](const QColor &colour) {
        emit filamentChosen(slot, filamentOf(slot)[MATERIAL].toString(), colour.name(QColor::HexRgb).toUpper());
    });
    dialog->open();
}

bool FilamentPanel::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_bodies && (event->type() == QEvent::ShortcutOverride || event->type() == QEvent::KeyPress)) {
        auto &key = static_cast<QKeyEvent &>(*event);
        if (const auto digit = digitOf(key); digit && !markedBody().isEmpty()) {
            key.accept();
            if (event->type() == QEvent::KeyPress)
                emit slotChosen(markedBody(), *digit);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
