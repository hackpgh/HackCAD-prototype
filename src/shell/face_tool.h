/**
 * @file
 * The tools of a sheet that take faces of the part: Finish symbol and Tolerance (R-DRW-010, R-DRW-011).
 */
#pragma once

#include "sheet_edges.h"
#include "sheet_paper.h"

#include <QObject>
#include <QPointF>
#include <QString>

#include <optional>

class DrawingPage;
class Project;

/**
 * Takes a face where a view shows it from the side, as a line or a circle. Finish symbol marks each clicked face as machined and stays
 * on. Tolerance keeps the first one, which its panel in the properties is about (SymbolProperties), and hands it the faces clicked after
 * that. For a frame that lost its face or a datum it takes another one (C6).
 */
class FaceTool : public QObject, public SheetTool {
    Q_OBJECT
public:
    enum class Purpose { None, Finish, Tolerance, Face, Datum };

    FaceTool(Project &project, DrawingPage &page);

    /** Starts Finish symbol. */
    void startFinish() { start(Purpose::Finish); }
    /** Starts Tolerance. */
    void startTolerance() { start(Purpose::Tolerance); }
    /** Starts to take what a frame lacks: the face of the datum with this letter, or without one another face for itself. The frame is chosen after that. */
    void startRepair(const QJsonObject &frame, const QString &letter);
    /** Ends the tool. */
    void stop();
    /** Lets the face of Tolerance go, or ends the tool. */
    void stepBack();

    bool isOn() const { return m_purpose != Purpose::None; }
    Purpose purpose() const { return m_purpose; }
    /** What to do next, or why the last click did nothing. */
    QString hint() const;
    /** Whether the faces to pick are known. */
    bool isReady() const { return m_edges.areKnown() && !m_edges.isRunning(); }

    /** The finish in micrometres that Finish symbol gives. */
    double finish() const { return m_finish; }
    void setFinish(double finish);
    /** The face that Tolerance is about; none before the first click. */
    const std::optional<SheetEdge> &face() const { return m_face; }
    void forgetFace();
    /** Whether faces clicked now are wanted as datums; else a click takes another face for the tolerance. */
    void setWantsDatums(bool wants);

    void hover(const QPointF &paper) override;
    void leave() override;
    void press(const QPointF &paper) override;
    void paint(QPainter &painter, const SheetPaper &paper) const override;

signals:
    /** isOn(), face() or hint() is different. */
    void changed();
    /** A face was clicked to be a datum of the tolerance. */
    void datumClicked(const SheetEdge &face);

private:
    void start(Purpose purpose);
    void endRepair();
    void say(const QString &problem);
    void take(const SheetEdge &face);
    void findFaceAgain();

    Project &m_project;
    DrawingPage &m_page;
    Purpose m_purpose = Purpose::None;
    QJsonObject m_frame; ///< That is repaired.
    QString m_letter;    ///< Of the datum that gets another face.
    QString m_sheet, m_problem;
    double m_finish;
    bool m_wantsDatums = false;
    std::optional<SheetEdge> m_face;
    std::optional<QPointF> m_pointer;
    SheetEdges m_edges; ///< Last, so that its thread ends before the rest goes.
};
