/**
 * @file
 * What people choose for the app and not for one project.
 */
#pragma once

#include "profile_store.h"

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QRect>
#include <QSettings>
#include <QUrl>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <memory>
#include <optional>

/** Which mouse buttons move the camera. */
enum class Navigation {
    SketchUp, ///< The middle button orbits, and pans with Shift.
    Fusion,   ///< The other way round.
};

/** Which colours the member wants. */
enum class ThemeChoice {
    System, ///< Light or dark, as the system is set to.
    Light,
    Dark,
    HighContrast,
};

/** What shows from where the model is seen, in the corner of the 3D view. */
enum class CornerWidget {
    Cube, ///< The view cube.
    Axes, ///< The axis widget, which also turns the model freely.
};

/** Which marks of its rules a sketch shows, SCR-SKETCH-01.E6. */
enum class MarkFilter {
    All,
    Dimensions, ///< Only sizes.
    None,
};

/** How the sizes of a sketch are labelled, SCR-SKETCH-04.E6 (R-SKT-033). */
enum class DimensionStyle {
    Guided,   ///< Pills with the names of parameters, the letter of an equal group and its tags.
    Standard, ///< Plain text as on a drawing, such as "2X R30".
};

/**
 * Keeps the choices of DLG-SHELL-03, and what the app remembers. Each is written when it is made, and applies at once. Those that
 * belong to the member are in the profile folder, if there is one; the others are for this computer.
 */
class Settings : public QObject {
    Q_OBJECT
public:
    /** A project that was open before. */
    struct Recent {
        QString path;
        QDateTime opened; ///< When it was opened or saved last.
        bool operator==(const Recent &) const = default;
    };

    /**
     * Settings in a file, which need not exist yet, with those of the member beside it. Without a name they last as long as this
     * object, as in tests, which can also bring their own clock.
     */
    explicit Settings(const QString &file = {}, ProfileStore::Clock clock = QDateTime::currentMSecsSinceEpoch);

    /** The settings of the member, for all of which there are functions here as well. */
    const ProfileStore &profile() const { return m_profile; }
    /** Chooses the profile folder of the member; empty for none. */
    void setProfileFolder(const QString &folder);

    /** Whether the app explains each step. */
    bool isGuided() const;
    /** Switches the explanations on or off. */
    void setGuided(bool guided);
    /** Whether the toolbar has the tools of all types. */
    bool showsAllTools() const;
    /** Shows the tools of all types, or those of the project. */
    void setShowsAllTools(bool all);
    /** Whether the history shows a picture of each step: as guided mode until the member chose (R-TYPE-011 C3, R-HIST-011 C8). */
    bool showsPictures() const;
    /** Shows the pictures or hides them, from now on whatever guided mode is. */
    void setShowsPictures(bool shown);
    /** Whether the member chose to show or hide the pictures, rather than following guided mode (FL-SHELL-06 N2). */
    bool hasPictureChoice() const;
    /** How often the member started a tool, in every project (R-TYPE-011 C4). */
    int toolUses(const QString &tool) const;
    /** Counts that the member started a tool. */
    void addToolUse(const QString &tool);
    /** Whether the toolbar offered to hide the pictures; it does so only once (R-TYPE-011 C4). */
    bool picturesOffered() const;
    /** Remembers that the offer was answered. */
    void setPicturesOffered();
    /** On how many shapes the member typed into the fields at the pointer, up to ENOUGH_TYPED: the line under them shows until then (R-SKT-053 C3). */
    int typedShapes() const;
    static constexpr int ENOUGH_TYPED = 3;
    /** Counts a shape that the member typed a size of. */
    void addTypedShape();
    /** How often the member finished something with a tool and did not undo it at once, in every project (R-TYPE-014 C1). */
    int learnedUses(const QString &tool) const;
    /** Counts one use more with 1, or one less with -1. */
    void addLearnedUse(const QString &tool, int by);
    /** Brings the hints back that went away once the member had shown they know: Reset hints, DLG-SHELL-03.E3 (R-SKT-053 C2, C3). */
    void resetHints();
    /** The groups of those tools that show only their header, by name; some may be names that no group has. */
    QStringList shrunkGroups() const;
    /** Chooses the groups that show only their header. */
    void setShrunkGroups(const QStringList &groups);

    /** The tools that were used last, the newest first, five at most. */
    const QStringList &recentTools() const { return m_recentTools; }
    /** Puts a tool first in that list. */
    void addRecentTool(const QString &tool);

    /** Which mouse buttons move the camera. */
    Navigation navigation() const;
    /** Chooses which mouse buttons move the camera. */
    void setNavigation(Navigation navigation);

    /** What is in the corner of the 3D view. */
    CornerWidget cornerWidget() const;
    /** Chooses what is in the corner of the 3D view. */
    void setCornerWidget(CornerWidget widget);

