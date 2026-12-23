/**
 * @file
 * The ways a body can lie on the bed, as cards to choose from (R-PRT-006 C1 to C8, SCR-PRINT-02).
 */
#pragma once

#include "latest_job.h"
#include "view_layer.h"

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QString>
#include <QWidget>

#include "scene.h"

#include <memory>
#include <optional>
#include <vector>

class Project;
class QFrame;
class QGridLayout;
class QKeyEvent;
class QLabel;
class QPushButton;
class Viewport;
struct hc_apart;

/**
 * Orient, in the properties of the Print tab: the core compares the sides a body can lie on beside the window (the view
 * `print_orient`), and the panel shows two to six of them as cards, the recommended one first with a badge and the reason in one line.
 * Each card shows the body standing on the bed, its finish, its supports and its height; hovering one shows the body so in the view, a
 * click marks it, and Use this (or Enter, or a double click) keeps the marked one as the body's orientation, one step of undo. With Pick a face, a click on a flat face of the body in the
 * view makes a card of that face. Esc closes the panel and keeps the orientation the body had.
 */
class OrientPanel : public QWidget, public ViewLayer {
    Q_OBJECT
public:
    OrientPanel(Project &project, Viewport &viewport);
    ~OrientPanel() override;

    /** Compares the ways a body can lie, and shows the cards when they come. */
    void open(const QString &body);
    /** Closes the panel; the body keeps how it lay (I3). */
    void close();
    bool isOpen() const { return !m_body.isEmpty(); }
    const QString &body() const { return m_body; }
    /** Whether the cards are still being looked for (S1). */
    bool isComparing() const { return m_comparing; }
    /** The cards as they are shown, the first one recommended. */
    const QList<QFrame *> &cards() const { return m_cards; }
    /** The card that Use this and Enter keep: the first one until another is clicked; -1 without cards. */
    qsizetype marked() const { return m_marked; }
    /** Marks a card, as a click on it does. */
    void mark(qsizetype card);
    QPushButton &useButton() const { return *m_use; }
    /** Keeps the way of a card as the body's orientation, and closes the panel. */
    void use(qsizetype card);
    /** Shows the body as a card has it in the view (I2), or as it is, for a negative index. */
    void showGhost(qsizetype card);

    bool click(const QPointF &at) override;

signals:
    /** A way was kept, or the panel closed. */
    void finished();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    struct Asked {
        QString body;
        int face = 0; ///< A face that was picked, from 1; 0 to compare all ways.
        std::shared_ptr<hc_apart> apart;
    };
    void ask(int face);
    void found(const Asked &asked, const std::optional<QByteArray> &text);
    void clearCards();
    QFrame *addCard(const QJsonObject &way, const QString &badge);
    void placeCards();
    QString sentenceOf(const QJsonObject &way) const;

    Project &m_project;
    Viewport &m_viewport;
    QString m_body, m_name;
    bool m_comparing = false;
    QLabel *m_title, *m_state, *m_why;
    QWidget *m_box;
    QGridLayout *m_grid;
    QPushButton *m_pick, *m_close, *m_use;
    qsizetype m_marked = -1;
    QList<QFrame *> m_cards;
    std::vector<QJsonObject> m_ways; ///< Of each card.
    std::vector<std::shared_ptr<const render::Body>> m_ghosts; ///< Of each card, made when first shown.
    LatestJob<Asked, std::optional<QByteArray>> m_job; ///< Last, so that its thread ends before the rest goes.
};
