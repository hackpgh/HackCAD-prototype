/**
 * @file
 * The fields of the tool Mounting plate in the properties (DLG-ELEC-06).
 */
#pragma once

#include "stocked_panel.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QSet>

class QComboBox;
class QListWidget;

/** The panel of a plate for modules: which ones it carries, its size, its standoffs, and how far the modules are kept apart. */
class MountingPlatePanel : public StockedPanel {
    Q_OBJECT
public:
    MountingPlatePanel(Project &project, QWidget *parent);

    /** Starts again: every module that is free goes on the plate. */
    void reset();
    /** Shows the settings of a plate that is there. */
    void load(const QJsonObject &settings, const QJsonObject &formulas);
    /** Lists the modules of the project again: those that are free, and those of the plate that is open. */
    void readModules();
    /** The steps of the modules that go on the plate. */
    QStringList chosen() const;
    /** The module that the arrow keys move, which is the one that is current in the list; empty for none. */
    QString current() const;
    void setCurrent(const QString &module);
    /** What the panel says, as the command takes it. */
    QJsonObject arguments() const;
    /** Shows what the view `mounting_plate_preview` says. */
    void showPreview(const QJsonObject &preview);

    QListWidget &modules() const { return *m_modules; }
    QComboBox &fit() const { return *m_fit; }
    QComboBox &fixing() const { return *m_fixing; }

signals:
    /** Another module is current. */
    void currentChanged();

private:
    void showSize();

    QListWidget *m_modules;
    WrappedLabel *m_none, *m_stands;
    QComboBox *m_fit, *m_fixing;
    QWidget *m_size = nullptr;
    QStringList m_own;       ///< The modules of a plate that is there.
    QSet<QString> m_leftOut; ///< Those that people took off the list.
    bool m_loads = false;
};
