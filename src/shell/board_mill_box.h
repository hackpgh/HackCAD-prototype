/**
 * @file
 * What the panel of a board says about milling it (SCR-ELEC-02 E17, E18, S9, R-ELEC-016).
 */
#pragma once

#include "widget_forwards.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QWidget>

class PlaceList;
class WrappedLabel;

/**
 * The button that makes the milling job of a board, brings it up to the board or goes to it, what stands in the way of that, and the
 * gaps that the bit of the job cannot cut. It sends nothing: whoever has it does what was wanted and hands back what the core says.
 */
class BoardMillBox : public QWidget {
    Q_OBJECT
public:
    explicit BoardMillBox(QWidget *parent = nullptr);

    /** Shows what the view `mill_board` says; hidden for an empty one. */
    void showRead(const QJsonObject &read);
    /** Shows why it was not done. What somebody can answer, a machine or open connections, is asked for below. */
    void refuse(const QString &problem);
    /** Takes back what refuse() showed. */
    void clearRefusal() { refuse({}); }
    /** The machine that was chosen here; empty for none. */
    QString machine() const;
    /** The button waits for an answer. */
    void setBusy(bool isBusy);

signals:
    /** The board is to be milled, or its job brought up to it. @param isOpenFine with the connections that are still open */
    void millWanted(bool isOpenFine);
    /** The isolation of the job is to be opened, for a finer bit. */
    void finerWanted();
    /** A place on the board is to be shown. */
    void placeWanted(const QPointF &at);

private:
    void showAll();

    QJsonObject m_read;
    QString m_refused;
    QPushButton *m_mill, *m_confirm, *m_finer;
    WrappedLabel *m_state, *m_problem;
    QWidget *m_machineRow;
    QComboBox *m_machine;
    PlaceList *m_gaps, *m_left;
};
