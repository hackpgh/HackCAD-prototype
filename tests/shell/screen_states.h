/**
 * @file
 * Opens each built screen in the states of screens/built.json, for the tests that look at all of them.
 *
 * What is known of one screen lives in one file of its own, tests/shell/screens/<screen>.cpp: a static ScreenRegistration with the
 * states the screen is opened in, whether it needs graphics, and how it opens. No list is shared with the other screens, and
 * screens_test.cpp and appearance_test.cpp read the registrations without changing when a screen or a state is added. The files
 * are compiled into the object library hackcad_screens (tests/CMakeLists.txt, which finds them by itself), whose objects are
 * linked into each test as they are, so that no linker drops a registration nobody refers to.
 */
#pragma once

#include "fake_reports.h"
#include "project.h"
#include "project_types.h"
#include "selection.h"
#include "settings.h"
#include "tester_reports.h"

#include <QColor>
#include <QDir>
#include <QImage>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QWidget>

#include <functional>
#include <memory>
#include <vector>

/** A window and what it shows. */
struct Opened {
    std::unique_ptr<QTemporaryDir> folder; // for recovery data, when the screen shows some
    std::unique_ptr<Project> project = std::make_unique<Project>();
    std::unique_ptr<Settings> settings = std::make_unique<Settings>();
    std::unique_ptr<ProjectTypes> types;
    std::unique_ptr<Selection> selection;
    std::unique_ptr<FakeStore> store;            // tester reports: never the computer's own store
    std::unique_ptr<RecordingSink> sink;         // nor GitHub
    std::unique_ptr<TesterReports> reports;
    std::unique_ptr<QWidget> window;
    std::function<QWidget *()> popup; // opens what stands over the window, once that is shown
};

/** How one screen is opened, and what the tests that look at all screens need to know of it. */
struct ScreenSetup {
    QString id;                    // as in built.json: SCR-SHELL-01
    bool needsGraphics = false;    // it shows the model: without a graphics device it is not checked, and where one is required it fails
    QStringList states;            // those that open() knows, besides the state of the mockup (empty); the ones of built.json and more
    QStringList statePrefixes;     // and every state that starts with one of these
    QStringList pictureStates;     // states that no clause has a control in, of which screens_test takes pictures all the same
    bool keepsRebuiltTimer = false; // 'Rebuilt in' goes after five seconds, and is gone at once unless the screen shows it so
    std::function<void(Opened &opened, const QString &state)> open; // fills in opened; leaves window empty when it cannot
    /** Pictures of this screen in ways that no clause describes; name is "<id>" or "<id> <state>", dir where all pictures go. */
    std::function<void(const QString &state, const QString &name, const QDir &dir)> morePictures;

    bool knows(const QString &state) const;
};

/** A screen of its own file: a static object of this type there makes the screen known. The order of the files does not matter. */
class ScreenRegistration {
public:
    explicit ScreenRegistration(ScreenSetup setup);
};

/** Everything registered, in no particular order. */
const std::vector<ScreenSetup> &registeredScreens();

/** The registration of a screen, or nothing when no file registers it. */
const ScreenSetup *setupOf(const QString &screen);

/** Whether a screen shows the model, so that the computer has to have a graphics device for it. */
bool needsGraphics(const QString &screen);

/** Opens a screen in a state that built.json names, or in that of its mockup. Without a window when no file registers the screen or the state. */
Opened openScreen(const QString &screen, const QString &state);

/** The window with what stands over it. A popup is a window of its own, which is not in the picture of the one below. */
QImage pictureOf(const Opened &opened, QSize size = {1440, 900});

/** The contrast of two colours as WCAG defines it, from 1 to 21. */
double contrast(const QColor &a, const QColor &b);

/** For the openers: add_parameter of a length with this name and formula. */
bool addParameter(Project &project, const QByteArray &name, const QByteArray &formula);

/** For the openers: chooses a printer that comes with HackCAD, with the member's own profiles in the folder of the settings. */
bool choosePrinter(Project &project, const Settings &settings, const QString &id);

/** A value as the Parameters panel and a set have it: with a group, and in a part when one is given. */
void addValue(Project &project, const QByteArray &name, const QByteArray &formula, const QByteArray &kind, const QByteArray &group = {},
              const QByteArray &more = {});
