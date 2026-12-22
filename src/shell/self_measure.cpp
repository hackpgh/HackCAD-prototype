#include "self_measure.h"

#include "ball_mesh.h"
#include "detail.h"
#include "project.h"
#include "settings.h"
#include "start_window.h"
#include "theme.h"
#include "viewport.h"

#include <QApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScreen>
#include <QTemporaryDir>
#include <QTimer>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <optional>
#include <ratio>
#include <string>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <sys/sysctl.h>
#include <sys/time.h>
#include <unistd.h>
#elif defined(__linux__)
#include <ctime>
#include <fstream>
#include <iterator>
#include <sstream>
#include <unistd.h>
#endif

#if defined(_WIN32)
std::optional<double> self_measure::processAge() {
    FILETIME created{}, ended{}, kernel{}, user{}, now{};
    if (!GetProcessTimes(GetCurrentProcess(), &created, &ended, &kernel, &user))
        return std::nullopt;
    GetSystemTimePreciseAsFileTime(&now);
    const auto ticks = [](const FILETIME &time) { return (ULONGLONG(time.dwHighDateTime) << 32) | time.dwLowDateTime; };
    return double(ticks(now) - ticks(created)) / 10000; // in 100 ns
}
#elif defined(__APPLE__)
std::optional<double> self_measure::processAge() {
    kinfo_proc info{};
    std::size_t size = sizeof info;
    int which[] = {CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid()};
    if (sysctl(which, 4, &info, &size, nullptr, 0) != 0 || size == 0)
        return std::nullopt;
    timeval now{};
    gettimeofday(&now, nullptr);
    const auto &started = info.kp_proc.p_starttime;
    return double(now.tv_sec - started.tv_sec) * 1000 + double(now.tv_usec - started.tv_usec) / 1000;
}
#elif defined(__linux__)
std::optional<double> self_measure::processAge() {
    std::ifstream file("/proc/self/stat");
    const std::string stat((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    const auto name_end = stat.rfind(')'); // the name may hold spaces
    if (name_end == std::string::npos)
        return std::nullopt;
    std::istringstream fields(stat.substr(name_end + 2));
    std::string field;
    for (int i = 3; i < 22 && fields >> field;) // the 22nd: when it started, in ticks after the system started
        ++i;
    unsigned long long ticks = 0;
    timespec now{};
    if (!(fields >> ticks) || clock_gettime(CLOCK_BOOTTIME, &now) != 0)
        return std::nullopt;
    return double(now.tv_sec) * 1000 + double(now.tv_nsec) / 1e6 - double(ticks) * 1000 / double(sysconf(_SC_CLK_TCK));
}
#else
std::optional<double> self_measure::processAge() { return std::nullopt; }
#endif

namespace {

using Clock = std::chrono::steady_clock;

/** Milliseconds since the process started; from the first call when the system does not say when that was. */
double sinceStart() {
    static const auto origin = Clock::now() - std::chrono::duration_cast<Clock::duration>(
                                                  std::chrono::duration<double, std::milli>(self_measure::processAge().value_or(0)));
    return std::chrono::duration<double, std::milli>(Clock::now() - origin).count();
}

/** The first type on the start screen: its empty document is what the measurements open. */
const QString TYPE = QStringLiteral("woodworking");
/** How long the camera of `--measure-orbit` goes round, and how far it turns a frame (once round in 10 s at 60 a second). */
constexpr double ORBIT_MS = 10000, DEGREES_A_FRAME = 0.6;
/** The budget of a frame while the camera moves (R-APP-912 C1). */
constexpr double FRAME_MS = 16.7;
/** How long a measurement waits for a frame before it gives up: the view cannot draw. */
constexpr int GIVE_UP_MS = 60000;

void print(const QJsonObject &result) {
    std::fputs(QJsonDocument(result).toJson(QJsonDocument::Compact).append('\n').constData(), stdout);
    std::fflush(stdout);
}

/** What the measurements share: the app, with its settings and recovery data in a temporary folder. */
struct Opened {
    QTemporaryDir folder;
    Project project{Project::Recovery{folder.path() + QStringLiteral("/recovery")}};
    Settings settings{folder.path() + QStringLiteral("/settings.ini")};
    StartWindow window{project, settings};
    Viewport &view = window.viewport();

    Opened() { followAppearance(settings); }

    /** Adds what drew the frames. */
    void addDevice(QJsonObject &result) {
        const auto *device = view.renderer().device();
        result[QStringLiteral("graphics")] = device ? QString::fromStdString(device->name) : QString();
        result[QStringLiteral("software")] = device && device->software;
    }
};

int startup() {
    Opened opened;
    opened.window.show();
    QJsonObject result{{QStringLiteral("process_start"), 0}, {QStringLiteral("window_shown"), sinceStart()}};
    if (!opened.project.create(TYPE))
        return 1;
    result[QStringLiteral("core_ready")] = sinceStart();
    QObject::connect(&opened.view, &Viewport::drawn, &opened.view, [&] {
        if (result.contains(QStringLiteral("first_frame")))
            return;
        result[QStringLiteral("first_frame")] = sinceStart();
        opened.addDevice(result);
        print(result);
        QApplication::exit(0);
    });
    QTimer::singleShot(GIVE_UP_MS, &opened.view, [] {
        std::fputs("no frame within a minute: the view cannot draw\n", stderr);
        QApplication::exit(1);
    });
    return QApplication::exec();
}

/**
 * Median, 95th percentile and the part within FRAME_MS of a set of frame times, and the part that missed no refresh of a display of
 * `refresh_hz`: shorter than one and a half refreshes. On a display of 60 Hz a frame on time takes one refresh, 16.7 ms give or take
 * the jitter of the clock, so that within_16_7_ms says little there and on_refresh tells whether frames were late.
 */
QJsonObject frameTimes(std::vector<double> times, double refresh_hz) {
    std::sort(times.begin(), times.end());
    const auto at = [&times](double part) { return times.empty() ? 0.0 : times[std::size_t(part * double(times.size() - 1))]; };
    const auto part = [&times](double limit) {
        return times.empty() ? 0.0 : double(std::upper_bound(times.begin(), times.end(), limit) - times.begin()) / double(times.size());
    };
    return {{QStringLiteral("frames"), double(times.size())},
            {QStringLiteral("median_ms"), at(0.5)},
            {QStringLiteral("p95_ms"), at(0.95)},
            {QStringLiteral("within_16_7_ms"), part(FRAME_MS)},
            {QStringLiteral("on_refresh"), refresh_hz > 0 ? part(1500 / refresh_hz) : 0.0}};
}

int orbit(std::size_t triangles) {
    Opened opened;
    opened.window.resize(1920, 1080);
    opened.window.show();
    if (!opened.project.create(TYPE))
        return 1;
    const auto balls = std::max<std::size_t>(1, triangles / render::GRID_BALL_TRIANGLES);
    auto &view = opened.view;
    view.setBodies(render::ball_scene(balls));
    view.setCamera(render::ball_camera(balls));

    // Each frame drawn moves the camera on, until ORBIT_MS are over; then the time until the full meshes are back.
    std::vector<double> times;
    double began = -1, last = 0, stopped = -1, first = 0;
    std::size_t most = 0, lighter = 0;
    QObject::connect(&view, &Viewport::drawn, &view, [&] {
        const double now = sinceStart();
        const auto &frame = view.renderer().last_frame();
        if (stopped >= 0) {
            if (frame.lighter > 0)
                return;
            const double refresh = opened.window.screen() ? opened.window.screen()->refreshRate() : 0.0;
            QJsonObject result = frameTimes(times, refresh);
            result[QStringLiteral("triangles")] = double(balls * render::GRID_BALL_TRIANGLES);
            result[QStringLiteral("most_drawn")] = double(most);
            result[QStringLiteral("most_lighter")] = double(lighter);
            result[QStringLiteral("first_moving_frame_ms")] = first;
            result[QStringLiteral("full_detail_ms")] = now - stopped;
            result[QStringLiteral("refresh_hz")] = refresh;
            opened.addDevice(result);
            print(result);
            QApplication::exit(0);
            return;
        }
        if (began < 0) {
            began = now; // the first frame of the still camera
        } else if (first == 0) {
            first = now - last; // the first that moved, which also makes the lighter meshes
        } else {
            times.push_back(now - last);
        }
        most = std::max(most, frame.triangles);
        lighter = std::max(lighter, frame.lighter);
        last = now;
        if (now - began >= ORBIT_MS) {
            stopped = now;
            return; // the view draws the full meshes when it has stood still for Viewport::SETTLE_MS
        }
        auto camera = view.camera();
        camera.orbit({}, DEGREES_A_FRAME, 0);
        view.setCamera(camera);
    });
    QTimer::singleShot(GIVE_UP_MS, &view, [] {
        std::fputs("no frame within a minute: the view cannot draw\n", stderr);
        QApplication::exit(1);
    });
    return QApplication::exec();
}

} // namespace

std::optional<int> self_measure::run(int argc, char *argv[]) {
    if (argc < 2 || (argv[1] != STARTUP && argv[1] != ORBIT))
        return std::nullopt;
    sinceStart(); // fixes the origin
    const bool startsUp = argv[1] == STARTUP;
    std::size_t triangles = 500000;
    if (!startsUp && argc >= 3) {
        bool number = false;
        triangles = QString::fromLocal8Bit(argv[2]).toULongLong(&number);
        if (!number || triangles == 0) {
            std::fputs("--measure-orbit takes the number of triangles, such as 2000000\n", stderr);
            return 1;
        }
    }
    QApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings); // as main() does
    QApplication app(argc, argv);
    return startsUp ? startup() : orbit(triangles);
}
