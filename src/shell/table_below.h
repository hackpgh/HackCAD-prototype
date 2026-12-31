/**
 * @file
 * A table under the view with a panel in Properties, as the wiring list and the pin map have them (SCR-ELEC-06, SCR-ELEC-07).
 */
#pragma once

#include "workspace_mode.h"

#include <QFrame>
#include <QObject>
#include <QPointer>
#include <QString>

class QLabel;
class QTableWidget;

/** Puts both into the window, hidden, and shows and hides them together. A narrow window has its properties opened for them. */
class TableBelow : public QObject {
    Q_OBJECT
public:
    /** Takes over the table and the panel. The title stands on the left over the table. */
    TableBelow(const ModeHost &host, const QString &title, QTableWidget *table, QWidget *panel);
    ~TableBelow() override;

    bool isShown() const;
    void show();
    void hide();
    /** The table with its title. */
    QFrame &frame() const { return *m_frame; }
    /** What stands on the right over the table, such as the total of the list. */
    QLabel &total() const { return *m_total; }

private:
    const ModeHost m_host;
    QPointer<QFrame> m_frame;
    QPointer<QWidget> m_panel;
    QLabel *m_total;
    bool m_opened = false; ///< This opened the properties of a narrow window.
};
