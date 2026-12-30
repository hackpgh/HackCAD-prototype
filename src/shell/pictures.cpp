#include "pictures.h"

#include "interface_scale.h"
#include "pictures_shapes.h"

#include <QFont>
#include <QIconEngine>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <utility>

namespace {

using pictures::LINE, pictures::NONE;

constexpr QRgb GROUND = 0xf1f3f5;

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

/** Draws a picture of drawPicture() at the size it is asked for, so it is never scaled from fewer pixels. */
class PictureEngine : public QIconEngine {
public:
    explicit PictureEngine(QString name) : m_name(std::move(name)) {}
    void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State) override {
        painter->save();
        if (mode == QIcon::Disabled)
            painter->setOpacity(0.45);
        drawPicture(*painter, rect, m_name);
        painter->restore();
    }
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override { return scaledPixmap(size, mode, state, 1.0); }
    QPixmap scaledPixmap(const QSize &size, QIcon::Mode mode, QIcon::State state, qreal ratio) override {
        QPixmap pixmap(size * ratio);
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        paint(&painter, QRect(QPoint(), size), mode, state);
        return pixmap;
    }
    QIconEngine *clone() const override { return new PictureEngine(m_name); }
    QString key() const override { return QStringLiteral("hackcad-picture"); }

private:
    QString m_name;
};

} // namespace

void drawToolPicture(QPainter &painter, const QRectF &into, const QString &picture, const QString &name) {
    drawPicture(painter, into, picture);
    if (!picture.isEmpty() || name.isEmpty())
        return;
    painter.save();
    auto font = painter.font();
    font.setPixelSize(std::max(1, int(into.height() * 0.5)));
    font.setBold(true);
    painter.setFont(font);
    painter.setPen(QColor(LINE));
    painter.drawText(into, Qt::AlignCenter, name.left(1).toUpper());
    painter.restore();
}

QIcon pictureIcon(const QString &name) { return QIcon(new PictureEngine(name)); }

void drawPicture(QPainter &painter, const QRectF &into, const QString &name) {
    const bool tool = name.startsWith(QLatin1String("tool-")), hole = name.startsWith(QLatin1String("hole-")), joint = name.startsWith(QLatin1String("joint-")), drawer = name.startsWith(QLatin1String("drawer-")), mate = name.startsWith(QLatin1String("mate-")) || name.startsWith(QLatin1String("link-"));
    QSizeF sheet(112, 72);
    if (tool)
        sheet = QSizeF(56, 40);
    else if (hole)
        sheet = QSizeF(36, 24);
    else if (joint)
        sheet = QSizeF(106, 66);
    else if (drawer)
        sheet = QSizeF(96, 64);
    else if (mate)
        sheet = QSizeF(44, 32);
    else if (name.startsWith(QLatin1String("type-")))
        sheet = QSizeF(280, 110);
    else if (name.startsWith(QLatin1String("board-")) || name.startsWith(QLatin1String("proto-")))
        sheet = QSizeF(170, 84); // design/screens/DLG-ELEC-01/
    double width = 2;
    if (tool || joint || drawer)
        width = 1.3;
    else if (hole || mate)
        width = 1;
    const double scale = std::min(into.width() / sheet.width(), into.height() / sheet.height());
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(into, QColor(GROUND));
    painter.translate(into.center());
    painter.scale(scale, scale);
    painter.translate(-sheet.width() / 2, -sheet.height() / 2);
    for (const auto table : {pictures::kindShapes(), pictures::toolShapes(), pictures::stockShapes()}) {
        for (const auto &shape : table) {
            if (name != QLatin1StringView(shape.picture))
                continue;
            painter.setPen(QPen(QColor(shape.line), width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(shape.fill == NONE ? QBrush(Qt::NoBrush) : QBrush(QColor(shape.fill)));
            painter.drawPath(pathOf(shape.path));
        }
    }
    painter.restore();
}

Picture::Picture(QString name, QSize size, QWidget *parent) : QWidget(parent), m_name(std::move(name)), m_size(size) {
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    whenScaled(*this, [this] {
        setMinimumWidth(scaled(m_size.width() / 2));
        updateGeometry();
    });
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

QSize Picture::sizeHint() const { return scaled(m_size); }

void Picture::setName(const QString &name) {
    m_name = name;
    update();
}

void Picture::setImage(const QImage &image) {
    m_image = image;
    update();
}

void Picture::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    if (!isEnabled())
        painter.setOpacity(0.45);
    if (m_image.isNull()) {
        drawPicture(painter, rect(), m_name);
        return;
    }
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    QRect into(QPoint(), m_image.size().scaled(rect().size(), Qt::KeepAspectRatio));
    into.moveCenter(rect().center());
    painter.drawImage(into, m_image);
}
