#include "pictures.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <utility>

namespace {

constexpr QRgb GROUND = 0xf1f3f5, LINE = 0x6b7278, NONE = 0xffffffff;

/** A part of a picture. A picture is all rows with its name, the first one at the back. */
struct Shape {
    const char *picture;
    const char *path; ///< As in SVG, with two letters more: `O` x y radius is a circle, `R` x y width height radius a box.
    QRgb fill, line;
};

// The drawings of the design: design/mockups/shared/. Types are on a sheet of 280 x 110, all others on one of 112 x 72.
constexpr Shape SHAPES[] = {
    {"part-bin", "M22 26h68l-6 34H28z", 0xd7e6f7, LINE},
    {"part-bin", "M18 20h76v8H18zM45 28l1 32M67 28l-1 32", NONE, LINE},
    {"part-box", "M26 28l30-12 30 12v26L56 64 26 54z", 0xd7e6f7, LINE},
    {"part-box", "M26 28l30 11 30-11M56 39v25", NONE, LINE},
    {"part-bracket", "M30 12h12v36h40v12H30z", 0xdfe3e7, LINE},
    {"part-bracket", "O36 24 3", NONE, LINE},
    {"part-bracket", "O68 54 3", NONE, LINE},
    {"part-bracket", "M42 30l18 18", NONE, LINE},
    {"part-enclosure", "R20 22 72 34 4", 0xdfe3e7, LINE},
    {"part-enclosure", "R28 29 30 16 0", 0xffffff, LINE},
    {"part-enclosure", "O74 38 6", 0xffffff, LINE},
    {"part-shelf", "M36 8h40v56H36zM36 26h40M36 44h40", 0xe5d8bf, LINE},
    {"part-stand", "M28 60h56M40 60l14-44 8 2-10 42M48 46h24v8H46", 0xd7e6f7, LINE},
    {"type-elec", "R72 20 136 72 5", 0xbfe3cb, LINE},
    {"type-elec", "R118 40 44 30 0", 0x5b6268, LINE},
    {"type-elec", "M118 46h-24v-12M118 56h-34M118 64h-20v14M162 46h24v-12M162 56h34M162 64h20v14", NONE, 0xc98a2b},
    {"type-elec", "O94 32 4", 0xffffff, LINE},
    {"type-elec", "O82 56 4", 0xffffff, LINE},
    {"type-elec", "O98 80 4", 0xffffff, LINE},
    {"type-elec", "O186 32 4", 0xffffff, LINE},
    {"type-elec", "O198 56 4", 0xffffff, LINE},
    {"type-elec", "O182 80 4", 0xffffff, LINE},
    {"type-metal", "M84 90V40l30-20h64l18 20v50z", 0xd4d9de, LINE},
    {"type-metal", "O140 58 18", 0xf1f3f5, LINE},
    {"type-metal", "O100 76 5", 0xf1f3f5, LINE},
    {"type-metal", "O180 76 5", 0xf1f3f5, LINE},
    {"type-metal", "O118 34 4", 0xf1f3f5, LINE},
    {"type-metal", "O166 34 4", 0xf1f3f5, LINE},
    {"type-print", "M70 12h140v84H70z", NONE, LINE},
    {"type-print", "M62 96h156v6H62z", 0xcfd4d9, LINE},
    {"type-print", "M70 30h140", NONE, LINE},
    {"type-print", "M128 24h24v16h-24z", 0x9aa2a9, LINE},
    {"type-print", "M136 40h8l-4 7z", 0x9aa2a9, LINE},
    {"type-print", "M112 72l28-12 28 12v20l-28 4-28-4z", 0x9cc3ee, LINE},
    {"type-print", "M112 72l28 8 28-8M140 80v16", NONE, LINE},
    {"type-wood", "M95 14h90v82H95z", 0xe5d8bf, LINE},
    {"type-wood", "M95 14h8v82h-8zM177 14h8v82h-8zM103 38h74v7h-74zM103 66h74v7h-74z", 0xcdb88f, LINE},
};

/** Makes a path of its text. Only for the text above: it knows no more letters than that has, and trusts it. */
QPainterPath pathOf(const char *text) {
    QPainterPath path;
    path.setFillRule(Qt::WindingFill);
    const auto number = [&text] {
        while (*text == ' ' || *text == ',')
            ++text;
        char *end = nullptr;
        const double value = std::strtod(text, &end);
        text = end;
        return value;
    };
    const auto point = [&](const QPointF &from) {
        const double x = number(), y = number();
        return from + QPointF(x, y);
    };
    char letter = 0;
    while (*text) {
        while (*text == ' ')
            ++text;
        if (std::isalpha(static_cast<unsigned char>(*text)))
            letter = *text++;
        const auto at = path.currentPosition();
        const QPointF from = std::islower(static_cast<unsigned char>(letter)) ? at : QPointF();
        switch (letter) {
        case 'M':
        case 'm':
            path.moveTo(point(from));
            letter = letter == 'M' ? 'L' : 'l'; // what further points mean
            break;
        case 'L':
        case 'l': path.lineTo(point(from)); break;
        case 'H': path.lineTo(number(), at.y()); break;
        case 'h': path.lineTo(at.x() + number(), at.y()); break;
        case 'V': path.lineTo(at.x(), number()); break;
        case 'v': path.lineTo(at.x(), at.y() + number()); break;
        case 'C':
        case 'c': {
            const auto first = point(from), second = point(from);
            path.cubicTo(first, second, point(from));
            break;
        }
        case 'O': {
            const auto centre = point({});
            const double radius = number();
            path.addEllipse(centre, radius, radius);
            break;
        }
        case 'R': {
            const auto corner = point({}), size = point({});
            const double radius = number();
            path.addRoundedRect(QRectF(corner, QSizeF(size.x(), size.y())), radius, radius);
            break;
        }
        case 'Z':
        case 'z': path.closeSubpath(); break;
        default: return path;
        }
        while (*text == ' ')
            ++text;
    }
    return path;
}

} // namespace

void drawPicture(QPainter &painter, const QRectF &into, const QString &name) {
    const QSizeF sheet = name.startsWith(QLatin1String("type-")) ? QSizeF(280, 110) : QSizeF(112, 72);
    const double scale = std::min(into.width() / sheet.width(), into.height() / sheet.height());
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(into, QColor(GROUND));
    painter.translate(into.center());
    painter.scale(scale, scale);
    painter.translate(-sheet.width() / 2, -sheet.height() / 2);
    for (const auto &shape : SHAPES) {
        if (name != QLatin1StringView(shape.picture))
            continue;
        painter.setPen(QPen(QColor(shape.line), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(shape.fill == NONE ? QBrush(Qt::NoBrush) : QBrush(QColor(shape.fill)));
        painter.drawPath(pathOf(shape.path));
    }
    painter.restore();
}

Picture::Picture(QString name, QSize size, QWidget *parent) : QWidget(parent), m_name(std::move(name)), m_size(size) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setMinimumWidth(size.width() / 2);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void Picture::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    if (!isEnabled())
        painter.setOpacity(0.45);
    drawPicture(painter, rect(), m_name);
}
