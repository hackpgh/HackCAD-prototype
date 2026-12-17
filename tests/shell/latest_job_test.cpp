// Work beside the window: only the latest result is handed over, on the window's thread, once, and only while it is current; no thread
// outlives its owner (A-UI-1 K6).
#include "latest_job.h"

#include <QtTest>

#include <atomic>
#include <chrono>
#include <memory>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace {

// A job that gives ten times its input once it may, and writes down what happened to it.
struct Jobs {
    std::atomic<bool> mayEnd = false;   // the work waits for this, or for its token
    std::atomic<int> cancelled = 0;     // how many saw their token
    std::atomic<int> ended = 0;         // how many returned
    std::optional<int> current;         // isCurrent() holds for this input only; for every one when empty
    std::vector<std::pair<int, int>> delivered;
    bool offTheWindow = false;          // a call that came on another thread

    LatestJob<int, int>::Work work() {
        return [this](const int &input, const JobToken &token) {
            while (!mayEnd && !token.isCancelled())
                std::this_thread::yield();
            if (token.isCancelled()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50)); // so that a thread not joined is seen
                ++cancelled;
            }
            ++ended;
            return input * 10;
        };
    }
    LatestJob<int, int>::IsCurrent isCurrent() {
        return [this](const int &input) {
            offTheWindow = offTheWindow || !onWindowThread();
            return !current || *current == input;
        };
    }
    LatestJob<int, int>::Deliver deliver() {
        return [this](const int &input, int result) {
            offTheWindow = offTheWindow || !onWindowThread();
            delivered.emplace_back(input, result);
        };
    }
    LatestJob<int, int> make() { return {work(), isCurrent(), deliver()}; }
};

} // namespace

class LatestJobTest : public QObject {
    Q_OBJECT
private slots:
    void handsTheResultOverOnce();
    void dropsTheResultOfAnOutdatedInput();
    void aSecondStartCancelsTheFirst();
    void cancelDropsTheResult();
    void stopsEarlyWhenOutdated();
    void aDestroyedOwnerJoins();
};

void LatestJobTest::handsTheResultOverOnce() {
    Jobs jobs;
    auto job = jobs.make();
    job.start(4);
    QVERIFY(job.isRunning());
    QCOMPARE(*job.input(), 4);
    jobs.mayEnd = true;
    QVERIFY(QTest::qWaitFor([&] { return !job.isRunning(); }));
    QTest::qWait(50); // nothing more comes
    QCOMPARE(jobs.delivered, (std::vector<std::pair<int, int>>{{4, 40}}));
    QVERIFY(!jobs.offTheWindow);
    QVERIFY(!job.input());
}

void LatestJobTest::dropsTheResultOfAnOutdatedInput() {
    Jobs jobs;
    auto job = jobs.make();
    jobs.current = 1;
    job.start(1);
    jobs.current = 2; // what is on the screen changed meanwhile
    jobs.mayEnd = true;
    QVERIFY(QTest::qWaitFor([&] { return !job.isRunning(); }));
    QCOMPARE(jobs.ended.load(), 1);
    QVERIFY(jobs.delivered.empty());
}

void LatestJobTest::aSecondStartCancelsTheFirst() {
    Jobs jobs;
    auto job = jobs.make();
    job.start(1);
    job.start(2);
    QCOMPARE(*job.input(), 2);
    QVERIFY(QTest::qWaitFor([&] { return jobs.cancelled == 1; })); // the first stops without being let go
    jobs.mayEnd = true;
    QVERIFY(QTest::qWaitFor([&] { return !job.isRunning(); }));
    QTest::qWait(100); // the first one's end has come by now, and is dropped
    QCOMPARE(jobs.ended.load(), 2);
    QCOMPARE(jobs.delivered, (std::vector<std::pair<int, int>>{{2, 20}}));
}

void LatestJobTest::cancelDropsTheResult() {
    Jobs jobs;
    auto job = jobs.make();
    job.start(3);
    job.cancel();
    QVERIFY(!job.isRunning());
    QVERIFY(QTest::qWaitFor([&] { return jobs.ended == 1; }));
    QTest::qWait(50);
    QVERIFY(jobs.delivered.empty());
}

void LatestJobTest::stopsEarlyWhenOutdated() {
    Jobs jobs;
    auto job = jobs.make();
    jobs.current = 5;
    job.start(5);
    QVERIFY(!job.cancelIfOutdated());
    QVERIFY(job.isRunning());
    jobs.current = 6;
    QVERIFY(job.cancelIfOutdated());
    QVERIFY(!job.isRunning());
    QVERIFY(QTest::qWaitFor([&] { return jobs.cancelled == 1; }));
    QTest::qWait(50);
    QVERIFY(jobs.delivered.empty());
}

void LatestJobTest::aDestroyedOwnerJoins() {
    Jobs jobs;
    auto job = std::make_unique<LatestJob<int, int>>(jobs.work(), jobs.isCurrent(), jobs.deliver());
    job->start(1);
    job->start(2); // one cancelled and one running: both are waited for
    job.reset();
    QCOMPARE(jobs.cancelled.load(), 2);
    QCOMPARE(jobs.ended.load(), 2);
    QTest::qWait(50); // and nothing is handed over afterwards
    QVERIFY(jobs.delivered.empty());
}

QTEST_GUILESS_MAIN(LatestJobTest)
#include "latest_job_test.moc"
