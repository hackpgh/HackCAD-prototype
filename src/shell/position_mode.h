/**
 * @file
 * Positioning whole parts with rules, such as "centre on" and "distance" (R-ASM-011, SCR-ASM-04).
 */
#pragma once

#include "apart_reader.h"
#include "assembly_tool.h"
#include "position_clash.h"
#include "position_panel.h"

#include <QJsonObject>
#include <QList>
#include <QPointF>
#include <QString>
#include <QStringList>

#include <optional>

/**
 * Picks parts and places on them, and makes, changes and removes the rules that position them, each as one step of undo. The part picked
 * first is the one that moves. Rules without a value are made by their button; the others show where the part would go until OK. A rule that
 * cannot hold beside the others changes nothing, and a card says which one is in the way.
 */
class PositionMode : public AssemblyTool {
    Q_OBJECT
public:
    PositionMode(const ModeHost &host, AssemblyWork &work, QObject *parent);
    ~PositionMode() override;

    PositionPanel &panel() const { return *m_panel; }
    /** Opens the panel for what is chosen. */
    void open();
    bool accept() override;
    void escape() override;
    /** Whether the core still works out where the parts would go. */
    bool isTrying() const { return m_trial.isRunning(); }

    void draw(render::View &view, const ViewColours &colours) override;
    void hover(const std::optional<QPointF> &at) override;
    bool click(const QPointF &at) override;
    bool press(const QMouseEvent &event, bool twice) override;

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;

protected:
    void tryIt() override;
    void follow() override;
    void forget() override;

private:
    /** A part, or a place on it. */
    struct Pick {
        QString instance;  ///< Its ID in the open sub-assembly.
        QString words;
        QJsonObject place; ///< As the commands take it.
        std::optional<render::Item> item; ///< The face or edge in the view; the whole part without one.

        bool isWhole() const { return !place.contains(QLatin1String("on")); }
    };
    /** The rule that is made or changed now. */
    struct Draft {
        QString kind;
        QString placing; ///< Its ID when it is there already.
        QString along;
        QString before;  ///< The value that it had, as it is shown.
        qsizetype next = -1;       ///< Which pick the next click replaces; -1 for the last.
        bool hasOtherEnds = false; ///< Another one was picked.
        bool hasOtherWay = false;  ///< Another direction was chosen.
        bool awaitsValue = false;  ///< It gets the value that is measured now.
    };

    void take(const Pick &pick);
    void takeChosen();
    Pick wholeOf(const QString &instance) const;
    QStringList fitting() const;
    void drop(int pick);
    void start(const QString &kind);
    void edit(const QString &placing, bool again);
    void leaveDraft();
    QString type() const;
    std::optional<QJsonObject> arguments() const;
    bool make(const QString &type, const QJsonObject &args);
    void done();
    void show(const QJsonObject &answer);
    void ask(const QJsonObject &answer);
    void refresh();

    PositionPanel *m_panel; ///< Goes with the properties.
    QList<Pick> m_picks;
    std::optional<Draft> m_draft;
    std::optional<render::Item> m_hovered;
    std::optional<render::Item> m_onWhole; ///< The face by which the part that moves was picked as a whole.
    QString m_state; ///< How firmly the part is placed, as it was read out last.
    QString m_refusedType;
    std::optional<QJsonObject> m_refused; ///< The arguments of a command that was refused, while the reason is asked for or answered.
    QList<QStringList> m_ways;            ///< What each way of the card takes away.
    PositionClash m_clash;
    ApartReader m_trial; ///< The last member: it ends first.
};
