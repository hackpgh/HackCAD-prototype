/**
 * @file
 * What the Assembly tab shows in Properties to pull the parts apart and to find those that share volume (SCR-ASM-02).
 */
#pragma once

#include "explode_controls.h"
#include "interference_check.h"
#include "widget_forwards.h"

#include <QList>
#include <QPushButton>
#include <QString>
#include <QWidget>

/** Two parts and what is between them; pressing it shows the place. An overlap that nobody meant has a red edge and says how much. */
class OverlapCard : public QPushButton {
    Q_OBJECT
public:
    enum class Kind {
        clash, ///< Volume that they share by mistake.
        meant, ///< Volume that they share for a reason, which it says.
        gap,   ///< The room between them.
    };

    OverlapCard(const FitPlace &place, Kind kind, QWidget *parent = nullptr);

    const FitPlace &place() const { return m_place; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void colourSize();

    FitPlace m_place;
    const Kind m_kind;
    QLabel *m_size = nullptr; ///< Of a clash.
};

/** The slider and the build order, and below them the check for interference. It shows what it is given and says what somebody wants. */
class ExplodePanel : public QWidget {
    Q_OBJECT
public:
    /** Of longer lists it shows so many and says how many more there are. */
    static constexpr int MOST_CARDS = 60;

    explicit ExplodePanel(QWidget *parent = nullptr);

    ExplodeControls &controls() const { return *m_controls; }
    /** `shown`, `open` or `closed`. */
    QString positions() const;
    /** Whether bodies that are there only for reference are checked too. */
    bool references() const;
    /** How many bodies a check would look at now, and whether they are placed parts. */
    void showBodies(int bodies, bool placed);
    void showCheck(const InterferenceCheck &check);
    /** Why the order could not be changed; empty hides it. */
    void showProblem(const QString &reason);
    /** Puts the keyboard on the button of the check and scrolls to it. */
    void enterCheck();

signals:
    void checkWanted();
    void stopWanted();
    /** The positions or the bodies for reference are others. */
    void optionsChanged();
    void showWanted(const FitPlace &place);

protected:
    void changeEvent(QEvent *event) override;

private:
    struct Group {
        QWidget *box;
        QLabel *heading;
        QVBoxLayout *cards;
        QLabel *more;
        OverlapCard::Kind kind;
        QList<FitPlace> shown;
    };

    Group addGroup(QVBoxLayout &column, const QString &heading, QLatin1StringView clause, OverlapCard::Kind kind);
    void fill(Group &group, const QList<FitPlace> &places);
    void showState(const InterferenceCheck &check);
    void nameButton();
    void colour();

    ExplodeControls *m_controls;
    QLabel *m_problem, *m_note;
    QComboBox *m_positions;
    QCheckBox *m_references;
    QLabel *m_state;
    QPushButton *m_check;
    Group m_overlaps{}, m_meant{}, m_nearest{};
    QLabel *m_unchecked;
    int m_bodies = 0;
    bool m_isRunning = false;
    enum class Tone { plain, right, wrong, check } m_tone = Tone::plain;
};
