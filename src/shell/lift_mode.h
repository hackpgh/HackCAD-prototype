/**
 * @file
 * The panel of a lift mechanism in the Assembly workspace (DLG-MOTION-06, R-MOT-015).
 */
#pragma once

#include "assembly_tool.h"

#include <QString>

class LibraryRail;
class LiftChecks;
class LiftPanel;

/** Keeps the panel in step with the checks. It picks nothing in the view, so the clicks there go on to the parts. */
class LiftMode : public AssemblyTool {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    LiftMode(const ModeHost &host, AssemblyWork &work, LiftChecks &checks, QObject *parent);

    LiftPanel &panel() const { return *m_panel; }
    /** Whether an instance, by its ID, is a mechanism with springs. */
    bool isMechanism(const QString &instance) const;
    /** Opens the panel for the mechanism that an instance belongs to. */
    void open(const QString &instance);
    /** A part was inserted: wanted() comes when it turns out to be a mechanism with springs. An empty ID forgets the last one. */
    void offer(const QString &instance);

    bool accept() override;
    bool box(const render::Rectangle &, bool) override { return false; }
    bool key(QKeyEvent &) override { return false; }
    std::optional<QString> name() const override;

signals:
    /** The panel is to be opened for a mechanism that was just inserted. */
    void wanted(const QString &instance);

protected:
    void tryIt() override;
    void follow() override;
    void forget() override;

private:
    void look();
    void replace();
    void weigh(const QString &part, double kg);

    LiftPanel *m_panel;
    LiftChecks &m_checks;
    LibraryRail &m_library;
    QString m_instance, m_offered;
    QString m_said; ///< What was read out last.
};
