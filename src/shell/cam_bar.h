/**
 * @file
 * The bar of the CAM tab (SCR-CAM-01 E1).
 */
#pragma once

#include <QList>
#include <QString>
#include <QWidget>

class QAction;
class ToolStrip;

/**
 * Job setup, Add setup, the cuts, and Simulate, Post G-code and Setup sheet. Those that cannot be used look so and keep the keyboard
 * focus, so that their reason can be read there as well as under the pointer: "create a job first", or that a later version brings them.
 */
class CamBar : public QWidget {
    Q_OBJECT
public:
    explicit CamBar(QWidget *parent = nullptr);

    /** Shows what can be used, with a job or without one. */
    void showJob(bool hasJob);
    /** Why a tool cannot be used now, by the name of its action such as `cam-simulate`; empty when it can. */
    QString reason(const QString &action) const;

signals:
    void jobWanted();
    /** Another setup is to be added. */
    void setupWanted();
    /** A circuit board is to be taken from the files of its copper. */
    void boardWanted();
    /** A relief is to be made from a picture or a model (DLG-CAM-05 I1). */
    void reliefWanted();
    /** The setup sheet is to be shown. */
    void sheetWanted();
    /** A cut of this type is to be planned, by its ID in the schema such as `pocket`. */
    void cutWanted(const QString &type);
    void simulateWanted();
    /** The files for the machine are to be made. */
    void postWanted();

private:
    QAction *m_job, *m_setup, *m_board, *m_relief;
    QList<QAction *> m_cuts; ///< In their order.
    QList<QAction *> m_ends;
    ToolStrip *m_strip;
    bool m_hasJob = true;
};
