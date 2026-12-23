#include "publish_dialog.h"

#include "interface_scale.h"
#include "library_parts.h"
#include "library_rail.h"
#include "library_space.h"
#include "lock.h"
#include "project.h"
#include "screen_part.h"
#include "scroll_dialog.h"
#include "translations.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

/** The columns of the settings (E3). */
enum SettingColumn { NAME, LABEL, SMALLEST, LARGEST };

/** Why a size does not build, kept in its status cell; empty when it builds. */
constexpr int FAULT = Qt::UserRole;

/** A line under a part of the dialog that says something about it. */
QLabel *line(const QString &objectName, std::optional<WordsFrom> from = std::nullopt) {
    auto *label = new QLabel;
    label->setObjectName(objectName);
    label->setWordWrap(true);
    label->setTextFormat(Qt::PlainText);
    if (from)
        showsWordsFrom(*label, *from);
    label->hide();
    return label;
}

QLabel *heading(const QString &text) {
    auto *label = new QLabel(text);
    auto font = label->font();
    font.setBold(true);
    label->setFont(font);
    return label;
}

QTableWidget *table(const QStringList &headings) {
    auto *table = new QTableWidget(0, int(headings.size()));
    table->setHorizontalHeaderLabels(headings);
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setEditTriggers(QAbstractItemView::AllEditTriggers); // filled by keyboard (A1)
    setScaledMinimumSize(*table, {380, 150});
    return table;
}

} // namespace

