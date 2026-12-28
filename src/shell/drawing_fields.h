/**
 * @file
 * The rows for a drawing file in the panels that put one on a face: which file, how wide, and what is open in it (R-FEAT-027).
 */
#pragma once

#include "drawing_file.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

#include <functional>

class DrawingPicture;
class Project;
class QCheckBox;
class QEvent;
class QFormLayout;
class QLabel;
class QLineEdit;
class QToolButton;
class QWidget;
class ValueField;
class WrappedLabel;

/**
 * The name of the file with a cross, its width, which starts at the size in the file (SCR-MODEL-14 E3), and what the file has with Show,
 * a picture of it that marks the open ends, and "Close gaps under 0.01 mm" (E9). Files are read beside the window; one that cannot be
 * used says why.
 */
class DrawingFields : public QObject {
    Q_OBJECT
public:
    DrawingFields(Project &project, QObject *parent);

    /** Adds the rows to a form. */
    void addTo(QFormLayout &form);
    /** Shows or hides them. */
    void show(bool shown);
    /** Starts again without a file. */
    void reset();
    /** Shows a drawing that the project has already, with the text of its width; empty for the size in the file. */
    void load(const QString &file, const QJsonObject &report, bool closeGaps, const QString &width);
    /** Reads a file; edited() follows when it is read. */
    void read(const QString &path);
    /** Says how a file is asked for; for tests, and for the folder to start in. */
    void setAsk(std::function<QString()> ask) { m_ask = std::move(ask); }

    /** Whether there is a drawing to use. */
    bool hasDrawing() const { return !m_file.isEmpty(); }
    bool isReading() const { return m_reader.isReading(); }
    /** Why the file cannot be used; empty when it can or there is none. */
    const QString &problem() const { return m_problem; }
    /** "14 closed outlines · 2 open". */
    QString report() const;
    /** Whether the open ends are to be marked in the view too. */
    bool showsEnds() const;
    /** Adds `file`, `drawing`, `width` and `closeGaps` to the arguments of a command. Parameters the width makes are read from `width()`. */
    void addArguments(QJsonObject &args) const;
    /** Puts the width that was typed to use; false, with the focus on it, when it has no value. */
    bool enter();
    /** Puts the focus on the first thing to fill in. */
    void focus();

    ValueField &width() const { return *m_width; }
    QToolButton &fileButton() const { return *m_choose; }
    QToolButton &showButton() const { return *m_show; }
    QCheckBox &closeGaps() const { return *m_close; }
    QLabel &reportLabel() const;
    /** The report with its button, the picture of the open ends and "Close gaps". */
    QWidget &reportRow() const { return *m_reportRow; }

signals:
    /** Another file, width or choice. */
    void edited();
    /** Enter was pressed in a field. */
    void entered();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void take(const DrawingRead &read);
    void showReport();
    /** Makes the report as high as its words need at its width. */
    void fitReport();
    void showRows();
    void changed();

    Project &m_project;
    std::function<QString()> m_ask;
    QToolButton *m_choose, *m_clear, *m_show;
    WrappedLabel *m_report;
    QCheckBox *m_close;
    ValueField *m_width;
    DrawingPicture *m_picture;
    QFormLayout *m_form = nullptr;
    QWidget *m_fileRow = nullptr, *m_widthRow = nullptr, *m_reportRow = nullptr;
    QString m_file, m_kept, m_problem, m_reading;
    QJsonObject m_read;
    bool m_shown = true, m_filling = false;
    DrawingFile m_reader; // last: it ends its job first
};
