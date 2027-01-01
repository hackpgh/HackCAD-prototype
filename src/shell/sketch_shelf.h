/**
 * @file
 * The Sketches tab, SCR-SKETCH-06: a card for every sketch with its picture, the filters, the empty states and Use here.
 */
#pragma once

#include "overlay_card.h"

#include <QByteArray>
#include <QHash>
#include <QPixmap>
#include <QPoint>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <optional>

class Project;
class QComboBox;
class QLabel;
class QMimeData;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;

/**
 * The pictures of the sketch cards: each sketch seen straight on, 160 x 110 (R-SKT-038 C5), drawn again only when the key that the core
 * gives the sketch is different.
 */
class SketchThumbnails {
public:
    static constexpr int WIDTH = 160, HEIGHT = 110;

    explicit SketchThumbnails(const Project &project) : m_project(project) {}

    /** The picture of a sketch whose drawing has this key, in pixels of a screen with this ratio. */
    QPixmap picture(const QString &sketch, const QByteArray &key, qreal ratio);
    /** Forgets the sketches that are gone. */
    void keepOnly(const QSet<QString> &sketches);
    /** How many pictures were drawn since the start; for tests (TC-3). */
    int drawn() const { return m_drawn; }
    /** The size of the last one, in units of the desktop; for tests. */
    QSize lastSize() const { return m_lastSize; }

private:
    struct Kept {
        QByteArray key;
        qreal ratio = 1;
        QPixmap picture;
    };
    QPixmap draw(const QString &sketch, qreal ratio) const;

    const Project &m_project;
    QHash<QString, Kept> m_kept;
    int m_drawn = 0;
    QSize m_lastSize;
};

/**
 * The page of the Sketches tab around the list that ModelTree fills: the filter row (E2), the cards (E3), what an empty list says (S1,
 * S2) and the choices for the selected card (E4, E5). The cards are the rows of the list, drawn with their picture, part and uses; the
 * filters hide rows.
 */
class SketchShelf : public QWidget {
    Q_OBJECT
public:
    /** The page of a project's sketches around a list that lives as long; `empty` is the text without sketches. */
    SketchShelf(const Project &project, QTreeWidget &list, QLabel &empty, QWidget *parent = nullptr);

    /** Reads the parts, tags and uses of the rows after ModelTree listed them again, and filters them. */
    void refresh();
    /** The sketch that is open, or none, which changes the choices of the selected card (E4, E5). */
    void setSketchOpen(const QString &open);
    /** The part that the member works on: a sketch that is built from what is there cannot be linked into it (R-SKT-044 C3). */
    void setPart(const QString &part);
    /** What a card carries while it is dragged. */
    static QMimeData *dragData(const QString &sketch);
    /** The sketch of a card that is dragged from this HackCAD; empty for anything else. */
    static QString sketchIn(const QMimeData &data);
    /** The tags of a sketch, as the core keeps them. */
    QStringList tagsOf(const QString &sketch) const { return m_tags.value(sketch); }

    /** The filters, for tests and the clear button: an empty text is "all". */
    void filter(const QString &part, const QString &tag, int used);
    /** The pictures of the cards. */
    SketchThumbnails &thumbnails() { return m_thumbnails; }

    static constexpr int ANY = 0, USED = 1, NOT_USED = 2; ///< The third filter.

signals:
    /** Use here ▸ Copy on the selected card (R-SKT-039 C1). */
    void copyWanted(const QString &sketch);
    /** Use here ▸ Linked on the selected card (R-SKT-043 C1). */
    void linkWanted(const QString &sketch);
    /** Add to this sketch or Show as reference on the selected card (R-SKT-040 C1). */
    void useWanted(const QString &sketch, OverlayUse use);
    /** The pointer or the focus is on one of the two. */
    void useHovered(const QString &sketch, OverlayUse use);
    void useLeft();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void apply();
    void fillChoices(QComboBox &box, const QString &all, const QStringList &items);
    QString selectedSketch() const;
    void showChoices();
    void readLoops();
    void dragCard(const QString &sketch);

    const Project &m_project;
    QTreeWidget &m_list;
    QLabel &m_empty;
    QComboBox *m_part, *m_tag;
    QPushButton *m_used, *m_notUsed;
    QWidget *m_filters;
    QWidget *m_noMatch;
    QWidget *m_useChoices;
    QPushButton *m_add, *m_reference;
    QWidget *m_copyChoices;
    QPushButton *m_copy, *m_linked;
    SketchThumbnails m_thumbnails;
    QHash<QString, QStringList> m_tags; ///< By sketch.
    QHash<QString, QString> m_loops;    ///< By sketch: why it cannot be linked into m_into.
    QString m_into;                     ///< The part the member works on.
    QString m_open;                     ///< The open sketch; empty while there is none.
    std::optional<QPoint> m_pressed;    ///< Where a card was pressed that may be dragged.
};