    /** Which marks of the rules an open sketch shows. */
    MarkFilter markFilter() const;
    /** Chooses which marks of the rules an open sketch shows. */
    void setMarkFilter(MarkFilter filter);
    /** How an open sketch labels its sizes. Until the member chooses, Guided in guided mode and Standard otherwise (R-SKT-033 C6). */
    DimensionStyle dimensionStyle() const;
    /** Chooses how an open sketch labels its sizes; it is the member's, not the project's. */
    void setDimensionStyle(DimensionStyle style);
    /** Whether the bodies show while a sketch is open, SCR-SKETCH-01.E13; true until the member hides them (R-SKT-048 C7). */
    bool showsBodiesInSketch() const;
    /** Shows or hides the bodies while a sketch is open; the member's, not the project's. */
    void setShowsBodiesInSketch(bool shows);
    /** Whether the 3D view shows the grid on the ground, SCR-SHELL-06.E12; true until the member hides it (R-VIEW-016 C7). */
    bool showsGrid() const;
    /** Shows or hides the grid on the ground; the member's, not the project's (C8). */
    void setShowsGrid(bool shows);
    /** Whether the 3D view shows the wires between parts that no board joins; true until the member hides them (R-ELEC-031 C7). */
    bool showsWires() const;
    void setShowsWires(bool shows);
    /** Whether the 3D view marks the machined faces; true until the member hides them (R-MACH-006 C4). */
    bool showsMachinedFaces() const;
    /** Shows or hides the marks of the machined faces; the member's, not the project's. */
    void setShowsMachinedFaces(bool shows);
    /** Whether a project opens with the list of the status block, SCR-SHELL-08; as the member last left it, false before that (R-VIEW-005 C6). */
    bool opensStatusBlock() const;
    /** Keeps whether the member opened or closed the list; the member's, not the project's. */
    void setOpensStatusBlock(bool opens);
    /** Whether a chosen step comes to the middle of the 3D view, DLG-SHELL-03.E7; true until the member turns it off (R-VIEW-018 C3). */
    bool bringsStepIntoView() const;
    /** Turns that move on or off; the member's, not the project's (C5). */
    void setBringsStepIntoView(bool brings);
    /** Whether HackCAD asks for a newer version when it starts, DLG-SHELL-03.E6; false until the member turns it on (R-APP-020 C3). */
    bool checksUpdates() const;
    /** Turns the update check on or off; the member's. */
    void setChecksUpdates(bool checks);
    /** The language the words are in, such as "de" or "pt_BR"; empty for English, the language of the source (R-APP-027). */
    QString language() const;
    void setLanguage(const QString &code);
    /** A newer version that the update check found in this session: its number and its release page; empty for none. */
    QString newerVersion() const { return m_newerVersion; }
    QUrl newerVersionPage() const { return m_newerPage; }
    /** Remembers what the update check found, for this session only. */
    void setNewerVersion(const QString &version, const QUrl &page);

    /** The colours of the app. */
    ThemeChoice theme() const;
    /** Chooses the colours of the app. */
    void setTheme(ThemeChoice theme);
    /** How large the interface is, in percent: one of the scales there are (R-APP-026 C1). */
    int scale() const;
    /** Chooses how large the interface is; takes the nearest scale there is. */
    void setScale(int percent);

    /** The folder that the computers of a space share; empty when there is none. */
    const QString &spaceFolder() const { return m_spaceFolder; }
    /** Chooses the shared folder; empty for none. */
    void setSpaceFolder(const QString &folder);
    /** The member's own folder: that of the profile, or the app's on this computer while there is none. */
    QString memberFolder() const;

    /** The last ten projects, the newest first. */
    const QList<Recent> &recent() const { return m_recent; }
    /** Puts a project first in the list, by the path its file has after links where it is there (R-APP-015 C3). */
    void addRecent(const QString &path, const QDateTime &when = QDateTime::currentDateTime());
    /** Takes a project out of the list; its file stays (SCR-SHELL-01 S4). */
    void removeRecent(const QString &path);
    /** Puts the place a project was moved to where the list had its old one (R-APP-015 C2). */
    void replaceRecent(const QString &old, const QString &path);
    /** Where the pictures of the projects in the list are kept, beside the settings; empty when the settings are not kept. */
    QString thumbnailFolder() const;

    /** Where the window was, without its frame; an empty one when it was never closed. */
    QRect windowPlace() const { return m_place; }
    /** Whether the window filled the screen. */
    bool isMaximized() const { return m_maximized; }
    /** Remembers the window. */
    void setWindow(const QRect &place, bool maximized);

    /** Where problem reports go, owner/name; hackpgh/HackCAD-prototype at first (R-APP-013 C2). */
    QString reportRepository() const { return m_reportRepository; }
    /** Sends them elsewhere; false, and nothing changes, when the name is not in the form owner/name (R-APP-014 C7). */
    bool setReportRepository(const QString &repository);

