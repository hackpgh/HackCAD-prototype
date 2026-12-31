/**
 * @file
 * The setups of a job with their operations (SCR-CAM-01 E3, E4, A1, A2).
 */
#pragma once

#include "cam_job.h"

#include <QList>
#include <QString>
#include <QTreeWidget>

/**
 * Setup A, setup B and so on, each with its operations in the order they are cut: number, name and bit, and a mark for one that lacks
 * something. A double click or Enter opens an operation, Alt+Up and Alt+Down move an operation, Delete takes one or a setup away, and so does the menu. It changes nothing itself.
 */
class SetupTree : public QTreeWidget {
    Q_OBJECT
public:
    explicit SetupTree(QWidget *parent = nullptr);

    /** Shows these setups; what is chosen stays chosen while it is there. */
    void showSetups(const QList<CamSetup> &setups);
    /** The setup that is chosen, itself or by one of its operations; the first when none is. */
    QString setup() const;
    /** The operation that is chosen; empty while a setup is. */
    QString operation() const;
    /** Chooses an operation or a setup by its ID, if it is there. */
    void choose(const QString &id);

    QSize sizeHint() const override;

signals:
    /** setup() or operation() is different. */
    void setupChosen();
    /** An operation is to go to this place in its setup, counted from 0. */
    void moveWanted(const QString &operation, int to);
    void deleteOperationWanted(const QString &operation);
    void deleteSetupWanted(const QString &setup);
    /** The turn of the blank and the pins of a setup are to be shown. */
    void changeSetupWanted(const QString &setup);
    /** The outlines of a setup are to be saved, as `dxf` or `svg`. */
    void exportWanted(const QString &setup, const QString &format);
    /** The bit and the speeds of an operation are to be shown. */
    void openWanted(const QString &operation);
    /** An operation is to be cut, or left out. */
    void onWanted(const QString &operation, bool on);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    static QString idOf(const QTreeWidgetItem *item);
    void move(int by);
    void remove();

    QList<CamSetup> m_setups;
};
