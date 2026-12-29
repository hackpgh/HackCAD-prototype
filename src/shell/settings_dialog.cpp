#include "settings_dialog.h"

#include "bit_library.h"
#include "camera_keys.h"
#include "interface_scale.h"
#include "screen_part.h"
#include "space_approval.h"
#include "steady_scroll_area.h"
#include "tester_reports_page.h"
#include "tool_library_dialog.h"
#include "translations.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDesktopServices>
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
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace {

constexpr int LIST_WIDTH = 186, AROUND = 16;

/** A grey line that explains what is above it. */
QLabel *explanation(const QString &text) {
    auto *line = new QLabel(text);
    line->setWordWrap(true);
    line->setForegroundRole(QPalette::PlaceholderText);
    return line;
}

/** A switch with the line that explains it under it, both added to the layout. */
QCheckBox *addSwitch(QVBoxLayout &layout, const QString &title, const char *name, const QString &explained) {
    auto *box = new QCheckBox(title);
    box->setObjectName(QLatin1StringView(name));
    auto *line = explanation(explained);
    box->setAccessibleDescription(line->text());
    layout.addWidget(box);
    layout.addWidget(line);
    return box;
}

/** A mouse whose middle button is marked, and a Shift key before it when that is held as well. */
class MousePicture : public QWidget {
public:
    /** A picture with the Shift key or without. */
    explicit MousePicture(bool shift) : m_shift(shift) { setScaledFixedSize(*this, {84, 48}); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(interfaceScale(), interfaceScale());
        auto letters = font(); // which have their size already
        letters.setPointSizeF(letters.pointSizeF() / interfaceScale());
        painter.setFont(letters);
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
class PageArea : public SteadyScrollArea {
public:
    /** Takes the pages. */
    explicit PageArea(QWidget &pages) {
        setWidget(&pages);
        whenScaled(*this, [this] { // beside the list, and no larger than the screen
            setMinimumSize(scaled(QSize(446, 250)).boundedTo(room()));
            updateGeometry();
        });
    }
    QSize sizeHint() const override {
        const auto wanted = widget()->sizeHint().expandedTo(minimumSize());
        const int width = std::min(wanted.width(), room().width()); // where long rows may need more lines
        // Of all pages: the widget itself only counts their lines when the page that shows has lines to wrap.
        return {width, std::max(minimumHeight(), widget()->layout()->totalHeightForWidth(width))};
    }

private:
    /** What the screen leaves beside the list. */
    QSize room() const { return roomFor(*this) - scaled(QSize(LIST_WIDTH + 3 * AROUND, 2 * AROUND)); }
};

} // namespace

SettingsDialog::SettingsDialog(Settings &settings, ProjectTypes &types, QWidget *parent, TesterReports *reports)
    : QDialog(parent), m_settings(settings), m_types(types), m_list(new QListWidget), m_pages(new QStackedWidget) {
    setObjectName(QStringLiteral("DLG-SHELL-03"));
    setWindowTitle(tr("Settings"));
    m_list->setObjectName(QStringLiteral("settingsPages"));
    m_list->setAccessibleName(tr("Pages"));
    setScaledFixedWidth(*m_list, LIST_WIDTH);
    connect(m_list, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);
    addPage(QLatin1StringView("DLG-SHELL-03.E1"), tr("Appearance"), *appearancePage());
    addPage(QLatin1StringView("DLG-SHELL-03.E2"), tr("Navigation"), *navigationPage());
    addPage(QLatin1StringView("DLG-SHELL-03.E3"), tr("Learning"), *learningPage());
    addPage(QLatin1StringView("DLG-SHELL-03.E4"), tr("Files"), *filesPage());
    if (reports)
        addPage(QLatin1StringView("DLG-SHELL-03.E5"), tr("Tester reports"), *new TesterReportsPage(*reports));
    addPage(QLatin1StringView("DLG-SHELL-03.E6"), tr("Network"), *networkPage());
    addPage(QLatin1StringView("DLG-SHELL-03.E9"), tr("Tool library"), *toolsPage());
    m_list->setCurrentRow(0);

    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, AROUND);
    setScaledSpacing(*layout, AROUND);
    layout->addWidget(m_list);
    layout->addWidget(new PageArea(*m_pages), 1);

    connect(&m_types, &ProjectTypes::changed, this, &SettingsDialog::showFolder);
    connect(&m_settings, &Settings::profileFolderChanged, this, &SettingsDialog::showProfileFolder);
    auto &approval = m_types.approval();
    connect(&approval, &SpaceApproval::changed, this, &SettingsDialog::showApproval);
    connect(&m_settings, &Settings::spaceFolderChanged, this, [&approval] { approval.reload(); }); // while the settings are open
    showFolder();
    showProfileFolder();
    approval.reload(); // calls showApproval()
    makeRoomToHit(*this);
    fitToScreen(*this, sizeHint());
    fitWhenScaled(*this, [this] { return sizeHint(); }); // so that a scale that is too large can be undone
    m_types.reload(); // a file may have been corrected, or the drive is back
}

void SettingsDialog::showSetting(const QString &control) {
    auto *found = findChild<QWidget *>(control);
    for (int i = 0; found && i < m_pages->count(); ++i)
        if (m_pages->widget(i)->isAncestorOf(found)) {
            m_list->setCurrentRow(i);
            // The space folder may not have answered yet, or it is the folder that is missing.
            m_askWanted = found == m_ask && !m_ask->isEnabled();
            (m_askWanted ? m_space.field : found)->setFocus(Qt::OtherFocusReason);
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
    return {entry("themeSystem", tr("Theme"), tr("Appearance"), tr("dark mode, light mode, high contrast, colours, colors, night, black, white")),
            entry("interfaceScale", tr("Interface scale"), tr("Appearance"), tr("zoom, text size, font size, larger, bigger, smaller, letters, retina")),
            entry("language", tr("Language"), tr("Appearance"), tr("translation, English, locale")),
            entry("navigationSketchUp", tr("SketchUp style"), tr("Navigation"), tr("mouse, orbit, pan, middle button, camera, scroll, wheel, trackpad, zoom, pinch")),
            entry("navigationFusion", tr("Fusion style"), tr("Navigation"), tr("mouse, orbit, pan, middle button, camera, scroll, wheel, trackpad, zoom, pinch")),
            entry("bringStepIntoView", tr("Bring a chosen step into view"), tr("Navigation"), tr("camera, centre, center, focus, frame, move, timeline, history, step")),
            entry("guidedMode", tr("Guided mode"), tr("Learning"), tr("hints, help, tutorial, beginner, step by step")),
            entry("resetHints", tr("Reset hints"), tr("Learning"), tr("hints, tips, show again, newcomer, beginner")),
            entry("spaceFolder", tr("Space folder"), tr("Files"), tr("shared folder, network drive, makerspace")),
            entry("askForApproval", tr("Ask for approval"), tr("Files"), tr("space library, review, admin, publish, share, moderate, permission")),
            entry("profileFolder", tr("Member profile folder"), tr("Files"), tr("my settings, roaming, user folder")),
            entry("openToolLibrary", tr("Tool library"), tr("Tool library"), tr("bits, router bits, cutters, end mills, drawer, chip load, feeds, speeds, CNC")),
            entry("checkUpdates", tr("Check for updates"), tr("Network"), tr("update, new version, upgrade, internet, online, offline, privacy"))};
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
    setScaledSpacing(*layout, 14);
    layout->addWidget(heading);
    layout->addWidget(&page);
    layout->addStretch();
    m_pages->addWidget(whole);
    auto *row = new QListWidgetItem(title, m_list);
    whenScaled(*m_list, [row] { row->setSizeHint({0, scaled(24)}); }); // large enough to hit
}

/** The theme, how large the interface is, and the language. */
QWidget *SettingsDialog::appearancePage() {
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->setContentsMargins(0, 0, 0, 0);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows); // large letters on a small screen
    whenScaled(*form, [form] {
        form->setHorizontalSpacing(0);
        form->setVerticalSpacing(scaled(12));
    });
    // The room between is part of the label: Qt forgets the spacing when it decides whether a row needs two lines, and squeezes the field.
    const auto label = [](const QString &text, QWidget *of = nullptr) {
        auto *made = new QLabel(text);
        made->setBuddy(of);
        whenScaled(*made, [made] { made->setContentsMargins(0, 0, scaled(12), 0); });
        return made;
    };

    auto *themes = new QWidget;
    auto *row = new QHBoxLayout(themes);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*row, 12);
    auto *themeLabel = label(tr("Theme"));
    const std::pair<ThemeChoice, std::pair<const char *, QString>> choices[] = {
        {ThemeChoice::System, {"themeSystem", tr("System")}},
        {ThemeChoice::Light, {"themeLight", tr("Light")}},
        {ThemeChoice::Dark, {"themeDark", tr("Dark")}},
        {ThemeChoice::HighContrast, {"themeHighContrast", tr("High contrast")}},
    };
    for (const auto &[theme, named] : choices) {
        auto *button = new QRadioButton(named.second);
        button->setObjectName(QLatin1StringView(named.first));
        button->setAccessibleDescription(themeLabel->text());
        row->addWidget(button);
        const auto show = [this, button, theme = theme] { button->setChecked(m_settings.theme() == theme); };
        connect(button, &QRadioButton::toggled, this, [this, theme = theme](bool on) {
            if (on)
                m_settings.setTheme(theme);
        });
        connect(&m_settings, &Settings::themeChanged, button, show);
        show();
    }
    row->addStretch();
    form->addRow(themeLabel, themes);

    auto *scale = new QComboBox;
    scale->setObjectName(QStringLiteral("interfaceScale"));
    for (int percent = SMALLEST_SCALE; percent <= LARGEST_SCALE; percent += SCALE_STEP)
        scale->addItem(tr("%1 %").arg(percent), percent);
    setScaledMinimumWidth(*scale, 160);
    scale->setAccessibleDescription(tr("Text, icons and controls grow together, on top of the scale of the system"));
    const auto showScale = [this, scale] { scale->setCurrentIndex(scale->findData(m_settings.scale())); };
    // Not while the list is open under the pointer: the window grows as soon as it has closed.
    connect(scale, &QComboBox::activated, this, [this, scale](int at) { m_settings.setScale(scale->itemData(at).toInt()); },
            Qt::QueuedConnection);
    connect(&m_settings, &Settings::scaleChanged, scale, showScale);
    showScale();
    form->addRow(label(tr("&Interface scale"), scale), scale);

    auto *language = languageChoice();
    form->addRow(label(tr("&Language"), language), language);
    form->addRow(nullptr, m_languageShare);
    return page;
}

