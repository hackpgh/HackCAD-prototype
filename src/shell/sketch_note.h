/**
 * @file
 * What the hint bar says for a while about something that just happened in a sketch.
 */
#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

/** A note that stays for 4 s, or until the member does something else when that is later (UXR-SKETCH-003 C2). */
class SketchNote : public QObject {
    Q_OBJECT
public:
    explicit SketchNote(QObject *parent) : QObject(parent) {
        m_rest.setSingleShot(true);
        m_rest.setTimerType(Qt::PreciseTimer); // others may end 5 % early
        connect(&m_rest, &QTimer::timeout, this, &SketchNote::clear);
    }

    /** What it says now; empty for nothing. */
    const QString &text() const { return m_text; }
    /** Says something else. */
    void say(const QString &text) {
        m_rest.stop();
        m_text = text;
        m_since.start();
        emit changed();
    }
    /** The member did something else. */
    void moveOn() {
        if (m_text.isEmpty() || m_rest.isActive())
            return;
        if (const auto been = m_since.elapsed(); been < STAYS)
            m_rest.start(int(STAYS - been));
        else
            clear();
    }
    /** Says nothing any more. */
    void clear() {
        m_rest.stop();
        if (m_text.isEmpty())
            return;
        m_text.clear();
        emit changed();
    }

signals:
    /** text() is different. */
    void changed();

private:
    static constexpr qint64 STAYS = 4000;

    QString m_text;
    QElapsedTimer m_since;
    QTimer m_rest;
};