PublishDialog::PublishDialog(const Project &project, LibraryRail &rail, QWidget *parent)
    : QDialog(parent), m_project(project), m_rail(rail), m_part(new QComboBox), m_shelf(new QComboBox), m_partLabel(new QLabel(tr("Part:"))),
      m_mine(new QRadioButton(tr("My library"))), m_space(new QRadioButton(tr("Space library"))),
      m_readOnly(line(u"spaceReadOnly"_s)), m_noParameters(new QLabel), m_taken(line(u"templateTaken"_s, WordsFrom::data)),
      m_problem(line(u"templateProblem"_s, WordsFrom::core)), m_result(line(u"publishResult"_s, WordsFrom::core)), m_name(new QLineEdit),
      m_tags(new QLineEdit), m_source(new QLineEdit), m_settings(table({tr("Parameter"), tr("Label"), tr("Smallest"), tr("Largest")})),
      m_sizes(table({})), m_removeSize(new QPushButton(tr("Remove size"))), m_publish(new QPushButton), m_close(new QPushButton(tr("Cancel"))),
      m_building([](const Asked &asked, const JobToken &token) { return Project::readApart(*asked.apart, token.flag()); },
                 [this](const Asked &asked) { return asked.number == m_asked; },
                 [this](const Asked &, const std::optional<QByteArray> &read) {
                     take(read ? QJsonDocument::fromJson(*read).object() : QJsonObject{{u"problem"_s, tr("The template could not be read.")}});
                 }) {
    nameScreenPart(*this, QLatin1StringView("DLG-LIB-01"), tr("Publish as template"));
    setWindowTitle(tr("Publish as template"));
    m_content = new QWidget;
    auto *columns = new QHBoxLayout;
    setScaledSpacing(*columns, 24);
    auto *left = new QVBoxLayout;
    setScaledSpacing(*left, 8);
    auto *partRow = new QHBoxLayout;
    m_part->setObjectName(u"templatePart"_s);
    m_part->setAccessibleName(tr("Part"));
    for (auto *box : {m_part, m_shelf}) {
        box->setMinimumContentsLength(16);
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon); // one width, whatever the names; a long one ends in "…"
    }
    showsWordsFrom(*m_part, WordsFrom::data);
    m_partLabel->setBuddy(m_part);
    partRow->addWidget(m_partLabel);
    partRow->addWidget(m_part, 1);
    connect(m_part, &QComboBox::currentIndexChanged, this, [this] {
        m_named = false; // the name follows the part again
        m_name->clear();
        ask();
    });
    left->addLayout(partRow);
    left->addWidget(makeTarget());

    auto *named = new QWidget;
    nameScreenPart(*named, QLatin1StringView("DLG-LIB-01.E1"), tr("Name, shelf and tags"));
    auto *form = new QFormLayout(named);
    form->setContentsMargins(0, 0, 0, 0);
    m_name->setObjectName(u"templateName"_s);
    showsWordsFrom(*m_name, WordsFrom::data);
    connect(m_name, &QLineEdit::textEdited, this, [this] { m_named = true; });
    connect(m_name, &QLineEdit::textChanged, this, &PublishDialog::ask);
    form->addRow(tr("Name:"), m_name);
    m_shelf->setObjectName(u"templateShelf"_s);
    showsWordsFrom(*m_shelf, WordsFrom::data);
    for (const auto &[id, name] : m_rail.shelves())
        m_shelf->addItem(name, id);
    m_shelf->setCurrentIndex(std::max(0, m_shelf->findData(m_rail.shelf())));
    connect(m_shelf, &QComboBox::currentIndexChanged, this, &PublishDialog::ask);
    form->addRow(tr("Shelf:"), m_shelf);
    m_tags->setObjectName(u"templateTags"_s);
    m_tags->setPlaceholderText(tr("Words to find it by, with commas"));
    showsWordsFrom(*m_tags, WordsFrom::data);
    connect(m_tags, &QLineEdit::textChanged, this, &PublishDialog::ask);
    form->addRow(tr("Tags:"), m_tags);
    left->addWidget(named);
    left->addWidget(makeSettings(), 1);

    auto *right = new QVBoxLayout;
    setScaledSpacing(*right, 8);
    auto *source = new QWidget;
    nameScreenPart(*source, QLatin1StringView("DLG-LIB-01.E7"), tr("Dimension source"));
    auto *sourceForm = new QFormLayout(source);
    sourceForm->setContentsMargins(0, 0, 0, 0);
    m_source->setObjectName(u"templateSource"_s);
    m_source->setPlaceholderText(tr("Measured by me"));
    setScaledMinimumWidth(*m_source, 160);
    m_source->setToolTip(tr("Where the dimensions come from, as plain text: a datasheet, a standard, or your own measurement"));
    showsWordsFrom(*m_source, WordsFrom::data);
    connect(m_source, &QLineEdit::textChanged, this, &PublishDialog::ask);
    sourceForm->addRow(tr("Dimension source:"), m_source);
    right->addWidget(source);
    right->addWidget(makeLater());
    right->addStretch(1);

    columns->addLayout(left, 3);
    columns->addLayout(right, 2);
    auto *layout = new QVBoxLayout(m_content);
    setScaledSpacing(*layout, 12);
    layout->addLayout(columns);
    layout->addWidget(heading(tr("Sizes")));
    layout->addWidget(makeSizes(), 1);
    layout->addWidget(m_taken);
    layout->addWidget(m_problem);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_result, 1); // where the template went, beside the buttons
    buttons->addStretch(0);           // the room before the buttons while there is no result
    connect(m_close, &QPushButton::clicked, this, &QDialog::reject);
    buttons->addWidget(m_close);
    nameScreenPart(*m_publish, QLatin1StringView("DLG-LIB-01.E9"), tr("Publish"));
    m_publish->setDefault(true);
    connect(m_publish, &QPushButton::clicked, this, &PublishDialog::publish);
    buttons->addWidget(m_publish);
    m_scroll = scroll_dialog::fill(*this, m_content, buttons); // the smallest window at 200 % scrolls it as a whole

    connect(&m_rail, &LibraryRail::spaceChanged, this, &PublishDialog::published);
    connect(&m_rail, &LibraryRail::read, this, &PublishDialog::showState);
    const auto *parts = m_rail.parts().get();
    (parts && parts->space().mayPublish ? m_space : m_mine)->setChecked(true);
    scroll_dialog::fit(*this, [this] {
        askSizesAgain(*this); // with the letters of the new scale
        return wantedSize();
    });
    ask();
}

QSize PublishDialog::wantedSize() const { return scroll_dialog::wantedSize(*this, *m_content, *m_scroll, *m_publish, 640, 520); } // more than 520 scrolls

