// The outlines of what is ticked, chosen and typed in, measured on the ground they stand on, in every theme (R-APP-026 TC-6). An empty
// box or field is nothing but its outline.
#include "interface_scale.h"
#include "screen_states.h"
#include "theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QRadioButton>
#include <QSpinBox>
#include <QStyleOptionButton>
#include <QStyleOptionGroupBox>
#include <QVBoxLayout>
#include <QtTest>

#include <algorithm>

namespace {

using Qt::StringLiterals::operator""_s;

constexpr double LEAST = 3; // R-APP-026 C8

/** A window in one colour, as a panel, a list or the 3D view behind a control. */
class Ground : public QWidget {
public:
    explicit Ground(const QColor &colour) : m_colour(colour) {}

protected:
    void paintEvent(QPaintEvent * /*event*/) override { QPainter(this).fillRect(rect(), m_colour); }

private:
    QColor m_colour;
};

/** Where the control draws its outline, in the control. */
QRect outlineOf(const QWidget &control) {
    const auto *style = control.style();
    if (const auto *group = qobject_cast<const QGroupBox *>(&control)) {
        QStyleOptionGroupBox option;
        option.initFrom(group);
        option.text = group->title();
        option.subControls = QStyle::SC_GroupBoxCheckBox | QStyle::SC_GroupBoxLabel | QStyle::SC_GroupBoxFrame;
        return style->subControlRect(QStyle::CC_GroupBox, &option, QStyle::SC_GroupBoxCheckBox, group);
    }
    QStyleOptionButton option;
    option.initFrom(&control);
    if (qobject_cast<const QCheckBox *>(&control))
        return style->subElementRect(QStyle::SE_CheckBoxIndicator, &option, &control);
    if (qobject_cast<const QRadioButton *>(&control))
        return style->subElementRect(QStyle::SE_RadioButtonIndicator, &option, &control);
    return control.rect();
}

/** The contrast to the ground of the strongest pixel on the way from `from` into the control. */
double strongest(const QImage &picture, QPoint from, QPoint step, int count, const QColor &ground) {
    double best = 1;
    for (int at = 0; at < count; ++at)
        best = std::max(best, contrast(picture.pixelColor(from + at * step), ground));
    return best;
}

/** The contrast of the outline of a control on the side where it is weakest. */
double weakestSide(QWidget &window, const QWidget &control, const QColor &ground) {
    const auto picture = window.grab().toImage();
    const auto rect = outlineOf(control).translated(control.mapTo(&window, QPoint()));
    const int depth = scaled(3);
    return std::min({strongest(picture, {rect.left(), rect.center().y()}, {1, 0}, depth, ground),
                     strongest(picture, {rect.right(), rect.center().y()}, {-1, 0}, depth, ground),
                     strongest(picture, {rect.center().x(), rect.top()}, {0, 1}, depth, ground),
                     strongest(picture, {rect.center().x(), rect.bottom()}, {0, -1}, depth, ground)});
}

/** The contrast of the box at the start of a row without words, to the row itself. */
double boxInRow(const QImage &picture, const QRect &row) {
    const auto ground = picture.pixelColor(row.right() - scaled(3), row.center().y());
    return strongest(picture, {row.left() + 1, row.center().y()}, {1, 0}, scaled(24), ground);
}

QByteArray told(const QString &what, double found) { return u"%1: %2"_s.arg(what).arg(found, 0, 'f', 2).toUtf8(); }

} // namespace

class OutlinesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase_data();
    void init();
    void cleanupTestCase();

    void boxesAndFields_data();
    void boxesAndFields();
    void rowsOfAList();
    void entriesOfAMenu();
};

void OutlinesTest::initTestCase_data() {
    QTest::addColumn<Theme>("theme");
    QTest::addColumn<int>("percent");
    for (const int percent : {100, 200}) {
        QTest::addRow("light %d", percent) << Theme::Light << percent;
        QTest::addRow("dark %d", percent) << Theme::Dark << percent;
        QTest::addRow("high contrast %d", percent) << Theme::HighContrast << percent;
    }
}

