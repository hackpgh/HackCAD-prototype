/**
 * @file
 * The fields of the Fit tool in the properties panel (SCR-MODEL-09), and the section across the gap that it shows.
 */
#pragma once

#include "tool_panel.h"

#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QString>
#include <QWidget>

#include <utility>

class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QToolButton;

/**
 * A section across the gap between the part that goes in and the wall round it (SCR-MODEL-09 E4, R-FEAT-025 C1): the part on the
 * left, the wall on the right, drawn so large that the gap is at least 20 px wide, with the gap and the scale as text under it (A1).
 */
class GapSection : public QWidget {
    Q_OBJECT
public:
    explicit GapSection(QWidget *parent = nullptr);
    /** Shows a gap per side in mm, with the words of its size; a Press fit draws the part into the wall by the gap. */
    void setGap(double gap, bool press, const QString &words);
    /** How many times larger than real it is drawn. */
    double scale() const { return m_scale; }
    /** How wide the gap is on the screen, in pixels: at least 20. */
    double gapPixels() const { return m_gap * m_scale; }
    /** The text under the picture: the gap and the scale. */
    QString text() const;

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double m_gap = 0.2, m_scale = 100;
    bool m_press = false;
    QString m_words;
};

/**
 * The panel of SCR-MODEL-09: the part that goes in with its size (E1), the fit with its feel and the value it takes (E2), the size
 * that will be made (E3), the section across the gap (E4, opened by itself when a fit is chosen), Test fit, which is the panel's OK
 * (E5), the row of the test sizes to pick the one that fitted (E6) and where the value comes from (E7). It changes nothing in the
 * project: whoever has it sends add_fit_test, and save_fit when a size is picked.
 */
class FitPanel : public ToolPanel {
    Q_OBJECT
public:
    explicit FitPanel(QWidget *parent);

    /** Starts again: no part, the slip fit, the section open. */
    void reset();
    /** The fit chosen: clearance, running, slip or press. */
    QString fit() const;
    void setFit(const QString &fit);
    /** Shows what the view `fit` says of the part and the fit; an empty object shows that no part is picked (S2). */
    void showFit(const QJsonObject &fit);
    /** The sizes of the row "Which one fitted?" (E6), the gaps of the test pieces made last for this part and fit, or around the gap. */
    void setTestSizes(const QList<double> &gaps);
    QList<double> testSizes() const;
    /** Shows why the pieces cannot be made, or what a save did; an empty text takes it away. */
    void refuse(const QString &reason);
    QString problem() const;
    /** Turns Test fit on or off: off while no part is picked. */
    void setAcceptable(bool acceptable);
    bool isAcceptable() const;
    /** Puts the focus in the list of fits. */
    void enter();
    /** Gives the rows their names of SCR-MODEL-09 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    const GapSection &section() const { return *m_section; }
    /** The words the parts show now, for tests: E1, E2's value, E3 and E7. */
    QString partText() const;
    QString valueText() const;
    QString resultText() const;
    QString sourceText() const;

signals:
    /** A size of the row "Which one fitted?" was clicked: the gap in mm to save. */
    void fitted(double gap);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showSection(bool shown);

    bool m_filling = false;
    QLabel *m_part, *m_value, *m_result, *m_source, *m_problem, *m_testLabel;
    QComboBox *m_fit;
    QToolButton *m_sectionButton;
    GapSection *m_section;
    QWidget *m_sectionRow = nullptr, *m_tests, *m_testRow = nullptr, *m_fields;
    QList<QPushButton *> m_testButtons;
    QList<double> m_testGaps;
    QFormLayout *m_form = nullptr;
    QPushButton *m_ok = nullptr;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
};