    /** How a project was exported last. */
    struct Export {
        QString format, quality, folder;
    };
    /** That of the project with this file; nothing when it was never exported. */
    std::optional<Export> lastExport(const QString &project) const;
    /** Remembers it, for the projects that were exported last. */
    void setLastExport(const QString &project, const Export &used);
    /** The choices of the last cutting file of the project with this file (R-XCH-013 C5): the profile, format, version,
        kerf, folder and the operation of each contour; empty when it never had one. */
    QJsonObject lastCutting(const QString &project) const;
    /** The profile of the last cutting file of any project, proposed for one that has none. */
    QString lastCuttingProfile() const;
    /** Remembers them, for the projects that had cutting files last. */
    void setLastCutting(const QString &project, const QJsonObject &choices);
    /** The files last posted of each machining job of the project with this file, by the job's ID (R-CAM-023 C14). */
    QJsonObject posted(const QString &project) const;
    void setPosted(const QString &project, const QJsonObject &jobs);
    /** The dry run of the member on a machine (R-CAM-027 C7), each as the key that the core gave the machine as it was then: another key
        is a machine that was changed since (C9). */
    struct DryRun {
        QString tried;     ///< Files for a dry run were saved.
        QString confirmed; ///< The member said that the dry run went well.
    };
    DryRun dryRun(const QString &machine) const;
    void setDryRun(const QString &machine, const DryRun &state);

    /** The program the member chose for a slicer, `bambustudio` or `prusaslicer` (R-XCH-005 C3); empty when none was chosen. */
    QString slicerProgram(const QString &slicer) const { return m_slicers.value(slicer).toString(); }
    /** Remembers it. */
    void setSlicerProgram(const QString &slicer, const QString &program);
    /** How far the member came in a tutorial that was left part-way (SCR-HELP-04 S4), as TutorialMode wrote it; empty when there is none. */
    QJsonObject tutorial(const QString &id) const;
    /** Remembers it; an empty one forgets it. */
    void keepTutorial(const QString &id, const QJsonObject &progress);
    /** The font chosen last for a text on a part or in a sketch (R-SKT-042); empty for the built-in one. */
    const QString &artFont() const { return m_artFont; }
    void setArtFont(const QString &font);

    /** The size of a panel that the member gave it, or the other number. */
    int panelSize(const QString &panel, int otherwise) const { return m_panels.value(panel, otherwise).toInt(); }
    /** Remembers the size of a panel. */
    void setPanelSize(const QString &panel, int size);

signals:
    /** isGuided() is different. */
    void guidedChanged();
    /** showsAllTools() is different. */
    void allToolsChanged();
    /** showsPictures() is different. */
    void picturesChanged();
    /** toolUses() or picturesOffered() is different. */
    void toolUsesChanged();
    /** typedShapes() or learnedUses() is different. */
    void hintsChanged();
    /** tutorial() is different for one of them. */
    void tutorialsChanged();
    /** shrunkGroups() is different. */
    void shrunkGroupsChanged();
    /** The profile folder is another one, or it can be reached now and could not before, or the other way round. */
    void profileFolderChanged();
    /** navigation() is different. */
    void navigationChanged();
    /** cornerWidget() is different. */
    void cornerWidgetChanged();
    /** markFilter() is different. */
    void markFilterChanged();
    /** dimensionStyle() is different. */
    void dimensionStyleChanged();
    /** showsBodiesInSketch() is different. */
    void bodiesInSketchChanged();
    /** showsGrid() is different. */
    void gridChanged();
    /** showsWires() is different. */
    void wiresChanged();
    /** showsMachinedFaces() is different. */
    void machinedFacesChanged();
    /** bringsStepIntoView() is different. */
    void stepIntoViewChanged();
    /** checksUpdates() is different. */
    void updateCheckChanged();
    /** language() is different: it is used from the next start. */
    void languageChanged();
    /** newerVersion() is different. */
    void newerVersionChanged();
    /** theme() is different. */
    void themeChanged();
    /** scale() is different. */
    void scaleChanged();
    /** spaceFolder() is different. */
    void spaceFolderChanged();
    /** recent() is different. */
    void recentChanged();
    /** reportRepository() is different. */
    void reportRepositoryChanged();

private:
    void write(const QString &key, const QVariant &value);
    /** Writes the list of the last projects and tells. */
    void keepRecent();

    std::unique_ptr<QSettings> m_file;
    ProfileStore m_profile;
    QStringList m_recentTools;
    QString m_spaceFolder;
    QString m_reportRepository;
    QString m_newerVersion;
    QUrl m_newerPage;
    QList<Recent> m_recent;
    QRect m_place;
    bool m_maximized = false;
    QVariantMap m_panels;
    QVariantMap m_slicers; ///< The programs chosen by hand, by slicer.
    QVariantMap m_tutorials; ///< How far each tutorial came, by its ID, as JSON.
    QString m_artFont;
    QStringList m_exports; ///< The path of each project with its last export, as JSON; the last one first.
    QStringList m_cuttings; ///< Likewise with its last cutting file.
    QStringList m_posted;   ///< Likewise with the files posted of its machining jobs.
};
