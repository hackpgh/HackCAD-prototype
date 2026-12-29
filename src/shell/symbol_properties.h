/**
 * @file
 * The symbols of faces in the properties of the Drawing workspace: the finish that is given or chosen, and the panel Tolerance
 * (SCR-DRAW-01 E7, E8, R-DRW-010, R-DRW-011).
 */
#pragma once

#include "apart_reader.h"

#include <QJsonObject>
#include <QPointer>
#include <QString>
#include <QWidget>

struct ModeHost;
struct SheetEdge;
class DrawingPage;
class FaceTool;
class FinishChoice;
class GeometricPanel;
class Project;
class QLabel;

/**
 * Follows the tools Finish symbol and Tolerance, and the symbol that is chosen on the sheet. A face that is clicked to be measured from
 * gets a letter, unless it has one, and that goes into the frame.
 */
class SymbolProperties : public QWidget {
    Q_OBJECT
public:
    /** Builds it into the properties. The page and its tool may be deleted first. */
    SymbolProperties(const ModeHost &host, DrawingPage &page, FaceTool &tool);

    GeometricPanel &panel() const { return *m_panel; }
    FinishChoice &finish() const { return *m_finish; }
    /** Shows what the tool or the chosen symbol needs, or nothing. What was typed for the same one stays. */
    void showNow(bool isOpen);
    /** Whether the panel is being filled. */
    bool isReading() const { return m_reading.isRunning(); }

private:
    void read();
    void take(const QJsonObject &answer);
    void accept();
    void cancel();
    void giveFinish();
    void useAsDatum();
    void takeDatum(const SheetEdge &face);
    void chooseNewFrame();

    Project &m_project;
    QPointer<DrawingPage> m_page;
    QPointer<FaceTool> m_tool;
    QLabel *m_heading;
    FinishChoice *m_finish;
    GeometricPanel *m_panel;
    QJsonObject m_subject; ///< What the panel is about: a `face`, or a `sheet` and a `tolerance`.
    QString m_mark;        ///< The finish symbol that is chosen.
    QJsonObject m_awaited; ///< A face that was given a letter, which the next answer tells.
    ApartReader m_reading; ///< Last, so that its thread ends before the rest goes.
};
