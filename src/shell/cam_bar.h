/**
 * @file
 * The bar of the CAM tab (SCR-CAM-01 E1).
 */
#pragma once

#include <QList>
#include <QString>
#include <QWidget>

class QAction;
class QMenu;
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
    /** Another setup is to be added, with the blank turned: `none`, `x` or `y`. */
    void setupWanted(const QString &flip);

private:
    QAction *m_job, *m_setup;
    QList<QAction *> m_cuts, m_ends; ///< Not built yet.
    QMenu *m_flips;
    ToolStrip *m_strip;
    bool m_hasJob = true;
};
