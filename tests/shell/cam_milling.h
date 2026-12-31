// The table top with cuts in it, a job on the Shapeoko and the bits of a space, for the tests of the cuts and their paths.
#pragma once

#include "cam_bits.h"
#include "cam_shop.h"
#include "cut_panel.h"
#include "setup_tree.h"
#include "toolpath_layer.h"

#include <functional>

namespace cam_milling {

using namespace Qt::StringLiterals;
using cam_table::Corners;

inline const Corners SQUARE{{4, 4}, {8, 4}, {8, 7}, {4, 7}};

/** The table top with a pocket of 3/8 in in it, a job on the Shapeoko and the bits of a space. */
struct Milling : cam_shop::Shop {
    QTemporaryDir space;

    explicit Milling(const Corners &corners = SQUARE)
        : Milling([&corners](Project &into) { return cam_table::pocket(into, corners); }) {}
    /** With the cuts that this adds to the table top; `more` are bits next to the twelve of the space. */
    explicit Milling(const std::function<bool(Project &)> &model, const QList<QJsonObject> &more = {}) {
        [&] {
            QVERIFY(cam_bits::fill(space.path()));
            for (const auto &bit : more)
                QVERIFY(cam_bits::write(space.path(), bit));
            app.settings.setSpaceFolder(space.path());
            QVERIFY(model(project));
            go();
            QVERIFY(create());
            QVERIFY(joinery_table::run(project, u"change_job"_s, {{u"job"_s, u"job-1"_s}, {u"material"_s, u"softwood"_s}}));
            QVERIFY(ready());
        }();
    }
    CutPanel &cut() const { return mode().cut(); }
    SetupTree &tree() const { return overview().setups(); }
    template <typename Widget> Widget &part(const QString &name) const { return *cut().findChild<Widget *>(name); }
    bool press(const QWidget &where, const QString &name) const {
        auto *button = where.findChild<QPushButton *>(name);
        if (!button || !button->isVisible() || !button->isEnabled())
            return false;
        button->click();
        return ready();
    }
    QString id(const QString &type) const {
        for (const auto &one : job()["setups"_L1][0]["operations"_L1].toArray())
            if (one["type"_L1].toString() == type)
                return one["id"_L1].toString();
        return {};
    }
    QTreeWidgetItem *row(const QString &type) const {
        const auto operations = job()["setups"_L1][0]["operations"_L1].toArray();
        for (int i = 0; i < operations.size(); ++i)
            if (operations[i]["type"_L1].toString() == type)
                return tree().topLevelItem(0)->child(i);
        return nullptr;
    }
    void choose(const QString &type) const {
        QVERIFY(row(type));
        tree().setCurrentItem(row(type));
        QVERIFY(ready());
    }
    void open(const QString &type) const {
        choose(type);
        QTest::keyClick(&tree(), Qt::Key_Return);
        QVERIFY(ready());
        QVERIFY(cut().isVisible());
    }
    /** Gives the cut the bit that is recommended for it. */
    void takeBit(const QString &type) const {
        open(type);
        QVERIFY2(press(cut(), u"cutUseBit"_s), qPrintable(words(cut(), u"cutNeeds"_s)));
        QVERIFY2(press(cut(), u"cutOk"_s), qPrintable(words(cut(), u"cutProblem"_s)));
        QVERIFY(!cut().isVisible());
    }
    ToolpathLayer::Drawn drawn(const QString &type) const { return mode().lines().drawn(id(type)); }
};

} // namespace cam_milling