QWidget *PublishDialog::makeTarget() {
    auto *target = new QWidget;
    auto *rows = new QVBoxLayout(target);
    rows->setContentsMargins(0, 0, 0, 0);
    auto *choice = new QWidget;
    nameScreenPart(*choice, QLatin1StringView("DLG-LIB-01.E2"), tr("Library"));
    auto *row = new QHBoxLayout(choice);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(new QLabel(tr("Library:")));
    m_mine->setObjectName(u"libraryMine"_s);
    m_space->setObjectName(u"librarySpace"_s);
    for (auto *button : {m_mine, m_space}) {
        row->addWidget(button);
        connect(button, &QRadioButton::toggled, this, &PublishDialog::showState);
    }
    row->addStretch(1);
    rows->addWidget(choice);
    m_readOnly->setText(tr("You can't write to the space library · Save to My library")); // S4
    rows->addWidget(m_readOnly);
    return target;
}

QWidget *PublishDialog::makeSettings() {
    auto *settings = new QWidget;
    auto *rows = new QVBoxLayout(settings);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->addWidget(heading(tr("Settings others can change")));
    // S1: nothing others could change; publishing with everything locked is possible all the same.
    m_noParameters->setObjectName(u"noParameters"_s);
    m_noParameters->setWordWrap(true);
    m_noParameters->setText(tr("Add at least one parameter to let others change the size") + u" · <a href=\"parameters\">"_s +
                            tr("Parameters").toHtmlEscaped() + u"</a>"_s);
    connect(m_noParameters, &QLabel::linkActivated, this, &PublishDialog::parametersWanted);
    m_noParameters->hide();
    rows->addWidget(m_noParameters);
    nameScreenPart(*m_settings, QLatin1StringView("DLG-LIB-01.E3"), tr("Settings others can change"));
    m_settings->setToolTip(tr("Tick what others may change; everything else is locked"));
    showsWordsFrom(*m_settings, WordsFrom::data); // the names of the parameters
    connect(m_settings, &QTableWidget::itemChanged, this, &PublishDialog::settingChanged);
    rows->addWidget(m_settings, 1);
    return settings;
}

QWidget *PublishDialog::makeSizes() {
    auto *sizes = new QWidget;
    auto *row = new QHBoxLayout(sizes);
    row->setContentsMargins(0, 0, 0, 0);
    nameScreenPart(*m_sizes, QLatin1StringView("DLG-LIB-01.E4"), tr("Sizes"));
    m_sizes->setToolTip(tr("Named sizes, each built before the template is published"));
    showsWordsFrom(*m_sizes, WordsFrom::data); // the names of the sizes and the parameters
    connect(m_sizes, &QTableWidget::itemChanged, this, &PublishDialog::sizeChanged);
    connect(m_sizes, &QTableWidget::currentCellChanged, this, [this] { m_removeSize->setEnabled(m_sizes->currentRow() >= 0); });
    row->addWidget(m_sizes, 1);
    auto *buttons = new QVBoxLayout;
    auto *add = new QPushButton(tr("Add size"));
    add->setObjectName(u"addSize"_s);
    add->setAutoDefault(false);
    connect(add, &QPushButton::clicked, this, [this] {
        Size size{.name = tr("Size %1").arg(m_sizeRows.size() + 1), .values = {}};
        for (const auto &name : openSettings())
            size.values.insert(name, m_formulas.value(name));
        m_sizeRows.append(size);
        showSizes();
        ask();
    });
    m_removeSize->setObjectName(u"removeSize"_s);
    m_removeSize->setAutoDefault(false);
    m_removeSize->setEnabled(false);
    connect(m_removeSize, &QPushButton::clicked, this, [this] {
        if (const auto row = m_sizes->currentRow(); row >= 0 && row < m_sizeRows.size()) {
            m_sizeRows.removeAt(row);
            showSizes();
            ask();
        }
    });
    buttons->addWidget(add);
    buttons->addWidget(m_removeSize);
    buttons->addStretch(1);
    row->addLayout(buttons);
    return sizes;
}

QWidget *PublishDialog::makeLater() {
    auto *later = new QLabel(tr("Snap points, the cut into the part it sits on and a picture come in a later version."));
    later->setObjectName(u"templateLater"_s);
    later->setWordWrap(true);
    later->setForegroundRole(QPalette::PlaceholderText);
    return later;
}

QStringList PublishDialog::openSettings() const {
    QStringList open;
    for (int row = 0; row < m_settings->rowCount(); ++row)
        if (const auto *item = m_settings->item(row, NAME); item && item->checkState() == Qt::Checked)
            open << item->text();
    return open;
}

