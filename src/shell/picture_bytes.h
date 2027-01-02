/**
 * @file
 * The bytes of picture files from strangers, for all that open some: photos (R-ELEC-039) and the depth pictures of reliefs (R-CAM-031).
 */
#pragma once

#include <QByteArray>
#include <QDeadlineTimer>
#include <QIODevice>

#include <atomic>
#include <chrono>

class QFile;

namespace picture_bytes {

constexpr std::chrono::seconds LONGEST_WAIT{30}; ///< A usual photo takes less than one.

/**
 * Gives a reader its bytes in small pieces until somebody cancels or it takes too long, as a small file can be made to keep a reader busy
 * for very long. It also tells whether the reader wanted more than there is: Qt draws a cut off JPEG with a grey rest and calls it good.
 */
class PictureBytes : public QIODevice {
public:
    PictureBytes(const QByteArray &bytes, const std::atomic<bool> &isCancelled) : m_bytes(bytes), m_isCancelled(isCancelled), m_until(LONGEST_WAIT) {
        open(QIODevice::ReadOnly | QIODevice::Unbuffered);
    }
    bool isSequential() const override { return false; }
    qint64 size() const override { return m_bytes.size(); }
    bool seek(qint64 to) override {
        m_at = to;
        return QIODevice::seek(to);
    }
    bool isStopped() const { return m_isStopped; }
    bool isShort() const { return m_isShort; }
    void startAgain() { m_isShort = false; }

protected:
    qint64 readData(char *to, qint64 most) override;
    qint64 writeData(const char * /*from*/, qint64 /*most*/) override { return -1; }

private:
    const QByteArray &m_bytes;
    const std::atomic<bool> &m_isCancelled;
    QDeadlineTimer m_until;
    qint64 m_at = 0;
    bool m_isStopped = false, m_isShort = false;
};

/** A number of `size` bytes, the highest first; 0 behind the end. */
quint64 numberAt(const QByteArray &bytes, qint64 at, int size);

/** Whether a JPEG has its end mark: the lists are skipped by their length, as one can hold a small JPEG, and the points are searched for marks. */
bool isWholeJpeg(const QByteArray &bytes);

/** What an open file has, `most` bytes at the most and a little more, until somebody cancels: a drive in the network can be slow. */
QByteArray contentOf(QFile &file, qint64 most, const std::atomic<bool> &isCancelled);

} // namespace picture_bytes
