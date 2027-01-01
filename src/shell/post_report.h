/**
 * @file
 * What the core says of posting a machining job: the files for the machine, or everything that is in the way (R-CAM-023).
 */
#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

/** Something that is in the way of posting (R-CAM-023 C10). */
struct PostReason {
    QString code, text;      ///< The code of the core, such as `no_simulation`; one plain sentence.
    QString setup, operation; ///< Their IDs; empty when it is about neither.
    QString value;            ///< Of the profile of the machine, such as `travelZ`.
    std::optional<double> moment; ///< Of the simulation, for one of its findings.
};

/** A bit in the order in which it is fitted. */
struct PostBit {
    int number = 0;
    QString name, drawer, out; ///< `out` is how far it sticks out of the holder.
    double speed = 0;          ///< Rpm.
};

struct PostFile {
    QString name, setup, time;
    QStringList heading; ///< Its first lines, which are comments.
    QList<PostBit> bits;
};

/** How far the bit goes from the zero of a setup, to each side, as it is written. */
struct PostRoom {
    QString setup, right, left, back, front, up, down;
    QString raised; ///< Over the job in a dry run.
};

/** A `post_report` of hc_schema.json. */
struct PostReport {
    QString state; ///< `ready`, `blocked`, `stopped`, `saved`, `exists` or `failed`; empty before there is one.
    bool isDryRun = true;
    bool isByHand = false; ///< Somebody switches the spindle.
    bool measures = false; ///< The machine finds the height of a bit by itself.
    QList<PostReason> reasons;
    QList<PostFile> files;
    QList<PostRoom> room;
    QStringList notes, saved, existing;
    QString untested; ///< What to say as long as no air-cut test confirms the machine; empty once one does.
    QString problem; ///< Why nothing was saved.
    QString key;     ///< Of what the files were made from, as the view `jobs` has it.
    QString trialKey; ///< Of the machine as it is, for its dry run (R-CAM-027 C9).

    /** Whether nothing that HackCAD knows of is in the way. It does not say that a file is safe. */
    bool canPost() const { return state == u"ready" || state == u"saved" || state == u"exists" || state == u"failed"; }
    /** An empty report is one without a state. */
    static PostReport from(const QByteArray &report);
};

/** What the button beside a reason does. */
enum class PostFix { Simulate, Finding, Operation, Setup, Job, Machine, UpdateBoard, OtherBoard };
PostFix fixOf(const PostReason &reason);
/** The words of that button. */
QString fixWords(PostFix fix);
