/**
 * @file
 * What joints did to the lengths of the parts, said once after they were made (R-WOOD-007 C2, SCR-WOOD-03 E5).
 */
#pragma once

#include "scene.h"
#include "view_layer.h"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include <memory>
#include <vector>

class Project;
class QLabel;
class Viewport;
struct ModeHost;

namespace render {
struct Image;
}

/**
 * After joints were made: "8 joints · 4 parts got longer" in the properties, with those parts in the accent colour in the view and on
 * each of them what it got, such as "+1 in tenon, 2 ends", so that it is not told by colour alone. Where the properties are folded
 * away, as in a narrow window, the line stands at the bottom of the view. It stays until the next thing somebody does: another
 * selection, a click on an empty place, a tool, a change or another project.
 */
class LongerParts : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** A part that got longer. */
    struct Part {
        QString body, name, note;
    };

    explicit LongerParts(const ModeHost &host);
    ~LongerParts() override;

    /** Tells of these joints, which are the ones just made; what the selection does before the events run again does not end it. */
    void tell(const QStringList &joints);
    /** Ends it. */
    void clear();

    /** "8 joints · 4 parts got longer"; empty while there is nothing to tell. */
    const QString &words() const { return m_words; }
    const QList<Part> &parts() const { return m_parts; }

    void draw(render::View &view, const ViewColours &colours) override;
    bool click(const QPointF &at) override;

protected:
    /** Draws the words elsewhere when a card over the view opens, moves or folds. */
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void acted();

    Project &m_project;
    Viewport &m_viewport;
    QPointer<QLabel> m_line; ///< The layout of the properties owns it.
    QString m_words;
    QList<Part> m_parts;
    bool m_isNew = false; ///< The tool that made the joints is still ending.
    double m_ratio = 0;
    std::vector<std::shared_ptr<render::Image>> m_notes; ///< The pictures of the notes, at m_ratio.
    std::shared_ptr<render::Image> m_told;               ///< The picture of the line, likewise.
};
