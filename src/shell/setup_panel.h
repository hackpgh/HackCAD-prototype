/**
 * @file
 * The panel Add setup: how the blank is turned over, and the registration pins that bring it back to its place (DLG-CAM-02).
 */
#pragma once

#include "cam_job.h"
#include "panel_status.h"
#include "tool_panel.h"
#include "turn_picture.h"
#include "widget_forwards.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <array>
#include <optional>

class LengthField;
class Project;
class TurnStills;

/**
 * The turn of the blank before a setup in one sentence, the diameter of the two pins and how far each is from its edge of the blank, and
 * whether their holes line up. Everything it says comes from the core's view `setup_turn`: whoever has the panel reads it after every
 * edited(), hands it to showTurn(), and sends the command. It changes nothing in the project itself.
 */
class SetupPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    explicit SetupPanel(Project &project, QWidget *parent = nullptr);

    /** Starts a further setup of a job. @param travel how far its machine moves, `x` and `y`; empty when that is not known */
    void begin(const CamJob &job, const QJsonObject &travel);
    /** Shows a setup that is there, which Save changes. */
    void edit(const CamJob &job, const CamSetup &setup, const QJsonObject &travel);
    /** The IDs of the job and of the setup, which is empty for a new one. */
    const QString &job() const { return m_job; }
    const QString &setup() const { return m_setup; }

    /** What is chosen, as the view `setup_turn` takes it. */
    QJsonObject question() const;
    /** Shows what the core says about it. */
    void showTurn(const QJsonObject &turn);
    /** The setup as `add_setup` takes it, or `change_setup`. */
    QJsonObject arguments() const;
    /** Whether something was chosen in it since it opened. */
    bool isTouched() const { return m_isTouched; }

    /** Shows three still pictures of the turn, as nothing in the view moves (A1). */
    void setStill(bool isStill);

signals:
    /** The turn is to be shown once more. */
    void replayWanted();

private:
    void start(const CamJob &job, const QString &setup, const QString &flip, const QJsonObject &travel);
    void addFlips(QFormLayout &form);
    void addPins(QFormLayout &form);
    void showPins(const QJsonObject &turn);
    void change();
    QString flip() const;

    QString m_job, m_setup;
    QJsonObject m_travel;
    QJsonArray m_pins;            ///< As the core placed them for what is chosen.
    std::optional<double> m_margin; ///< Another margin of the blank that was taken here.
    double m_needed = 0;          ///< The margin that the core asks for.
    bool m_hasMargin = false;     ///< The blank is the part with a margin, which can be made wider.
    bool m_isFirst = false;       ///< The setup is the first of its job.
    bool m_isFilling = false;     ///< The panel shows something itself; nobody typed.
    bool m_isTouched = false;
    bool m_isTyped = false;       ///< The places of the pins were typed, else the core puts them.
    bool m_isStill = false;

    QLabel *m_heading, *m_sentence, *m_check, *m_notes, *m_pinsHeading, *m_problem;
    std::array<QLabel *, 2> m_sides;
    QButtonGroup *m_flips;
    QPushButton *m_replay, *m_onAxis, *m_useMargin;
    LengthField *m_diameter;
    std::array<LengthField *, 2> m_edges;
    QWidget *m_pinRow = nullptr;
    TurnStills *m_stills;
    QFormLayout *m_form = nullptr, *m_foot = nullptr;
    QPushButton *m_ok = nullptr;
};

/** The blank before, halfway through and after its turn, one below the other (DLG-CAM-02 A1). */
class TurnStills : public QWidget {
public:
    TurnStills();
    void setPicture(const std::optional<TurnPicture> &picture);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::optional<TurnPicture> m_picture;
};
