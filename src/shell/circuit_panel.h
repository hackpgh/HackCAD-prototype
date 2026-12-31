/**
 * @file
 * What is lit in the views of the circuit, in words: a part with the nets of its pins and where it sits, or a net with its pins (SCR-ELEC-03).
 */
#pragma once

#include "circuit_mark.h"

#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QWidget>

class QLabel;
class QVBoxLayout;

/** Stands in the properties. It only tells: the circuit is changed on the boards. */
class CircuitPanel : public QWidget {
    Q_OBJECT
public:
    CircuitPanel();

    /**
     * Tells of what is lit.
     * @param circuit an answer of the view `netlist`
     * @param boards  the boards that are in view, each with what it is called: answers of the views `board` and `proto_board`
     */
    void tell(const CircuitMark &mark, const QJsonObject &circuit, const QList<QPair<QString, QJsonObject>> &boards);
    /** What is told now, the title first. */
    QStringList told() const { return m_told; }

private:
    void tellPart(const QString &part, const QJsonObject &circuit, const QList<QPair<QString, QJsonObject>> &boards);
    void tellNet(const CircuitMark &mark, const QJsonObject &circuit);

    QLabel *m_title;
    QVBoxLayout *m_rows = nullptr;
    QStringList m_told;
};