QJsonObject PublishDialog::arguments() const {
    QJsonArray tags, settings, sizes;
    for (const auto &tag : m_tags->text().split(u','))
        if (!tag.trimmed().isEmpty())
            tags << tag.trimmed();
    const auto open = openSettings();
    for (int row = 0; row < m_settings->rowCount(); ++row) {
        if (!open.contains(m_settings->item(row, NAME)->text()))
            continue;
        QJsonObject setting{{u"name"_s, m_settings->item(row, NAME)->text()}, {u"open"_s, true}};
        for (const auto &[column, key] : {std::pair{LABEL, u"label"_s}, {SMALLEST, u"smallest"_s}, {LARGEST, u"largest"_s}})
            if (const auto *item = m_settings->item(row, column); item && !item->text().trimmed().isEmpty())
                setting.insert(key, item->text().trimmed());
        settings << setting;
    }
    for (const auto &size : m_sizeRows) {
        QJsonObject values;
        for (const auto &name : open)
            values.insert(name, size.values.value(name, m_formulas.value(name)));
        sizes << QJsonObject{{u"name"_s, size.name}, {u"values"_s, values}};
    }
    QJsonObject arguments{{u"name"_s, m_name->text()}, {u"shelf"_s, m_shelf->currentData().toString()}, {u"tags"_s, tags},
                          {u"source"_s, m_source->text()},  {u"settings"_s, settings},                    {u"sizes"_s, sizes}};
    if (const auto part = m_part->currentData().toString(); !part.isEmpty())
        arguments.insert(u"part"_s, part);
    return arguments;
}

void PublishDialog::ask() {
    QString reason;
    auto apart = m_project.queryApart(u"part_template"_s, QJsonDocument(arguments()).toJson(QJsonDocument::Compact), &reason);
    if (!apart) {
        m_building.cancel();
        take({{u"problem"_s, reason.isEmpty() ? tr("Open a project with a part to publish one.") : reason}});
        return;
    }
    for (int row = 0; row < m_sizes->rowCount(); ++row) // being built again
        if (auto *status = m_sizes->item(row, m_sizes->columnCount() - 1)) {
            const QSignalBlocker quiet(m_sizes);
            status->setText(u"…"_s);
            status->setToolTip(tr("Being built"));
        }
    m_building.start({.number = ++m_asked, .apart = std::move(apart)});
    showState();
}

void PublishDialog::take(const QJsonObject &view) {
    m_view = view;
    const auto parts = view[u"parts"].toArray();
    {
        const QSignalBlocker quiet(m_part);
        m_part->clear();
        for (const auto &part : parts)
            m_part->addItem(part[u"name"].toString(), part[u"id"].toString());
        m_part->setCurrentIndex(std::max(0, m_part->findData(view[u"part"].toString())));
    }
    m_part->setVisible(parts.size() > 1);
    m_partLabel->setVisible(parts.size() > 1);
    showSettings(view[u"parameters"].toArray());
    if (!m_named && m_name->text().isEmpty() && !m_part->currentText().isEmpty()) {
        m_name->setText(m_part->currentText()); // asks again, with the name
        return;
    }
    const auto faults = view[u"sizes"].toArray();
    const QSignalBlocker quiet(m_sizes);
    for (int row = 0; row < m_sizes->rowCount(); ++row) {
        auto *status = m_sizes->item(row, m_sizes->columnCount() - 1);
        const auto fault = row < faults.size() ? faults[row][u"fault"].toString() : QString();
        status->setData(FAULT, fault);
        status->setText(fault.isEmpty() ? u"✓"_s : tr("Does not build"));
        status->setToolTip(fault.isEmpty() ? tr("Builds") : fault);
        status->setForeground(fault.isEmpty() ? QColor(30, 140, 60) : palette().color(QPalette::Text));
        for (int column = 0; column < m_sizes->columnCount(); ++column) // S2: the row is red
            m_sizes->item(row, column)->setBackground(fault.isEmpty() ? QBrush() : QBrush(QColor(235, 110, 100, 120)));
    }
    showState();
    if (!isVisible()) { // the size it has when the scale changes to this one, without the hidden parts
        askSizesAgain(*this);
        fitToScreen(*this, wantedSize());
    }
}

