/**
 * @file
 * What a change did to the assembly beside what was asked, told in the hint bar (R-ASM-005 C5).
 */
#pragma once

#include "workspace_mode.h"

#include <QObject>
#include <QString>
#include <QTimer>

#include <optional>

/** Says for a while that a part was moved, such as by a limit that a parameter made smaller, whatever tab is open. */
class MateNotice : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Listens to the project of the host. */
    MateNotice(const ModeHost &host, QObject *parent);

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return !m_text.isEmpty(); }

private:
    void tell(const QString &text);

    QString m_text;
    QTimer m_end;
};
