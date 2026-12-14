#include "settings_dialog.h"

#include "screen_part.h"

#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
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

} // namespace

SettingsDialog::SettingsDialog(Settings &settings, ProjectTypes &types, QWidget *parent)
    : QDialog(parent), m_settings(settings), m_types(types), m_list(new QListWidget), m_pages(new QStackedWidget) {
    setObjectName(QStringLiteral("DLG-SHELL-03"));
    setWindowTitle(tr("Settings"));
    m_list->setObjectName(QStringLiteral("settingsPages"));
    m_list->setAccessibleName(tr("Pages"));
    m_list->setFixedWidth(186);
    connect(m_list, &QListWidget::currentRowChanged, m_pages, &QStackedWidget::setCurrentIndex);
    addPage(QLatin1StringView("DLG-SHELL-03.E2"), tr("Navigation"), *navigationPage());
    addPage(QLatin1StringView("DLG-SHELL-03.E4"), tr("Files"), *filesPage());
    m_list->setCurrentRow(0);

    auto *scroll = new QScrollArea; // for large letters on a small screen
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setWidget(m_pages);
    scroll->setMinimumSize(446, 250);
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(16);
    layout->addWidget(m_list);
    layout->addWidget(scroll, 1);

    connect(&m_types, &ProjectTypes::changed, this, &SettingsDialog::showFolder);
    showFolder();
    m_types.reload(); // a file may have been corrected, or the drive is back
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
    return page;
}

/** Where the shared files are, and what is wrong with them. */
QWidget *SettingsDialog::filesPage() {
    auto *page = new QWidget;
    auto *form = new QFormLayout(page);
    form->setContentsMargins(0, 0, 0, 0);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    auto *row = new QWidget;
    auto *fields = new QHBoxLayout(row);
    fields->setContentsMargins(0, 0, 0, 0);
    m_folder = new QLineEdit;
    m_folder->setObjectName(QStringLiteral("spaceFolder"));
    m_folder->setPlaceholderText(tr("None"));
    auto *choose = new QPushButton(tr("Choose…"));
    choose->setObjectName(QStringLiteral("chooseSpaceFolder"));
    choose->setAutoDefault(false); // Enter in the field takes the path and nothing else
    fields->addWidget(m_folder, 1);
    fields->addWidget(choose);
    auto *label = new QLabel(tr("&Space folder"));
    label->setBuddy(m_folder);
    form->addRow(label, row);

    m_unreachable = new QLabel;
    m_unreachable->setObjectName(QStringLiteral("spaceFolderUnreachable"));
    QPalette amber;
    amber.setColor(QPalette::Window, QColor(0xffc107));
    amber.setColor(QPalette::WindowText, Qt::black);
    m_unreachable->setPalette(amber);
    m_unreachable->setAutoFillBackground(true);
    m_unreachable->setMargin(6);
    m_faulty = new QLabel;
    m_faulty->setObjectName(QStringLiteral("spaceFolderFaulty"));
    for (auto *text : {m_unreachable, m_faulty}) {
        text->setTextFormat(Qt::PlainText); // a file name may look like HTML
        text->setWordWrap(true);
        text->setTextInteractionFlags(Qt::TextSelectableByMouse);
        form->addRow(text);
    }
    connect(m_folder, &QLineEdit::editingFinished, this, [this] {
        m_settings.setSpaceFolder(QDir::fromNativeSeparators(m_folder->text().trimmed()));
    });
    connect(choose, &QPushButton::clicked, this, &SettingsDialog::chooseFolder);
    connect(&m_settings, &Settings::spaceFolderChanged, this, &SettingsDialog::showFolder);
    return page;
}

/** Asks for the shared folder. */
void SettingsDialog::chooseFolder() {
    const auto folder = QFileDialog::getExistingDirectory(this, tr("Space folder"), m_settings.spaceFolder());
    if (!folder.isEmpty())
        m_settings.setSpaceFolder(folder);
}

/** Shows the folder and how reading it went. */
void SettingsDialog::showFolder() {
    m_folder->setText(QDir::toNativeSeparators(m_settings.spaceFolder()));
    const auto &folder = m_types.unreachable();
    m_unreachable->setText(tr("Can't reach %1. Using the built-in project types").arg(QDir::toNativeSeparators(folder)));
    m_unreachable->setVisible(!folder.isEmpty());
    QStringList lines;
    for (const auto &[file, reason] : m_types.faulty())
        lines << tr("%1 is not used. %2").arg(file, reason);
    m_faulty->setText(lines.join(QLatin1Char('\n')));
    m_faulty->setVisible(!lines.isEmpty());
}