/** English and the languages that have a file (R-APP-027 C4), and how much of the chosen one is translated (S2). */
QWidget *SettingsDialog::languageChoice() {
    m_language = new QComboBox;
    m_language->setObjectName(QStringLiteral("language"));
    showsWordsFrom(*m_language, WordsFrom::data); // each language by its own name, which is not translated
    const auto languages = languagesIn(translationFolders(m_settings.memberFolder()));
    for (const auto &language : languages)
        m_language->addItem(language.name, language.code);
    setScaledMinimumWidth(*m_language, 220);
    // Stays enabled with English alone, so that the keyboard and a screen reader reach it and the tip says where more come from.
    m_language->setToolTip(tr("Translations are files in the folder translations beside HackCAD or in your profile folder"));
    m_language->setAccessibleDescription(m_language->toolTip());
    m_languageShare = explanation({});
    m_languageShare->setObjectName(QStringLiteral("languageShare"));
    const auto show = [this, languages] {
        const auto at = std::max(0, m_language->findData(m_settings.language()));
        m_language->setCurrentIndex(at);
        QStringList lines;
        if (languages[at].percent < 100)
            lines << tr("%1 is %2 % translated; the rest shows in English").arg(languages[at].name).arg(languages[at].percent);
        if (m_settings.language() != languageAtStart())
            lines << tr("Windows that are open now change when HackCAD starts again");
        m_languageShare->setText(lines.join(u'\n'));
        m_languageShare->setVisible(!lines.isEmpty());
    };
    connect(m_language, &QComboBox::activated, this, [this](int at) { m_settings.setLanguage(m_language->itemData(at).toString()); });
    connect(&m_settings, &Settings::languageChanged, m_language, [this, show] {
        useLanguage(m_settings.language(), translationFolders(m_settings.memberFolder())); // what opens from now on
        show();
    });
    show();
    return m_language;
}

