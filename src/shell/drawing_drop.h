/**
 * @file
 * Bringing a drawing file to a tool that puts it on a face: dropped on the view, or asked for (SCR-MODEL-14 I1).
 */
#pragma once

#include <QObject>
#include <QPointF>
#include <QString>

#include <functional>

class Project;
class Settings;
class Viewport;

/** Takes an SVG or DXF file that is dropped on the view, before the import does. Files of other kinds go on to it. */
class DrawingDrop : public QObject {
    Q_OBJECT
public:
    /**
     * @param isWanted whether its tool takes a file now
     * @param drop takes the path and the place in the view, when the program it came from no longer waits
     */
    DrawingDrop(Viewport &viewport, std::function<bool()> isWanted, std::function<void(const QString &path, const QPointF &at)> drop, QObject *parent);

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Viewport &m_viewport;
    std::function<bool()> m_isWanted;
    std::function<void(const QString &, const QPointF &)> m_drop;
};

/** Asks which drawing file, starting in the folder of the project; empty for none. */
QString askForDrawing(const Project &project, const Settings &settings, Viewport &viewport);
