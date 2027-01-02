#include "picture_bytes.h"

#include <QFile>

#include <algorithm>
#include <atomic>
#include <cstring>

namespace {

constexpr qint64 PIECE = 1'000'000;

} // namespace

qint64 picture_bytes::PictureBytes::readData(char *to, qint64 most) {
    m_isStopped = m_isStopped || m_isCancelled.load() || m_until.hasExpired();
    if (m_isStopped)
        return -1;
    const qint64 given = std::clamp<qint64>(m_bytes.size() - m_at, 0, most);
    m_isShort = m_isShort || (given == 0 && most > 0);
    std::memcpy(to, m_bytes.constData() + m_at, size_t(given));
    m_at += given;
    return given;
}

quint64 picture_bytes::numberAt(const QByteArray &bytes, qint64 at, int size) {
    quint64 number = 0;
    for (int i = 0; i < size && at + size <= bytes.size(); ++i)
        number = number << 8 | uchar(bytes[at + i]);
    return number;
}

bool picture_bytes::isWholeJpeg(const QByteArray &bytes) {
    bool isInPoints = false;
    for (qint64 at = 2; at + 1 < bytes.size();) {
        const int mark = uchar(bytes[at + 1]);
        if (uchar(bytes[at]) != 0xFF || mark == 0xFF) { // a point, or filling before a mark
            at = isInPoints ? bytes.indexOf('\xFF', at + 1) : at + 1;
            if (at < 0)
                return false;
        } else if (mark == 0xD9) {
            return true;
        } else if (mark == 0 || (mark >= 0xD0 && mark <= 0xD7)) { // within the points
            at += 2;
        } else {
            isInPoints = isInPoints || mark == 0xDA;
            at += 2 + std::max<qint64>(2, qint64(numberAt(bytes, at + 2, 2)));
        }
    }
    return false;
}

QByteArray picture_bytes::contentOf(QFile &file, qint64 most, const std::atomic<bool> &isCancelled) {
    QByteArray bytes;
    while (!file.atEnd() && bytes.size() < most && !isCancelled.load()) {
        const auto piece = file.read(PIECE);
        if (piece.isEmpty())
            break;
        bytes += piece;
    }
    return bytes;
}
