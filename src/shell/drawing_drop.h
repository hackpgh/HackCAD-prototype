/**
 * @file
 * Bringing a file to a tool that makes something of it: dropped on the view, or asked for. Drawings (SCR-MODEL-14 I1), and the depth
 * pictures of reliefs (DLG-CAM-05 E1).
 */
#pragma once

#include <QObject>
#include <QPointF>
#include <QString>
#include <QStringList>

#include <functional>

class Project;
class QMimeData;
class Settings;
class Viewport;

/** Takes an SVG or DXF file, or those that `files` finds, when one is dropped on the view, before the import does. Files of other kinds go on to it. */
class DrawingDrop : public QObject {
    Q_OBJECT
public:
    /**
     * @param isWanted whether its tool takes a file now
     * @param drop takes the path and the place in the view, when the program it came from no longer waits
     * @param files finds those that the tool can use among what is dragged; drawings when it is missing
     */
    DrawingDrop(Viewport &viewport, std::function<bool()> isWanted, std::function<void(const QString &path, const QPointF &at)> drop, QObject *parent,
                std::function<QStringList(const QMimeData &data)> files = {});

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Viewport &m_viewport;
    std::function<bool()> m_isWanted;
    std::function<void(const QString &, const QPointF &)> m_drop;
    std::function<QStringList(const QMimeData &)> m_files;
};

/** Asks which file to open, starting in the folder of the project; empty for none. */
QString askForFile(const Project &project, const Settings &settings, Viewport &viewport, const QString &title, const QString &filter);

/** Asks which drawing file, starting in the folder of the project; empty for none. */
QString askForDrawing(const Project &project, const Settings &settings, Viewport &viewport);
