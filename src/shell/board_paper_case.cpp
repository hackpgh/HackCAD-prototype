/**
 * @file
 * The part of BoardPaper that shows the case around the board (R-ELEC-029): its outline, the openings that a part can take its place from, and
 * the chip at each part that is tied to one. None of it is part of the board.
 */
#include "board_paper.h"
#include "board_paper_shared.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "theme.h"

#include <QList>
#include <QPainter>
#include <QRect>
#include <QToolButton>

#include <algorithm>
#include <limits>
#include <utility>

using namespace Qt::StringLiterals;
using namespace board_drawing;

// trace: R-ELEC-029.C1, C7, SCR-ELEC-02.E12, E13
void BoardPaper::setCase(const QJsonObject &shape) {
    const auto before = caseBox();
    m_case = shape;
    m_lit = -1;
    showChips();
    if (caseBox() != before && !m_isMoved && !isBusy())
        fit();
    update();
}

void BoardPaper::setCaseShown(bool shown) {
    if (std::exchange(m_isCaseShown, shown) == shown)
        return;
    if (!m_isMoved)
        fit();
    update();
}

QRectF BoardPaper::caseBox() const {
    QRectF box;
    const auto lines = m_case[u"outline"].toArray();
    for (const auto &line : lines)
        box = box.united(pointsOf(line).boundingRect());
    return box;
}

void BoardPaper::drawCase(QPainter &painter) const {
    painter.setBrush(Qt::NoBrush);
    if (m_isCaseShown) {
        painter.setPen(lineOf(viewColours(palette()).overlay, 1.5 * pixel(), Qt::DashLine));
        for (const auto *list : {"outline", "reference"}) {
            const auto lines = m_case[QLatin1StringView(list)].toArray();
            for (const auto &line : lines)
                painter.drawPolyline(pointsOf(line));
        }
    }
    if (m_tool != Tool::Opening || part(m_selected).isEmpty())
        return;
    const auto openings = m_case[u"openings"].toArray();
    for (int i = 0; i < openings.size(); ++i) {
        auto fill = AIRWIRE;
        fill.setAlphaF(i == m_lit ? 0.4F : 0.15F);
        painter.setPen(lineOf(AIRWIRE, (i == m_lit ? 3 : 1.5) * pixel()));
        painter.setBrush(fill);
        painter.drawPolygon(pointsOf(openings[i][u"points"]));
    }
    painter.setBrush(Qt::NoBrush);
}

void BoardPaper::drawCaseTag(QPainter &painter) const {
    if (const auto box = caseBox(); m_isCaseShown && !box.isEmpty())
        drawTag(painter, toWidget(box.bottomLeft()) + QPointF(scaled(8.0), -scaled(12.0)), tr("REF"), viewColours(palette()).overlay);
}

// Picking an opening for the selected part ----------------------------------------------------------------------------------------------

/** The smallest opening with the point inside, as one may lie in another; -1 for none. */
int BoardPaper::openingAt(const QPointF &at) const {
    int found = -1;
    double least = std::numeric_limits<double>::max();
    const auto openings = m_case[u"openings"].toArray();
    for (int i = 0; i < openings.size(); ++i) {
        const double size = openings[i][u"width"].toDouble() * openings[i][u"height"].toDouble();
        if (size < least && pointsOf(openings[i][u"points"]).containsPoint(at, Qt::OddEvenFill)) {
            least = size;
            found = i;
        }
    }
    return found;
}

void BoardPaper::lightOpening(int opening, bool isSpoken) {
    if (std::exchange(m_lit, opening) != opening)
        update();
    if (!isSpoken || opening < 0)
        return;
    const auto openings = m_case[u"openings"].toArray();
    emit told(tr("Opening %1 of %2: %3. Press Enter to put %4 there.").arg(QString::number(opening + 1), QString::number(openings.size()), openings[opening][u"name"].toString(), m_selected));
}

// trace: SCR-ELEC-02.I9
void BoardPaper::pressOpening(const QPointF &at) {
    const auto onPart = partUnder(at).id;
    if (part(m_selected).isEmpty()) {
        if (onPart.isEmpty())
            emit told(tr("Click the part first that takes its place from the case."));
        else
            select(onPart);
        return;
    }
    lightOpening(openingAt(at), false);
    if (m_lit >= 0)
        chooseOpening();
    else if (!onPart.isEmpty())
        select(onPart);
    else
        emit told(tr("There is no opening here. Click one that lights up."));
}