/** The bits of the space and of the member, in a window of their own. */
QWidget *SettingsDialog::toolsPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 12);
    layout->addWidget(explanation(tr("The bits for machining: which ones are in the drawers, their sizes, and how fast they cut.")));
    auto *opening = new QPushButton(tr("Open the tool library"));
    opening->setObjectName(QStringLiteral("openToolLibrary"));
    opening->setAutoDefault(false);
    layout->addWidget(opening, 0, Qt::AlignLeft);
    connect(opening, &QPushButton::clicked, this, [this] {
        auto *bits = new BitLibrary(m_settings, this);
        auto *library = new ToolLibraryDialog(*bits, this);
        connect(library, &QDialog::finished, library, &QObject::deleteLater);
        connect(library, &QObject::destroyed, bits, &QObject::deleteLater);
        library->open();
    });
    return page;
}

/** The two ways to move the camera, each with a picture. */
QWidget *SettingsDialog::navigationPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 8);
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
        setScaledMargins(*pictures, 24, 0, 0, 8);
        setScaledSpacing(*pictures, 10);
        for (const bool orbit : {true, false}) {
            pictures->addWidget(new QLabel(orbit ? tr("Orbit") : tr("Pan")));
            pictures->addWidget(new MousePicture(orbit == shiftOrbits));
            addScaledSpace(*pictures, 16);
        }
        pictures->addStretch();
        layout->addLayout(pictures);
    };
    add(Navigation::SketchUp, tr("SketchUp style"), "navigationSketchUp", false);
    add(Navigation::Fusion, tr("Fusion style"), "navigationFusion", true);

    auto *title = new QLabel(tr("Mouse and trackpad"));
    auto bold = title->font();
    bold.setBold(true);
    title->setFont(bold);
    layout->addWidget(title);
    auto *table = new QWidget;
    table->setObjectName(QStringLiteral("scrollTable"));
    auto *rows = new QGridLayout(table);
    setScaledMargins(*rows, 24, 0, 0, 0);
    whenScaled(*rows, [rows] {
        rows->setHorizontalSpacing(scaled(24));
        rows->setVerticalSpacing(scaled(4));
    });
    rows->setColumnStretch(1, 1);
    const std::pair<QString, QString> gestures[] = {
        {tr("Left drag"), tr("Orbit")},
        {MAC_KEYS ? tr("Option + left drag") : tr("Alt + left drag"), tr("Pan")},
        {tr("Shift + left drag"), tr("Select with a box")},
        {tr("Scroll up and down"), tr("Zoom at the pointer")},
        {tr("Scroll sideways"), tr("Pan")},
        {MAC_KEYS ? tr("Option + scroll") : tr("Alt + scroll"), tr("Orbit")},
        {MAC_KEYS ? tr("Control + scroll") : tr("Ctrl + scroll"), tr("Pan")},
        {tr("Pinch"), tr("Zoom at the pointer")},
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

    // Whether a chosen step comes to the middle of the 3D view (R-VIEW-018 C3)
    auto *step = new QWidget;
    nameScreenPart(*step, QLatin1StringView("DLG-SHELL-03.E7"), tr("Bring a chosen step into view"));
    auto *stepLayout = new QVBoxLayout(step);
    setScaledMargins(*stepLayout, 0, 8, 0, 0);
    setScaledSpacing(*stepLayout, 4);
    auto *bring = new QCheckBox(tr("Bring a chosen step into view"));
    bring->setObjectName(QStringLiteral("bringStepIntoView"));
    auto *line = new QLabel(tr("When you choose a step, the view moves to it without zooming in. Shift+F does it any time."));
    line->setObjectName(QStringLiteral("bringStepIntoViewLine"));
    line->setWordWrap(true);
    line->setForegroundRole(QPalette::PlaceholderText);
    bring->setAccessibleDescription(line->text());
    stepLayout->addWidget(bring);
    stepLayout->addWidget(line);
    layout->addWidget(step);
    const auto show = [this, bring] { bring->setChecked(m_settings.bringsStepIntoView()); };
    show();
    connect(bring, &QCheckBox::toggled, &m_settings, &Settings::setBringsStepIntoView);
    connect(&m_settings, &Settings::stepIntoViewChanged, bring, show);
    return page;
}

