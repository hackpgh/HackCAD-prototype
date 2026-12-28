/**
 * @file
 * The tolerance of the dimension that is chosen on a sheet, in the properties of the Drawing workspace (R-MACH-002 C7).
 */
#pragma once

#include <QPointer>
#include <QString>
#include <QWidget>

struct ModeHost;
class DrawingPage;
class Project;
class QPushButton;
class TolerancePanel;

/**
 * A dimension that only the sheet has gets its tolerance here. One that shows a size of the model shows the tolerance which that size
 * has, so it has a button that opens the tool Tolerance on the size.
 */
class SheetTolerance : public QWidget {
    Q_OBJECT
public:
    /** Builds it into the properties. The page may be deleted first. */
    SheetTolerance(const ModeHost &host, DrawingPage &page);

    TolerancePanel &panel() const { return *m_panel; }
    /** Shows the chosen dimension, or nothing when there is none that can have a tolerance. What is typed for the same one stays. */
    void showChosen(bool isOpen);

private:
    void commit();

    Project &m_project;
    QPointer<DrawingPage> m_page;
    TolerancePanel *m_panel;
    QPushButton *m_inModel;
    QString m_dimension; ///< The one that the panel shows.
};
