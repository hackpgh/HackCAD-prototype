#include "settings_dialog.h"

#include "camera_keys.h"
#include "screen_part.h"
#include "tester_reports_page.h"

#include <QCheckBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

/** A mouse whose middle button is marked, and a Shift key before it when that is held as well. */
class MousePicture : public QWidget {
public:
    /** A picture with the Shift key or without. */
    explicit MousePicture(bool shift) : m_shift(shift) { setFixedSize(84, 48); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(palette().color(QPalette::WindowText), 1.2));
        if (m_shift) {
            painter.setBrush(palette().base());
            painter.drawRoundedRect(QRectF(1, 14, 42, 20), 4, 4);
            painter.drawText(QRectF(1, 14, 42, 20), Qt::AlignCenter, QStringLiteral("Shift"));
        }
        const QRectF mouse(52, 2, 30, 44);
        painter.setBrush(palette().base());
        painter.drawRoundedRect(mouse, 14, 14);
        painter.drawLine(QPointF(mouse.left(), 20), QPointF(mouse.right(), 20));
        painter.drawLine(QPointF(mouse.center().x(), mouse.top()), QPointF(mouse.center().x(), 20));
        painter.setBrush(palette().highlight());
        painter.drawRoundedRect(QRectF(mouse.center().x() - 4, 5, 8, 13), 4, 4);
    }

private:
    bool m_shift;
};

/** Holds the pages. Asks for as much height as the highest one needs; on a small screen or with large letters it scrolls. */
class PageArea : public QScrollArea {
public:
    /** Takes the pages. */
    explicit PageArea(QWidget &pages) {
        setFrameShape(QFrame::NoFrame);
        setWidgetResizable(true);
        setWidget(&pages);
        setMinimumSize(446, 250);
    }
    QSize sizeHint() const override {
        const auto wanted = widget()->sizeHint().expandedTo(minimumSize());
        return {wanted.width(), std::max(wanted.height(), widget()->heightForWidth(wanted.width()))};
    }
};

} // namespace

SettingsDialog::SettingsDialog(Settings &settings, ProjectTypes &types, QWidget *parent, TesterReports *reports)
    : QDialog(parent), m_settings(settings), m_types(types), m_list(new QListWidget), m_pages(new QStackedWidget) {
    setObjectName(QStringLiteral("DLG-SHELL-03"));
    setWindowTitle(tr("Settings"));
    m_list->setObjectName(QStringLiteral("settingsPages"));
    m_list->setAccessibleName(tr("Pages"));
    m_list->setFixedWidth(186);
    connect(m_list, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);
    addPage(QLatin1StringView("DLG-SHELL-03.E2"), tr("Navigation"), *navigationPage());
    addPage(QLatin1StringView("DLG-SHELL-03.E3"), tr("Learning"), *learningPage());
    addPage(QLatin1StringView("DLG-SHELL-03.E4"), tr("Files"), *filesPage());
    if (reports)
        addPage(QLatin1StringView("DLG-SHELL-03.E5"), tr("Tester reports"), *new TesterReportsPage(*reports));
    m_list->setCurrentRow(0);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);
    layout->addWidget(m_list);
    layout->addWidget(new PageArea(*m_pages), 1);

    connect(&m_types, &ProjectTypes::changed, this, &SettingsDialog::showFolder);
    connect(&m_settings, &Settings::profileFolderChanged, this, &SettingsDialog::showProfileFolder);
    showFolder();
    showProfileFolder();
    m_types.reload(); // a file may have been corrected, or the drive is back
}

void SettingsDialog::showSetting(const QString &control) {
    auto *found = findChild<QWidget *>(control);
    for (int i = 0; found && i < m_pages->count(); ++i)
        if (m_pages->widget(i)->isAncestorOf(found)) {
            m_list->setCurrentRow(i);
            found->setFocus(Qt::OtherFocusReason);
        }
}

QList<SearchEntry> SettingsDialog::searchEntries() {
    const auto entry = [](const char *control, const QString &name, const QString &page, const QString &otherNames) {
        SearchEntry setting;
        setting.kind = SearchEntry::Setting;
        setting.id = QLatin1StringView(control);
        setting.name = name;
        setting.place = page;
        setting.otherNames = otherNames.split(QStringLiteral(", "));
        return setting;
    };
    //: The last texts are other names that people may search for, with commas between them
    return {entry("navigationSketchUp", tr("SketchUp style"), tr("Navigation"), tr("mouse, orbit, pan, middle button, camera, scroll, wheel, trackpad, zoom, pinch")),
            entry("navigationFusion", tr("Fusion style"), tr("Navigation"), tr("mouse, orbit, pan, middle button, camera, scroll, wheel, trackpad, zoom, pinch")),
            entry("guidedMode", tr("Guided mode"), tr("Learning"), tr("hints, help, tutorial, beginner, step by step")),
            entry("spaceFolder", tr("Space folder"), tr("Files"), tr("shared folder, network drive, makerspace")),
            entry("profileFolder", tr("Member profile folder"), tr("Files"), tr("my settings, roaming, user folder"))};
}