void PublishDialog::showSettings(const QJsonArray &parameters) {
    QStringList names;
    for (const auto &parameter : parameters) {
        names << parameter[u"name"].toString();
        m_formulas.insert(names.last(), parameter[u"formula"].toString());
    }
    QStringList shown;
    for (int row = 0; row < m_settings->rowCount(); ++row)
        shown << m_settings->item(row, NAME)->text();
    m_noParameters->setVisible(m_view.contains(u"parameters") && names.isEmpty());
    if (names == shown)
        return;
    QHash<QString, QStringList> kept; // what was said of a setting still there
    const auto open = openSettings();
    for (int row = 0; row < m_settings->rowCount(); ++row)
        kept.insert(m_settings->item(row, NAME)->text(), {m_settings->item(row, LABEL)->text(), m_settings->item(row, SMALLEST)->text(),
                                                          m_settings->item(row, LARGEST)->text()});
    {
        const QSignalBlocker quiet(m_settings);
        m_settings->setRowCount(0);
        for (const auto &name : std::as_const(names)) {
            const int row = m_settings->rowCount();
            m_settings->insertRow(row);
            auto *setting = new QTableWidgetItem(name);
            setting->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
            setting->setCheckState(open.contains(name) ? Qt::Checked : Qt::Unchecked);
            m_settings->setItem(row, NAME, setting);
            const auto said = kept.value(name, {name, {}, {}});
            for (int column = LABEL; column <= LARGEST; ++column)
                m_settings->setItem(row, column, new QTableWidgetItem(said.value(column - 1)));
        }
    }
    for (int row = 0; row < m_settings->rowCount(); ++row)
        showLock(row);
    showSizes();
}

void PublishDialog::showLock(int row) {
    const QSignalBlocker quiet(m_settings);
    auto *setting = m_settings->item(row, NAME);
    const bool open = setting->checkState() == Qt::Checked;
    setting->setIcon(open ? QIcon() : lockIcon(*this)); // unticked ones show a lock (E3)
    setting->setToolTip(open ? tr("Others can change this setting") : tr("Locked: others keep it as it is"));
    for (int column = LABEL; column <= LARGEST; ++column) {
        auto *cell = m_settings->item(row, column);
        cell->setFlags(open ? Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable : Qt::ItemIsSelectable);
    }
}

void PublishDialog::settingChanged(QTableWidgetItem *item) {
    if (item->column() == NAME) {
        showLock(item->row());
        showSizes();
    }
    ask();
}

void PublishDialog::showSizes() {
    const auto open = openSettings();
    const QSignalBlocker quiet(m_sizes);
    m_sizes->clear();
    m_sizes->setColumnCount(int(open.size()) + 2);
    m_sizes->setHorizontalHeaderLabels(QStringList{tr("Name")} + open + QStringList{tr("Builds")});
    m_sizes->setRowCount(int(m_sizeRows.size()));
    for (int row = 0; row < m_sizeRows.size(); ++row) {
        auto &size = m_sizeRows[row];
        m_sizes->setItem(row, 0, new QTableWidgetItem(size.name));
        for (int column = 0; column < open.size(); ++column) {
            if (!size.values.contains(open[column]))
                size.values.insert(open[column], m_formulas.value(open[column]));
            m_sizes->setItem(row, column + 1, new QTableWidgetItem(size.values.value(open[column])));
        }
        auto *status = new QTableWidgetItem(u"…"_s);
        status->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_sizes->setItem(row, int(open.size()) + 1, status);
    }
    m_removeSize->setEnabled(m_sizes->currentRow() >= 0);
}

void PublishDialog::sizeChanged(QTableWidgetItem *item) {
    const int row = item->row(), column = item->column();
    if (row >= m_sizeRows.size())
        return;
    const auto open = openSettings();
    if (column == 0)
        m_sizeRows[row].name = item->text().trimmed();
    else if (column <= open.size())
        m_sizeRows[row].values.insert(open[column - 1], item->text().trimmed());
    else
        return;
    ask();
}

bool PublishDialog::toSpace() const { return m_space->isChecked() && m_space->isEnabled(); }

