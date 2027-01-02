/**
 * @file
 * The card with the steps of a tool at the top of the properties (SCR-HELP-02).
 */
#pragma once

#include "tool_steps.h"

#include <QWidget>

class SentenceButton;
class QGridLayout;

/**
 * Lists the steps of the active tool with a mark at those that are done, or has one line with how far the member is. Where the list
 * would take more than a quarter of the panel it is in, it starts as the line too, so that the fields of the tool keep their place. A
 * click on the line opens the list and closes it. It only shows: no step holds anything back (R-TYPE-013 C4).
 */
class StepCard : public QWidget {
    Q_OBJECT
public:
    /** How much it shows; `Line` is for a tool that the member has learned. */
    enum class Form { None, Line, Full };

    /** An empty card for this panel, which must live longer. */
    explicit StepCard(QWidget &panel);

    /**
     * Shows the steps of a tool.
     * @param tool whose steps these are: the list of another one starts closed or open anew
     * @param end what is left to do when all steps are done
     */
    void show(const QString &tool, const QList<StepTracker::State> &steps, const QString &end, Form form);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void write();
    void fit();
    void tell(const QList<StepTracker::State> &before);
    int current() const;

    QWidget &m_panel;
    SentenceButton *m_line;
    QWidget *m_list;
    QGridLayout *m_rows;
    QString m_tool, m_end;
    QList<StepTracker::State> m_steps;
    Form m_form = Form::None;
    bool m_isOpened = false; ///< The member opened the list with the line.
};