/** Puts a page with its title into the dialog. */
void SettingsDialog::addPage(QLatin1StringView clause, const QString &title, QWidget &page) {
    auto *whole = new QWidget;
    nameScreenPart(*whole, clause, title);
    auto *heading = new QLabel(title);
    auto bold = heading->font();
    bold.setBold(true);
    heading->setFont(bold);
    auto *layout = new QVBoxLayout(whole);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);
    layout->addWidget(heading);
    layout->addWidget(&page);
    layout->addStretch();
    m_pages->addWidget(whole);
    m_list->addItem(title);
}

/** The two ways to move the camera, each with a picture. */
QWidget *SettingsDialog::navigationPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    const auto add = [&](Navigation navigation, const QString &name, const char *objectName, bool shiftOrbits) {
        auto *choice = new QRadioButton(name);
        choice->setObjectName(QLatin1StringView(objectName));
        choice->setChecked(m_settings.navigation() == navigation);
        choice->setAccessibleDescription(shiftOrbits ? tr("Orbit with Shift and the middle button, pan with the middle button")
                                                     : tr("Orbit with the middle button, pan with Shift and the middle button"));
        connect(choice, &QRadioButton::toggled, this, [this, navigation](bool on) {
            if (on)
                m_settings.setNavigation(navigation);
        });
        layout->addWidget(choice);
        auto *pictures = new QHBoxLayout;
        pictures->setContentsMargins(24, 0, 0, 8);
        pictures->setSpacing(10);
        for (const bool orbit : {true, false}) {
            pictures->addWidget(new QLabel(orbit ? tr("Orbit") : tr("Pan")));
            pictures->addWidget(new MousePicture(orbit == shiftOrbits));
            pictures->addSpacing(16);
        }
        pictures->addStretch();
        layout->addLayout(pictures);
    };
    add(Navigation::SketchUp, tr("SketchUp style"), "navigationSketchUp", false);
    add(Navigation::Fusion, tr("Fusion style"), "navigationFusion", true);

    auto *title = new QLabel(tr("Scroll and trackpad"));
    auto bold = title->font();
    bold.setBold(true);
    title->setFont(bold);
    layout->addWidget(title);
    auto *table = new QWidget;
    table->setObjectName(QStringLiteral("scrollTable"));
    auto *rows = new QGridLayout(table);
    rows->setContentsMargins(24, 0, 0, 0);
    rows->setHorizontalSpacing(24);
    rows->setVerticalSpacing(4);
    rows->setColumnStretch(1, 1);
    const std::pair<QString, QString> gestures[] = {
        {tr("Scroll"), tr("Zoom at the pointer")},
        {MAC_KEYS ? tr("Option + scroll") : tr("Alt + scroll"), tr("Orbit")},
        {MAC_KEYS ? tr("Control + scroll") : tr("Ctrl + scroll"), tr("Pan")},
        {tr("Pinch"), tr("Zoom at the pointer")},
        {MAC_KEYS ? tr("Option + left drag") : tr("Alt + left drag"), tr("Same as the middle button")},
    };
    for (int row = 0; const auto &[gesture, effect] : gestures) {
        rows->addWidget(new QLabel(gesture), row, 0);
        rows->addWidget(new QLabel(effect), row++, 1);
    }
    layout->addWidget(table);
    if (MAC_KEYS) {
        auto *zoom = new QLabel(tr("If macOS Zoom is set to use Control with scrolling, macOS takes that gesture first. Change it in "
                                   "System Settings › Accessibility › Zoom, or pan with the Pan button."));
        zoom->setObjectName(QStringLiteral("macZoom"));
        zoom->setWordWrap(true);
        zoom->setForegroundRole(QPalette::PlaceholderText);
        layout->addWidget(zoom);
    }
    return page;
}

/** How much the app explains. */
QWidget *SettingsDialog::learningPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    auto *guided = new QCheckBox(tr("Guided mode"));
    guided->setObjectName(QStringLiteral("guidedMode"));
    auto *line = new QLabel(tr("HackCAD says what to do next. The model is the same with and without it"));
    line->setWordWrap(true);
    line->setForegroundRole(QPalette::PlaceholderText);
    guided->setAccessibleDescription(line->text());
    layout->addWidget(guided);
    layout->addWidget(line);
    const auto show = [this, guided] { guided->setChecked(m_settings.isGuided()); };
    connect(guided, &QCheckBox::toggled, &m_settings, &Settings::setGuided);
    connect(&m_settings, &Settings::guidedChanged, guided, show);
    show();
    return page;
}

