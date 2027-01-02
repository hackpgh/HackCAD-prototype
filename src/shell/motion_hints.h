/**
 * @file
 * The hints on eccentric spacers and belt tension (R-APP-023).
 */
#pragma once

#include "scene.h"
#include "workspace_mode.h"

#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>

class MotionPicture;

/**
 * While no tool is on, says how an eccentric spacer is set when the V-wheel kit that has one was just inserted or is selected, with a
 * picture that moves, and what to do about the tension of a belt when an idler with its slot was just made or is selected, with a link to
 * the topic on the twang test. Both fade like the hints of the tools, and only guided mode shows them.
 */
class MotionHints : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** What Settings::learnedUses() counts them by. */
    static constexpr QLatin1StringView SPACER{"eccentric_spacer"}, BELT{"belt_tension"};
    /** The part of the library with an eccentric spacer. */
    static constexpr const char *KIT = "v-wheel-kit-eccentric";

    /** Joins the list; before AssemblyMode, which has something to say all the time it is open. */
    explicit MotionHints(const ModeHost &host);
    ~MotionHints() override;

    std::optional<QString> hint() const override;
    QWidget *besideHint() const override;
    QStringList choices() const override;
    void choose(int choice) override;
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &entry) override;

private:
    void read();
    bool isOfSlot(const render::Item &face) const;
    QString subject() const;
    bool isOffered() const;

    ModeHost m_host;
    QPointer<MotionPicture> m_picture;
    QSet<QString> m_kits;     ///< The features that are such a kit.
    QSet<QString> m_kitParts; ///< The parts of the project that are nothing else.
    QSet<QString> m_idlers;   ///< The features that are idlers with a slot.
    QString m_made;           ///< SPACER or BELT, when the last thing that was done made one.
};