void BoardPaper::pressOpeningKey(int key) {
    const auto count = static_cast<int>(m_case[u"openings"].toArray().size());
    if (count == 0 || part(m_selected).isEmpty())
        return;
    if (key == Qt::Key_Return || key == Qt::Key_Enter)
        chooseOpening();
    else if (key == Qt::Key_Right)
        lightOpening((m_lit + 1) % count, true);
    else
        lightOpening(m_lit <= 0 ? count - 1 : m_lit - 1, true);
}

void BoardPaper::chooseOpening() {
    if (m_lit >= 0)
        emit openingChosen(m_selected, m_case[u"openings"][m_lit][u"opening"]);
}

// The chips at the parts ----------------------------------------------------------------------------------------------------------------

void BoardPaper::showChips() {
    for (const auto &chip : std::as_const(m_chips))
        if (chip) {
            chip->hide();
            chip->deleteLater(); // it may be the one that was clicked
        }
    m_chips.clear();
    const auto links = m_case[u"links"].toArray();
    for (const auto &link : links) {
        const auto name = link[u"part"].toString(), from = link[u"name"].toString();
        const bool isFromPart = link[u"drive"].toString() == "part"_L1, isLost = !link[u"state"].toString().isEmpty();
        auto *chip = new QToolButton(this);
        const auto words = isFromPart ? tr("Part → Case") : tr("Case → Part");
        chip->setText(isLost ? u"⚠ "_s + words : words);
        if (const auto spoken = tr("%1: %2").arg(name, words); m_chips.isEmpty())
            nameScreenPart(*chip, "SCR-ELEC-02.E13"_L1, spoken);
        else
            chip->setAccessibleName(spoken); // only one may have the name of the clause
        if (isLost)
            chip->setToolTip(tr("The opening for %1 is not found for sure. Pick it again.").arg(name));
        else if (isFromPart)
            chip->setToolTip(tr("The opening of %1 follows %2. Click to let %2 follow the opening.").arg(from, name));
        else
            chip->setToolTip(tr("%2 follows the opening of %1. Click to let the opening follow %2.").arg(from, name));
        chip->setCursor(Qt::ArrowCursor);
        connect(chip, &QToolButton::clicked, this, [this, name, opening = link[u"opening"]] { emit driveClicked(name, opening); });
        m_chips << chip;
    }
    m_chipsView = {};
    update(); // which places them
}

/** Above the middle of its part, inside the widget. Chips of one part stand in a row upwards. */
void BoardPaper::placeChips() {
    const auto zero = toWidget({});
    const auto view = QTransform::fromTranslate(zero.x(), zero.y()).scale(m_zoom, -m_zoom);
    if (m_chips.isEmpty() || view == m_chipsView)
        return;
    m_chipsView = view;
    const auto links = m_case[u"links"].toArray();
    QList<QRect> taken;
    for (int i = 0; i < m_chips.size() && i < links.size(); ++i) {
        auto &chip = *m_chips[i];
        const auto name = links[i][u"part"].toString();
        const auto outline = pointsOf(part(name)[u"outline"]);
        chip.setVisible(!outline.isEmpty());
        if (outline.isEmpty())
            continue;
        const auto box = outline.boundingRect();
        const auto top = toWidget({box.center().x(), box.bottom()});
        chip.adjustSize();
        const int line = chip.height() + scaled(2), lowest = std::max(0, height() - chip.height());
        const QPoint wanted(std::clamp(qRound(top.x()) - chip.width() / 2, 0, std::max(0, width() - chip.width())), std::clamp(qRound(top.y()) - line, 0, lowest));
        auto place = QRect(wanted, chip.size());
        const auto isTaken = [&] { return std::ranges::any_of(taken, [&](const QRect &other) { return other.intersects(place); }); };
        for (int step = 1; isTaken() && step * line <= 2 * height(); ++step) { // the nearest free line: one up, one down, two up
            const int y = wanted.y() + (step % 2 ? -1 : 1) * ((step + 1) / 2) * line;
            if (y >= 0 && y <= lowest)
                place.moveTop(y);
        }
        chip.move(place.topLeft());
        taken << place;
    }
}
