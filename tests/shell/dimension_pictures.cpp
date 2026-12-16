// Pictures of the Dimension tool for people to look at. No test: it runs only when it is told where they go.
#include "dimension_fixture.h"
#include "theme.h"
#include "value_form.h"

#include <QDir>
#include <QGuiApplication>
#include <QPainter>

namespace {

const std::pair<Theme, const char *> LOOKS[] = {{Theme::Light, "light"}, {Theme::Dark, "dark"}, {Theme::HighContrast, "high contrast"}};

} // namespace

class DimensionPictures : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void pictures();
};

VIEWPORT_INIT_TEST_CASE(DimensionPictures)

// Only for people, in the folder that HACKCAD_DIMENSION_PICTURES names.
void DimensionPictures::pictures() {
    if (!qEnvironmentVariableIsSet("HACKCAD_DIMENSION_PICTURES"))
        QSKIP("HACKCAD_DIMENSION_PICTURES names no folder");
    const QDir folder(qEnvironmentVariable("HACKCAD_DIMENSION_PICTURES"));
    QVERIFY(folder.mkpath(u"."_s));
    const auto scale = qRound(qGuiApp->devicePixelRatio() * 100);
    for (const auto &[theme, look] : LOOKS) {
        useTheme(theme);
        const auto save = [&, look = look](Measuring &on, const QString &name) {
            on.view.offScreen();
            QCoreApplication::processEvents(); // some controls take the new colours a moment later
            QApplication::processEvents();
            auto picture = on.window.grab();
            QPainter painter(&picture);
            for (const auto *other : QApplication::topLevelWidgets()) // the names that fit are a window of their own
                if (other->isVisible() && other != &on.window)
                    painter.drawPixmap(on.window.mapFromGlobal(other->mapToGlobal(QPoint())), const_cast<QWidget *>(other)->grab());
            painter.end();
            QVERIFY(picture.save(folder.filePath(u"%1 %2 %3.png"_s.arg(name, QLatin1StringView(look)).arg(scale))));
        };
        const QSize size = scale > 100 ? QSize(1000, 700) : QSize(1280, 800);
        {
            Measuring on(size);
            QVERIFY(add(on.project, "wall", "4 mm"));
            on.openWith(line("line-1", -70, 0, -20, 0) + "," + line("line-2", -20, 0, 0, 30) + "," + circle("circle-3", 45, 10, 12) + "," + circle("circle-4", 70, 45, 6) + "," +
                            line("line-5", -70, 40, -20, 40) + "," + line("line-6", -70, 44, -20, 44) + R"(,{"id":"arc-7","kind":"arc","center":[10,55],"radius":14,"startAngle":0,"endAngle":1.5707963267948966})",
                        rule("j-1", "coincident", of("line-1", "end") + "," + of("line-2", "start")) + "," + rule("p-1", "parallel", of("line-5") + "," + of("line-6")) + "," +
                            rule("w-1", "length", of("line-1"), R"(,"value":50)") + "," + rule("a-1", "angle", of("line-1") + "," + of("line-2"), R"(,"value":0.98279372324732905,"driving":false)") +
                            "," + rule("d-1", "diameter", of("circle-3"), R"(,"value":24)") + "," + rule("r-1", "radius", of("circle-4"), R"(,"value":6)") + "," +
                            rule("l-1", "arc_length", of("arc-7"), R"(,"value":21.991148575128552)"));
            on.press(Qt::Key_D);
            on.pick(-60, 40);
            on.pick(-60, 44);
            on.pick(-8, 42);
            on.answer(u"=wall"_s);
            on.press(Qt::Key_Escape);
            on.choose(u"R6"_s, u"switchDriving"_s);
            save(on, u"kinds"_s);
            on.press(Qt::Key_D);
            on.pick(-45, 0);
            on.pick(-10, 15);
            on.point(-30, 12);
            save(on, u"angles at shapes"_s);
            on.press(Qt::Key_Escape);
            on.press(Qt::Key_Escape);
            on.rightClick(on.saying(u"Ø24"_s).box.center());
            QVERIFY(on.menu());
            on.menu()->ensurePolished();
            QVERIFY(on.menu()->grab().save(folder.filePath(u"menu %1 %2.png"_s.arg(QLatin1StringView(look)).arg(scale))));
            on.menu()->close();
        }
        {
            Measuring on(size);
            on.openWith(CORNER, JOINED);
            on.press(Qt::Key_D);
            on.pick(35, 0);
            on.pick(30 * std::cos(105 * TURN), 30 * std::sin(105 * TURN));
            on.point(18, 22);
            save(on, u"four angles"_s);
        }
        {
            Measuring on(size);
            QVERIFY(add(on.project, "height", "40 mm"));
            on.have("rectangle", "[-40,0],[40,40]", "80");
            on.press(Qt::Key_D);
            on.pick(40, 20);
            on.pick(60, 20);
            on.type(u"=heigh"_s);
            save(on, u"field with a name"_s);
        }
        {
            Measuring on(size);
            on.have("rectangle", "[-75,-15],[75,65]", "150,80");
            for (int i = 0; i < 8; ++i)
                on.have("circle", QByteArray("[") + QByteArray::number(-60 + 40 * (i % 4)) + "," + (i < 4 ? "5" : "45") + "],[" + QByteArray::number(-55 + 40 * (i % 4)) + "," + (i < 4 ? "5" : "45") + "]",
                        QByteArray::number(6 + i));
            on.press(Qt::Key_D);
            for (int i = 0; i < 3; ++i) {
                on.pick(-60 + 40 * i, 5);
                on.pick(-20 + 40 * i, 5);
                on.pick(-40 + 40 * i, 15);
                on.press(Qt::Key_Return);
            }
            on.press(Qt::Key_Escape);
            save(on, u"crowded"_s);
        }
    }
    useTheme(Theme::Light);
}

QTEST_MAIN(DimensionPictures)
#include "dimension_pictures.moc"
