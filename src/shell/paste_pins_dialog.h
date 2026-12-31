/**
 * @file
 * Paste pin list (SCR-ELEC-06 E3, S3): connections from lines of text, shown before any is made.
 */
#pragma once

#include "apart_reader.h"
#include "widget_forwards.h"

#include <QDialog>
#include <QTimer>

class Project;
class QPlainTextEdit;
class QTableWidget;
class WrappedLabel;

/** Reads the text of the clipboard, or what somebody types, line by line; the good lines are ticked and added as one step (R-ELEC-033). */
class PastePinsDialog : public QDialog {
    Q_OBJECT
public:
    /** Starts with this text. The project must live longer. */
    PastePinsDialog(Project &project, const QString &text, QWidget *parent = nullptr);
    ~PastePinsDialog() override;

    bool isReading() const { return m_soon.isActive() || m_reader.isRunning(); }

private:
    void take(const QJsonObject &preview);
    void count();
    void add();

    Project &m_project;
    QPlainTextEdit *m_text;
    QTableWidget *m_lines;
    WrappedLabel *m_problem;
    QPushButton *m_add;
    QTimer m_soon;        ///< The text is read when somebody stops typing.
    ApartReader m_reader; ///< Last, as it delivers to what is above.
};