/** How much the app explains. */
QWidget *SettingsDialog::learningPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    auto *guided = addSwitch(*layout, tr("Guided mode"), "guidedMode",
                             tr("HackCAD says what to do next. The model is the same with and without it"));
    const auto show = [this, guided] { guided->setChecked(m_settings.isGuided()); };
    connect(guided, &QCheckBox::toggled, &m_settings, &Settings::setGuided);
    connect(&m_settings, &Settings::guidedChanged, guided, show);
    show();

    // Brings back the hints that go away once the member has shown they know, such as the line under the fields at the pointer
    // while a shape is drawn (R-SKT-053 C2, C3).
    auto *reset = new QPushButton(tr("Reset hints"));
    reset->setObjectName(QStringLiteral("resetHints"));
    reset->setAccessibleName(reset->text());
    auto *about = explanation(tr("Shows the hints for newcomers again, as on the first day"));
    reset->setAccessibleDescription(about->text());
    auto *done = new QLabel(tr("The hints are back"));
    done->setObjectName(QStringLiteral("hintsReset"));
    done->hide();
    auto *row = new QHBoxLayout;
    row->addWidget(reset);
    row->addWidget(done);
    row->addStretch();
    setScaledMargins(*row, 0, 8, 0, 0); // follows the scale, where a spacing would keep the first one
    layout->addLayout(row);
    layout->addWidget(about);
    connect(reset, &QPushButton::clicked, this, [this, done] {
        m_settings.resetHints();
        done->show(); // something to see, also when no hint had gone yet
    });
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
    field->setAccessibleName(QString(title).remove(QLatin1Char('&'))); // the label is outside the row, so a reader would not find it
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
    whenScaled(*problem, [problem] { problem->setMargin(scaled(6)); });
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
    form->addRow(approvalChoice());
    m_profile = addFolder(*form, tr("&Member profile folder"), "profileFolder",
                          [](const Settings &settings) { return settings.profile().folder(); }, &Settings::setProfileFolder);
    connect(&m_settings, &Settings::spaceFolderChanged, this, &SettingsDialog::showFolder);
    return page;
}

