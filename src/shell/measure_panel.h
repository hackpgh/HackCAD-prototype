/**
 * @file
 * The panel of Measure in the properties (SCR-SHELL-10): the picks, the values and the buttons. It knows nothing of the core.
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <array>
#include <optional>

class QLabel;
class QPushButton;
class QToolButton;

/** One value as the panel shows it: what it is, and the value with its unit, which "Copy" puts on the clipboard. */
struct MeasureValue {
    QString name; ///< Such as "Distance" or "Along X".
    QString text; ///< Such as "45.83 mm".
    bool operator==(const MeasureValue &) const = default;
};

/** What the panel shows: its state, as the tests read it (SCR-SHELL-10 S1 to S5). */
struct MeasureShown {
    QStringList picks;                ///< "Edge of Extrude 1", one or two; none in S1 (E1).
    std::optional<MeasureValue> main; ///< The size of the one pick, or the value between the two (E2, S2, S3).
    QList<MeasureValue> more;         ///< Only those that apply (E3).
    QString prompt;                   ///< What to click next: S1, S2; empty with two picks.
    QString contact;                  ///< "Touching" or "Overlapping" when the two picks are 0 apart (S4); empty otherwise.
    QString problem;                  ///< Why a pick was cleared, such as "The picked edge is gone" (S5), or why there is no value.
    bool operator==(const MeasureShown &) const = default;
};

/** The picks, the main value, the more values with a Copy button each, and Clear and Done. */
class MeasurePanel : public QWidget {
    Q_OBJECT
public:
    explicit MeasurePanel(QWidget *parent = nullptr);

    /** Shows the picks and the values. */
    void show(const MeasureShown &shown);
    /** What it shows. */
    const MeasureShown &shown() const { return m_shown; }
    using QWidget::show;

signals:
    /** The cross of a pick was clicked: 0 for the first one. */
    void pickCleared(int pick);
    /** "Clear" (E6). */
    void cleared();
    /** "Done" (E6). */
    void done();

private:
    /** A value with its name and its Copy button. */
    struct Row {
        QWidget *row = nullptr;
        QLabel *name = nullptr, *value = nullptr;
        QPushButton *copy = nullptr;
    };
    static constexpr int MORE = 6; ///< The most values that apply to any picks.

    Row addRow(bool large);
    static void fill(const Row &row, const std::optional<MeasureValue> &value);

    MeasureShown m_shown;
    std::array<QLabel *, 2> m_picks{};
    std::array<QToolButton *, 2> m_crosses{};
    Row m_main;
    QWidget *m_moreBox = nullptr;
    std::array<Row, MORE> m_more;
    QLabel *m_say = nullptr;     ///< The prompt, or that they touch.
    QLabel *m_problem = nullptr; ///< In the colour of what is wrong.
};
