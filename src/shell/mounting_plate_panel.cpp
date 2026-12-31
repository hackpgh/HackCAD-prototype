#include "mounting_plate_panel.h"

#include "model_operation_mode.h"
#include "project.h"
#include "stock_facts.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QComboBox>
#include <QFormLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QScopedValueRollback>

using namespace Qt::StringLiterals;

namespace {

constexpr int FEATURE = Qt::UserRole;

/** "4 holes", or what holds a board without them (S2). */
QString holdWords(int holes) {
    if (holes == 0)
        return MountingPlatePanel::tr("No holes: corner supports");
    return holes == 1 ? MountingPlatePanel::tr("1 hole") : MountingPlatePanel::tr("%1 holes").arg(holes);
}

} // namespace

MountingPlatePanel::MountingPlatePanel(Project &project, QWidget *parent)
    : StockedPanel(project, parent, false), m_modules(operation_panel::rowList(u"plateModules"_s, tr("Modules"))), m_none(new WrappedLabel), m_stands(new WrappedLabel), m_fit(new QComboBox), m_fixing(new QComboBox) {
    auto &list = addGroup(tr("Modules"), "DLG-ELEC-06.E1"_L1);
    list.addRow(operation_panel::headingOf(tr("Modules")));
    m_modules->setToolTip(tr("Tick the modules that go on the plate. In the 3D view the arrow keys move the one that is chosen"));
    list.addRow(m_modules);
    m_none->setObjectName(u"plateNone"_s);
    list.addRow(m_none);

    auto &plate = addGroup(tr("Plate"), "DLG-ELEC-06.E2"_L1);
    m_fit->setObjectName(u"plateFit"_s);
    m_fit->addItem(tr("Fit to modules"), true);
    m_fit->addItem(tr("Type the size"), false);
    m_fit->setToolTip(tr("The plate reaches 3 mm around its modules, or has the size that you type"));
    auto *fit = new QLabel(tr("Plate"));
    fit->setBuddy(m_fit);
    plate.addRow(fit, m_fit);
    auto &size = addGroup(tr("Size of the plate"), {});
    m_size = size.parentWidget();
    lengths().add(size, u"length"_s, tr("Length"), tr("plate length"), tr("Along X. The modules stand in the middle"));
    lengths().add(size, u"width"_s, tr("Width"), tr("plate width"), tr("Along Y. The modules stand in the middle"));
    auto &thick = addGroup(tr("Thickness of the plate"), {});
    lengths().add(thick, u"thickness"_s, tr("Thickness"), tr("plate thickness"), tr("How thick the plate is without its standoffs"));

    auto &stands = addGroup(tr("Standoffs"), "DLG-ELEC-06.E3"_L1);
    m_fixing->setObjectName(u"plateFixing"_s);
    m_fixing->addItem(tr("Heat-set insert"), u"insert"_s);
    m_fixing->addItem(tr("Screw into plastic"), u"screw"_s);
    m_fixing->setToolTip(tr("What the holes of the standoffs are for: brass inserts that you press in with a soldering iron, or screws that cut their own thread"));
    auto *fixing = new QLabel(tr("Standoffs"));
    fixing->setBuddy(m_fixing);
    stands.addRow(fixing, m_fixing);
    lengths().add(stands, u"standoff"_s, tr("Height"), tr("standoff height"), tr("From the plate to the lower side of the boards. Soldered pins need room here"));
    m_stands->setObjectName(u"plateStands"_s);
    stands.addRow(m_stands);
    auto &apart = addGroup(tr("Spacing"), "DLG-ELEC-06.E4"_L1);
    lengths().add(apart, u"spacing"_s, tr("Spacing"), tr("module spacing"), tr("Modules that are closer to each other than this are moved apart"));
    addFoot("plate"_L1);

    connect(m_modules, &QListWidget::itemChanged, this, [this](const QListWidgetItem *item) {
        if (m_loads)
            return;
        const auto id = item->data(FEATURE).toString();
        item->checkState() == Qt::Checked ? static_cast<void>(m_leftOut.remove(id)) : static_cast<void>(m_leftOut.insert(id));
        emit edited();
    });
    connect(m_modules, &QListWidget::currentRowChanged, this, [this] {
        if (!m_loads)
            emit currentChanged();
    });
    connect(m_fit, &QComboBox::currentIndexChanged, this, [this] {
        showSize();
        emit edited();
    });
    connect(m_fixing, &QComboBox::currentIndexChanged, this, &MountingPlatePanel::edited);
    reset();
}

void MountingPlatePanel::showSize() { m_size->setVisible(!m_fit->currentData().toBool()); }

void MountingPlatePanel::reset() {
    m_own.clear();
    m_leftOut.clear();
    load({{u"thickness"_s, 3}, {u"standoff"_s, 5}, {u"spacing"_s, 2}}, {});
    showStep(false);
}

void MountingPlatePanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    m_own.clear();
    m_leftOut.clear();
    for (const auto &one : settings["modules"_L1].toArray())
        m_own << one.toString();
    sizes().load(settings, formulas);
    const QList<QPair<QString, QString>> usual{{u"thickness"_s, u"3 mm"_s}, {u"standoff"_s, u"5 mm"_s}, {u"spacing"_s, u"2 mm"_s}, {u"length"_s, u"100 mm"_s}, {u"width"_s, u"100 mm"_s}};
    for (const auto &[key, value] : usual) // the length and the width are replaced by those of the preview
        if (!settings.contains(key))
            sizes().start(key, value, value);
    {
        const QSignalBlocker quietFit(m_fit), quietFixing(m_fixing);
        m_fit->setCurrentIndex(settings.contains("length"_L1) || settings.contains("width"_L1) ? 1 : 0);
        m_fixing->setCurrentIndex(qMax(0, m_fixing->findData(settings["fixing"_L1].toString())));
    }
    showSize();
    readModules();
    if (!m_own.isEmpty()) // a free module joins a plate that is there only when it is ticked
        for (int i = 0; i < m_modules->count(); ++i)
            if (const auto id = m_modules->item(i)->data(FEATURE).toString(); !m_own.contains(id))
                m_leftOut.insert(id);
    readModules();
    showStep(true);
    showPreview({});
}

void MountingPlatePanel::readModules() {
    const QScopedValueRollback loads(m_loads, true);
    const auto was = current();
    m_modules->clear();
    const auto boards = QJsonDocument::fromJson(m_project.query(u"modules"_s).value_or(QByteArray()))["boards"_L1].toArray();
    for (const auto &one : boards) {
        const auto id = one["feature"_L1].toString();
        if (one["kind"_L1] == "plate"_L1 || !(one["free"_L1].toBool() || m_own.contains(id)))
            continue;
        auto *item = new QListWidgetItem(tr("%1 · %2", "a module, and how it is held").arg(one["name"_L1].toString(), holdWords(one["holes"_L1].toInt())), m_modules);
        item->setData(FEATURE, id);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(m_leftOut.contains(id) ? Qt::Unchecked : Qt::Checked);
        if (id == was)
            m_modules->setCurrentItem(item);
    }
    m_modules->setVisible(m_modules->count() > 0);
    operation_panel::fitRows(*m_modules);
    m_none->showText(m_modules->count() > 0 ? QString() : tr("Drag modules from the Electronics shelf first."));
}

QStringList MountingPlatePanel::chosen() const {
    QStringList all;
    for (int i = 0; i < m_modules->count(); ++i)
        if (m_modules->item(i)->checkState() == Qt::Checked)
            all << m_modules->item(i)->data(FEATURE).toString();
    return all;
}

QString MountingPlatePanel::current() const {
    const auto *item = m_modules->currentItem();
    return item ? item->data(FEATURE).toString() : QString();
}

void MountingPlatePanel::setCurrent(const QString &module) {
    for (int i = 0; i < m_modules->count(); ++i)
        if (m_modules->item(i)->data(FEATURE).toString() == module)
            m_modules->setCurrentRow(i);
}

QJsonObject MountingPlatePanel::arguments() const {
    auto args = sizes().arguments();
    if (m_fit->currentData().toBool())
        for (const auto &size : {u"length"_s, u"width"_s})
            args.remove(size);
    args.insert(u"fixing"_s, m_fixing->currentData().toString());
    args.insert(u"modules"_s, QJsonArray::fromStringList(chosen()));
    return args;
}

void MountingPlatePanel::showPreview(const QJsonObject &preview) {
    const auto problem = preview["problem"_L1].toString();
    showRefusal(m_modules->count() == 0 ? QString() : problem, {});
    if (m_fit->currentData().toBool() && preview.contains("length"_L1))
        for (const auto &size : {u"length"_s, u"width"_s}) { // to start from when somebody wants to type them
            const auto words = lengthWords(m_project, preview[size].toDouble());
            sizes().start(size, words, words);
        }
    QString text;
    if (const int stands = preview["stands"_L1].toInt(); stands > 0) {
        QStringList threads;
        for (const auto &one : preview["screws"_L1].toArray())
            threads << one.toString();
        const auto count = stands == 1 ? tr("1 standoff") : tr("%1 standoffs").arg(stands);
        const bool isInsert = m_fixing->currentData() == "insert"_L1;
        text = threads.isEmpty() ? count
                                 : (isInsert ? tr("%1 · %2 heat-set inserts", "16 standoffs, and M2.5") : tr("%1 · %2 screws into the plastic", "16 standoffs, and M2.5")).arg(count, threads.join(u", "_s));
    }
    m_stands->showText(text);
    settle();
}