/** Whether new things for the space library wait for its admin (R-LIB-008 C8). */
QWidget *SettingsDialog::approvalChoice() {
    auto *part = new QWidget;
    nameScreenPart(*part, QLatin1StringView("DLG-SHELL-03.E8"), tr("Ask for approval"));
    auto *layout = new QVBoxLayout(part);
    setScaledMargins(*layout, 0, 0, 0, 8);
    setScaledSpacing(*layout, 4);
    m_ask = addSwitch(*layout, tr("Ask for approval"), "askForApproval",
                      tr("New parts, templates and samples wait until an admin approves them. This applies to everyone who uses this "
                         "space folder."));
    m_askRefusal = new QLabel;
    m_askRefusal->setObjectName(QStringLiteral("approvalRefusal"));
    m_askRefusal->setTextFormat(Qt::PlainText);
    m_askRefusal->setWordWrap(true);
    layout->addWidget(m_askRefusal);
    connect(m_ask, &QCheckBox::toggled, &m_types.approval(), &SpaceApproval::set);
    return part;
}

/** Shows the setting as the space folder has it, and why it cannot be changed. */
void SettingsDialog::showApproval() {
    const auto &approval = m_types.approval();
    const auto state = approval.state();
    {
        const QSignalBlocker quiet(m_ask);
        m_ask->setChecked(approval.asks());
    }
    m_ask->setEnabled(state == SpaceApproval::State::Admin);
    m_ask->setToolTip(state == SpaceApproval::State::None       ? tr("Choose a space folder first")
                      : state == SpaceApproval::State::Reading  ? tr("The space folder has not answered yet")
                      : state == SpaceApproval::State::Offline  ? tr("The space folder can't be reached")
                      : state == SpaceApproval::State::NotAdmin ? tr("Only an admin of the space library can change this")
                                                                : QString());
    m_askRefusal->setText(approval.refusal());
    m_askRefusal->setVisible(!approval.refusal().isEmpty());
    if (std::exchange(m_askWanted, m_askWanted && !m_ask->isEnabled()) && m_ask->isEnabled() && focusWidget() == m_space.field)
        m_ask->setFocus(Qt::OtherFocusReason);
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

/** Whether HackCAD may ask for a newer version, and what it found (R-APP-020 C3, C5). */
QWidget *SettingsDialog::networkPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 4);
    auto *check = addSwitch(*layout, tr("Check for updates"), "checkUpdates",
                            tr("When HackCAD starts, it asks GitHub for the newest version. It sends only its own version and "
                               "the kind of system"));
    const auto show = [this, check] { check->setChecked(m_settings.checksUpdates()); };
    show();
    connect(check, &QCheckBox::toggled, &m_settings, &Settings::setChecksUpdates);
    connect(&m_settings, &Settings::updateCheckChanged, check, show);
    auto *nothing = new QLabel(tr("HackCAD sends nothing unless you ask it to"));
    nothing->setObjectName(QStringLiteral("sendsNothing"));
    nothing->setWordWrap(true);
    addScaledSpace(*layout, 8);
    layout->addWidget(nothing);

    // What the check found at the start. The page opens only when the member clicks, in the system's browser.
    auto *newer = new QLabel;
    newer->setObjectName(QStringLiteral("newerVersion"));
    auto *open = new QPushButton(tr("Open the release page"));
    open->setObjectName(QStringLiteral("openReleasePage"));
    auto *row = new QHBoxLayout;
    row->addWidget(newer);
    row->addWidget(open);
    row->addStretch();
    layout->addLayout(row);
    const auto found = [this, newer, open] {
        const bool any = !m_settings.newerVersion().isEmpty();
        newer->setText(tr("HackCAD %1 is out").arg(m_settings.newerVersion()));
        newer->setVisible(any);
        open->setVisible(any && m_settings.newerVersionPage().scheme() == QLatin1StringView("https"));
    };
    found();
    connect(&m_settings, &Settings::newerVersionChanged, newer, found);
    connect(open, &QPushButton::clicked, this, [this] {
        if (m_settings.newerVersionPage().scheme() == QLatin1StringView("https"))
            QDesktopServices::openUrl(m_settings.newerVersionPage());
    });
    return page;
}