std::optional<QString> PublishDialog::takenBy(bool &mine) const {
    mine = false;
    const auto *parts = m_rail.parts().get();
    const auto id = m_view[u"id"].toString(), name = m_name->text().trimmed();
    if (!parts || name.isEmpty())
        return std::nullopt;
    const auto who = LibrarySpace::who().trimmed();
    const auto origin = toSpace() ? u"space"_s : u"member"_s;
    for (const auto &part : parts->parts()) {
        if (part.id != id && part.name.compare(name, Qt::CaseInsensitive) != 0)
            continue;
        if (part.origin == u"builtIn")
            return tr("HackCAD's built-in library");
        if (part.origin != origin)
            continue;
        if (origin == u"space" && part.owner.trimmed() != who)
            return part.owner.trimmed().isEmpty() ? tr("another member") : part.owner.trimmed();
        mine = mine || part.id == id;
    }
    return std::nullopt;
}

void PublishDialog::showState() {
    const auto *parts = m_rail.parts().get();
    const auto space = parts ? parts->space() : LibraryParts::Space();
    m_space->setVisible(space.state != u"none");
    m_space->setEnabled(space.mayPublish);
    if (!space.mayPublish && m_space->isChecked())
        m_mine->setChecked(true); // S4
    m_readOnly->setVisible(space.state != u"none" && !space.mayPublish);

    bool mine = false;
    const auto other = takenBy(mine);
    m_taken->setVisible(other || mine);
    if (other) // S3: another member's name
        m_taken->setText(tr("%1 is already there, shared by %2 · Choose another name").arg(m_name->text().trimmed(), *other));
    else if (mine)
        m_taken->setText(tr("%1 is yours already: this publishes a new version of it").arg(m_name->text().trimmed()));

    auto problem = m_view[u"problem"].toString();
    if (problem.isEmpty() && !m_view[u"fault"].toString().isEmpty())
        problem = tr("The part does not build: %1").arg(m_view[u"fault"].toString());
    m_problem->setText(problem);
    m_problem->setVisible(!problem.isEmpty() && !isBuilding());

    bool sizesBuild = true;
    for (int row = 0; row < m_sizes->rowCount(); ++row)
        if (const auto *status = m_sizes->item(row, m_sizes->columnCount() - 1); status && !status->data(FAULT).toString().isEmpty())
            sizesBuild = false;
    QString why;
    if (isBuilding())
        why = tr("The sizes are being built");
    else if (!m_sent.isEmpty())
        why = tr("Being published");
    else if (m_name->text().trimmed().isEmpty())
        why = tr("Give the template a name");
    else if (!problem.isEmpty() || m_view[u"file"].toString().isEmpty())
        why = problem.isEmpty() ? tr("The template could not be made") : problem;
    else if (!sizesBuild)
        why = tr("A size does not build: change it or remove it"); // S2
    else if (other)
        why = tr("Choose another name");
    m_publish->setText(toSpace() && space.askForApproval ? tr("Send for approval") : tr("Publish"));
    m_publish->setEnabled(why.isEmpty());
    m_publish->setToolTip(why.isEmpty() ? (toSpace() ? tr("Puts the template into the space library for everyone")
                                                     : tr("Puts the template into your own library"))
                                        : why);
}

void PublishDialog::publish() {
    m_sent = m_view[u"file"].toString();
    if (m_sent.isEmpty())
        return;
    m_result->hide();
    m_rail.changeSpace({{u"do"_s, u"publish"_s}, {u"to"_s, toSpace() ? u"space"_s : u"mine"_s}, {u"file"_s, m_sent}});
    showState();
}

void PublishDialog::published(const QJsonObject &change, const QString &refusal, const QJsonObject &answer) {
    if (m_sent.isEmpty() || change[u"do"].toString() != u"publish" || change[u"file"].toString() != m_sent)
        return;
    m_sent.clear();
    const auto version = answer[u"version"].toString(), where = answer[u"where"].toString();
    if (!refusal.isEmpty())
        m_result->setText(refusal);
    else if (where == u"request")
        m_result->setText(tr("Sent for approval as version %1: the admin of the space library looks at it next.").arg(version));
    else if (where == u"shelf")
        m_result->setText(tr("Published as version %1 in the space library.").arg(version));
    else
        m_result->setText(tr("Saved to My library as version %1.").arg(version));
    m_result->show();
    if (refusal.isEmpty())
        m_close->setText(tr("Close"));
    showState();
}
