/**
 * @file
 * The panel of the isolation of one side of a circuit board (SCR-CAM-05 E3, E4, R-CAM-035).
 */
#pragma once

#include "tool_panel.h"
#include "vec.h"
#include "widget_forwards.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

class BoardSource;
class LengthField;
class PlaceList;
class HeightChoice;
class Project;
class RateField;
class WrappedLabel;
struct CamJob;
struct CamOperation;

/** A place where the bit does not fit between two nets, so that they stay joined. */
struct CopperGap {
    render::Vec3 at; ///< On the model.
    QString text;
};

/**
 * One isolation of a job: its bit, how deep, how many passes and how far they overlap, the speeds, and the gaps that the bit cannot enter.
 * What is typed or chosen counts at once: whoever has the panel sends it and hands back what the core says about it.
 */
class IsolationPanel : public ToolPanel {
    Q_OBJECT
public:
    explicit IsolationPanel(Project &project, QWidget *parent = nullptr);

    /** Empties the panel for this operation. */
    void begin(const QString &operation);
    const QString &operation() const { return m_operation; }
    /** The machine of the job as its library has it, whose limits the numbers keep. */
    void setMachine(const QJsonObject &machine);
    /** Shows the operation as the job has it. */
    void showOperation(const CamOperation &operation);
    /** Shows what the core says about it. @param read one of `isolations` of the view `board_milling` @param drills what bits the holes need */
    void showIsolation(const QJsonObject &read, const QStringList &drills);
    /** Shows from which board of the project the job comes, and the texts that belong to it. */
    void showSource(const CamJob &job);
    BoardSource &source() const { return *m_source; }
    HeightChoice &heights() const { return *m_heights; }
    /** Shows the height map of its setup, as the view `height_map` of the core has it; empty while it is not known. */
    void showHeights(const QJsonObject &map);
    /** Shows what of the board the job does not make, each with its `text` and `at` in the model. */
    void showLeft(const QJsonArray &left);
    /** Takes a bit of the library for it, as somebody chose it. */
    void setBit(const QJsonObject &bit);
    /** Shows why the last change was not made. */
    void refuse(const QString &reason);

    const QList<CopperGap> &gaps() const { return m_gaps; }
    /** Which gap is chosen, from 0 on; -1 for none. */
    int gap() const;

signals:
    /** The operation is to be changed: the arguments of `change_operation`. */
    void changeWanted(const QJsonObject &args);
    /** Another bit is to be chosen from the library. */
    void otherBitWanted();
    /** Somebody went to a gap, from the list or with the keys. */
    void gapChosen(int gap);
    /** A place where something is left out is to be shown. */
    void placeChosen(const CopperGap &place);
    /** gaps() is different. */
    void gapsChanged();

private:
    QWidget *makeCut();
    QWidget *makeGaps();
    void change(const QString &key, const QJsonValue &value);
    void send(QJsonObject args);
    void showProblems();
    void showChecks();
    void showGaps(const QJsonObject &read);

    QString m_operation, m_tool, m_refused, m_problem, m_ownProblem;
    QJsonObject m_machine, m_offer;
    QList<CopperGap> m_gaps;
    bool m_isFilling = false;

    QLabel *m_heading, *m_picture, *m_bit;
    LengthField *m_depth;
    QSpinBox *m_passes, *m_overlap;
    RateField *m_speed, *m_feed, *m_plunge;
    WrappedLabel *m_summary, *m_path, *m_troubles, *m_warnings, *m_gapsText, *m_drills;
    QStringList m_said; ///< The warnings of the operation.
    QWidget *m_gapPart = nullptr;
    QListWidget *m_list;
    QPushButton *m_offered;
    BoardSource *m_source;
    PlaceList *m_left;
    HeightChoice *m_heights;
    QLabel *m_checks;
    bool m_isLevelled = false, m_isOwnBoard = false;
};