/** Adds a folder that can be typed or chosen, and below it a line about a problem. */
SettingsDialog::FolderRow SettingsDialog::addFolder(QFormLayout &form, const QString &title, const char *name,
                                                    QString (*folder)(const Settings &), void (Settings::*choose)(const QString &)) {
    auto *row = new QWidget;
    auto *fields = new QHBoxLayout(row);
    fields->setContentsMargins(0, 0, 0, 0);
    auto *field = new QLineEdit;
    field->setObjectName(QLatin1StringView(name));
    field->setPlaceholderText(tr("None"));
    auto *button = new QPushButton(tr("Choose…"));
    button->setObjectName(QStringLiteral("choose") + QString(QLatin1StringView(name)).replace(0, 1, QChar(name[0]).toUpper()));
    button->setAccessibleDescription(title);
    button->setAutoDefault(false); // Enter in the field takes the path and nothing else
    fields->addWidget(field, 1);
    fields->addWidget(button);
    auto *label = new QLabel(title);
    label->setBuddy(field);
    form.addRow(label, row);

    auto *problem = new QLabel;
    problem->setObjectName(QLatin1StringView(name) + QStringLiteral("Unreachable"));
    QPalette amber;
    amber.setColor(QPalette::Window, QColor(0xffc107));
    amber.setColor(QPalette::WindowText, Qt::black);
    problem->setPalette(amber);
    problem->setAutoFillBackground(true);
    problem->setMargin(6);
    problem->setTextFormat(Qt::PlainText); // a file name may look like HTML
    problem->setWordWrap(true);
    problem->setTextInteractionFlags(Qt::TextSelectableByMouse);
    form.addRow(problem);

    connect(field, &QLineEdit::editingFinished, this, [this, field, choose] {
        (m_settings.*choose)(QDir::fromNativeSeparators(field->text().trimmed()));
    });
    connect(button, &QPushButton::clicked, this, [this, title, folder, choose] {
        const auto chosen = QFileDialog::getExistingDirectory(this, QString(title).remove(QLatin1Char('&')), folder(m_settings));
        if (!chosen.isEmpty())
            (m_settings.*choose)(chosen);
    });
    return {field, problem};
}

/** Where the shared files and those of the member are, and what is wrong with them. */
QWidget *SettingsDialog::filesPage() {
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->setContentsMargins(0, 0, 0, 0);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    m_space = addFolder(*form, tr("&Space folder"), "spaceFolder", [](const Settings &settings) { return settings.spaceFolder(); },
                        &Settings::setSpaceFolder);
    m_faulty = new QLabel;
    m_faulty->setObjectName(QStringLiteral("spaceFolderFaulty"));
    m_faulty->setTextFormat(Qt::PlainText);
    m_faulty->setWordWrap(true);
    m_faulty->setTextInteractionFlags(Qt::TextSelectableByMouse);
    form->addRow(m_faulty);
    m_profile = addFolder(*form, tr("&Member profile folder"), "profileFolder",
                          [](const Settings &settings) { return settings.profile().folder(); }, &Settings::setProfileFolder);
    connect(&m_settings, &Settings::spaceFolderChanged, this, &SettingsDialog::showFolder);
    return page;
}

/** Shows the folder of the space and how reading it went. */
void SettingsDialog::showFolder() {
    m_space.field->setText(QDir::toNativeSeparators(m_settings.spaceFolder()));
    const auto &folder = m_types.unreachable();
    m_space.problem->setText(tr("Can't reach %1. Using the built-in project types").arg(QDir::toNativeSeparators(folder)));
    m_space.problem->setVisible(!folder.isEmpty());
    QStringList lines;
    for (const auto &[file, reason] : m_types.faulty())
        lines << tr("%1 is not used. %2").arg(file, reason);
    m_faulty->setText(lines.join(QLatin1Char('\n')));
    m_faulty->setVisible(!lines.isEmpty());
}

/** Shows the folder of the member, and whether it can be reached. */
void SettingsDialog::showProfileFolder() {
    const auto folder = QDir::toNativeSeparators(m_settings.profile().folder());
    if (!m_profile.field->hasFocus() || !m_profile.field->isModified())
        m_profile.field->setText(folder);
    m_profile.problem->setText(tr("Can't reach %1. Using this computer's copy until it's back").arg(folder));
    m_profile.problem->setVisible(m_settings.profile().isUnreachable());
}
