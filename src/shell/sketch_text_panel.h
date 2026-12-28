/**
 * @file
 * The panel of a line of text in a sketch: its words, font, height and alignment (R-SKT-042).
 */
#pragma once

#include <QWidget>

#include <functional>

class Project;
class QButtonGroup;
class QAbstractButton;
class QFormLayout;
class QLabel;
class QPushButton;
class SketchText;
struct ModeHost;
class TextFields;
class ValueField;

/** SCR-SKETCH-05: shown in the Properties panel while a text of the open sketch is being written or changed; the view shows it as it is typed. */
class SketchTextPanel : public QWidget {
    Q_OBJECT
public:
    /**
     * Fills in what the tool is asked to write. All must live longer. Over a narrow window it opens the properties, also when the
     * window becomes narrow while a text is written, and closes them only where it opened them.
     */
    SketchTextPanel(const ModeHost &host, SketchText &tool, QWidget *parent);

    TextFields &text() const { return *m_text; }
    ValueField &height() const { return *m_height; }
    /** The button of an alignment: left, centre or right. */
    QAbstractButton &alignButton(const QString &align) const;
    QPushButton &ok() const { return *m_ok; }

private:
    void refresh();
    void open();
    void edited();
    void accept();
    QString align() const;

    Project &m_project;
    SketchText &m_tool;
    TextFields *m_text;
    ValueField *m_height;
    QButtonGroup *m_align;
    QFormLayout *m_form;
    QLabel *m_problem;
    QPushButton *m_ok;
    std::function<bool(bool)> m_openProperties;
    double m_lastHeight = 0;
    bool m_isFilling = false, m_hasOpened = false;
};