void OutlinesTest::init() {
    QFETCH_GLOBAL(const Theme, theme);
    QFETCH_GLOBAL(const int, percent);
    setInterfaceScale(percent);
    useTheme(theme);
}

void OutlinesTest::cleanupTestCase() {
    setInterfaceScale(100);
    useTheme(Theme::Light);
}

void OutlinesTest::boxesAndFields_data() {
    QTest::addColumn<int>("ground");
    QTest::newRow("window") << int(QPalette::Window);
    QTest::newRow("list") << int(QPalette::Base);
    QTest::newRow("every other row") << int(QPalette::AlternateBase);
    QTest::newRow("3D view") << -1;
}

// R-APP-026 TC-6
void OutlinesTest::boxesAndFields() {
    QFETCH(const int, ground);
    const auto palette = QApplication::palette();
    const auto colour = ground < 0 ? viewColours(palette).background : palette.color(QPalette::ColorRole(ground));
    Ground window(colour);
    auto *layout = new QVBoxLayout(&window);
    auto *group = new QGroupBox(u"Group"_s);
    group->setCheckable(true);
    group->setChecked(false);
    const QList<QWidget *> controls{new QCheckBox(u"Tick"_s), new QRadioButton(u"Radio"_s), group,
                                    new QLineEdit, new QComboBox, new QSpinBox};
    for (auto *control : controls) {
        control->setFocusPolicy(Qt::StrongFocus); // on macOS Tab goes to fields only, unless the system says otherwise
        layout->addWidget(control);
    }
    auto *last = new QLineEdit;
    layout->addWidget(last);
    window.show();
    window.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&window));

    last->setFocus();
    for (const auto *control : controls) {
        const auto name = QString::fromLatin1(control->metaObject()->className());
        const double plain = weakestSide(window, *control, colour);
        QVERIFY2(plain >= LEAST, told(name, plain));
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QVERIFY2(control->hasFocus(), qPrintable(name));
        const double focused = weakestSide(window, *control, colour);
        QVERIFY2(focused >= LEAST, told(name + u" with the focus"_s, focused));
    }
}

// R-APP-026 TC-6
void OutlinesTest::rowsOfAList() {
    QListWidget list;
    list.setAlternatingRowColors(true);
    list.setSelectionMode(QAbstractItemView::MultiSelection);
    for (int row = 0; row < 4; ++row) {
        auto *item = new QListWidgetItem(&list);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        item->setSelected(row >= 2);
    }
    list.show();
    const auto measure = [&list](const QString &when) {
        const auto picture = list.viewport()->grab().toImage();
        for (int row = 0; row < list.count(); ++row) {
            const double found = boxInRow(picture, list.visualItemRect(list.item(row)));
            QVERIFY2(found >= LEAST, told(u"row %1 %2"_s.arg(row).arg(when), found));
        }
    };
    measure(u"without the focus"_s);
    if (QTest::currentTestFailed())
        return;
    list.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&list));
    list.setFocus(Qt::TabFocusReason);
    for (int row = 0; row < list.count(); ++row) {
        list.setCurrentRow(row, QItemSelectionModel::NoUpdate);
        measure(u"with the focus on row %1"_s.arg(row));
        if (QTest::currentTestFailed())
            return;
    }
}

// R-APP-026 TC-6
void OutlinesTest::entriesOfAMenu() {
    QMenu menu;
    for (int entry = 0; entry < 2; ++entry)
        menu.addAction(u" "_s)->setCheckable(true);
    menu.setMinimumWidth(scaled(120));
    menu.adjustSize();
    menu.setActiveAction(menu.actions().last());
    const auto picture = menu.grab().toImage();
    for (auto *action : menu.actions()) {
        const double found = boxInRow(picture, menu.actionGeometry(action));
        QVERIFY2(found >= LEAST, told(action == menu.activeAction() ? u"the entry under the pointer"_s : u"an entry"_s, found));
    }
}

QTEST_MAIN(OutlinesTest)
#include "outlines_test.moc"
