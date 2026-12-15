// The scripted tutorial steps (R-APP-906, R-APP-907). Each ctest case runs one of them: `acceptance_test step:S7.01`.
#include "harness/pictures.h"
#include "harness/steps.h"
#include "tutorials/tutorials.h"

#include <QtTest>

using Qt::StringLiterals::operator""_s;

class AcceptanceTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { prepareForPictures(); }
    void step_data();
    void step();
};

void AcceptanceTest::step_data() {
    QTest::addColumn<int>("tutorial");
    QTest::addColumn<int>("number");
    const auto all = tutorials();
    for (int t = 0; t < all.size(); ++t)
        for (int n = 1; n <= all[t].steps.size(); ++n)
            QTest::newRow(qPrintable(stepName(all[t], n))) << t << n;
}

void AcceptanceTest::step() {
    QFETCH(int, tutorial);
    QFETCH(int, number);
    const auto result = runStep(tutorials()[tutorial], number, {QStringLiteral(HACKCAD_ACCEPTANCE_OUTPUT), QStringLiteral(HACKCAD_BASELINES)});
    // The picture's verdict is in the log, where the summary of the run picks it up.
    qInfo().noquote() << u"%1 started from %2, picture %3"_s.arg(result.name, result.start, result.picture);
    QVERIFY2(result.passed, qPrintable(result.failure));
}

QTEST_MAIN(AcceptanceTest)
#include "acceptance_test.moc"
