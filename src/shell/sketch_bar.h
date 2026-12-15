/**
 * @file
 * The controls of a sketch around the 3D view: its toolbar and its banner.
 */
#pragma once

#include <QFrame>
#include <QList>
#include <QWidget>

class QAction;
class QPushButton;
class ToolStrip;

/**
 * The toolbar of a sketch, SCR-SKETCH-01.E1 and E2, which is in the place of the Model toolbar while a sketch is open. The
 * drawing tools are not built yet and say so.
 */
class SketchBar : public QWidget {
    Q_OBJECT
public:
    explicit SketchBar(QWidget *parent = nullptr);

signals:
    /** The button "Finish sketch". */
    void finishWanted();

protected:
    void changeEvent(QEvent *event) override;

private:
    void useFont();

    ToolStrip *m_strip;
    QPushButton *m_finish;
};

/** Says that a sketch lost its face, SCR-SKETCH-01.S7. */
class LostFaceBanner : public QFrame {
    Q_OBJECT
public:
    explicit LostFaceBanner(QWidget *parent = nullptr);

signals:
    /** The button "Pick a new face". */
    void pickWanted();
};
