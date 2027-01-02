#include "operation_panel_parts.h"

#include "interface_scale.h"
#include "pictures.h"
#include "screen_part.h"
#include "theme.h"

#include <QButtonGroup>
#include <QAbstractItemView>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonValue>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPalette>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace operation_panel {

using Qt::StringLiterals::operator""_s;

namespace {
/** The words of this file, in the context OperationPanel for the translators' tools as well. */
class PanelWords {
    Q_DECLARE_TR_FUNCTIONS(OperationPanel)
};
/** A form whose rows over the whole width are as high as their text needs. Qt keeps the heights that it worked out for another width. */
class WideRowForm : public QFormLayout {
public:
    using QFormLayout::QFormLayout;

    void setGeometry(const QRect &rect) override {
        if (hasHeightForWidth()) {
            heightForWidth(rect.width() + 1); // it works them out again only for a width that is not the last one
            heightForWidth(rect.width());
        }
        QFormLayout::setGeometry(rect);
    }
};

} // namespace

QVBoxLayout *panelLayout(QWidget &panel) {
    auto *layout = new QVBoxLayout(&panel);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 8);
    return layout;
}

QFormLayout *formOf(QWidget &fields) {
    auto *form = new WideRowForm(&fields);
    form->setContentsMargins(0, 0, 0, 0);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return form;
}

namespace {

/** Its rows are higher in larger letters and when it is narrower, and so is the list. */
class RowList : public QListWidget {
protected:
    void changeEvent(QEvent *event) override {
        QListWidget::changeEvent(event);
        if (event->type() == QEvent::FontChange)
            fitRows(*this);
    }
    void resizeEvent(QResizeEvent *event) override {
        QListWidget::resizeEvent(event);
        if (event->size().width() != event->oldSize().width())
            fitRows(*this);
    }
};

} // namespace

QListWidget *rowList(const QString &name, const QString &spoken) {
    auto *made = new RowList;
    made->setObjectName(name);
    made->setAccessibleName(spoken);
    made->setWordWrap(true);
    made->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    return made;
}

void fitRows(QListWidget &list) {
    constexpr int MOST = 6;
    const int rows = std::min(list.count(), MOST);
    if (rows == 0)
        return;
    list.doItemsLayout();
    list.setFixedHeight(2 * list.frameWidth() + list.visualItemRect(list.item(rows - 1)).bottom() - list.visualItemRect(list.item(0)).top() + 1);
}

QComboBox *addChoice(QFormLayout &form, const QString &name, const QString &words, const QString &tip, const QList<std::pair<QString, QVariant>> &entries) {
    auto *made = new QComboBox;
    made->setObjectName(name);
    made->setToolTip(tip);
    for (const auto &[text, data] : entries)
        made->addItem(text, data);
    auto *label = new QLabel(words);
    label->setBuddy(made);
    form.addRow(label, made);
    return made;
}

void clearChoice(QButtonGroup &group) {
    group.setExclusive(false);
    for (auto *button : group.buttons())
        button->setChecked(false);
    group.setExclusive(true);
}

QLabel *headingOf(const QString &text) {
    auto *heading = new QLabel(text);
    heading->setWordWrap(true);
    auto font = heading->font();
    font.setBold(true);
    heading->setFont(font);
    return heading;
}

QLabel *hiddenNote(const QString &name, WordsFrom words) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    showsWordsFrom(*label, words);
    label->hide();
    return label;
}

void showIn(QLabel &label, const QString &text) {
    label.setText(text);
    label.setVisible(!text.isEmpty());
}

void opensMenu(QToolButton &button, const QString &text, QMenu &menu) {
    button.setText(text + u" ▾"_s);
    button.setAccessibleName(text);
    button.setToolButtonStyle(Qt::ToolButtonTextOnly);
    button.setPopupMode(QToolButton::InstantPopup);
    button.setFocusPolicy(Qt::StrongFocus);
    button.setMenu(&menu);
    whenScaled(button, [&button] { button.setStyleSheet(u"QToolButton::menu-indicator { image: none; }"_s); });
}

void mayBeNarrow(QComboBox &list) {
    list.setMinimumContentsLength(4);
    list.setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
}

QToolButton *pictureChoice(const QString &words, const QString &picture, const QSize &size) {
    auto *button = new QToolButton;
    button->setCheckable(true);
    button->setAutoRaise(true);
    button->setText(words);
    button->setAccessibleName(words);
    button->setIcon(pictureIcon(picture));
    whenScaled(*button, [button, size] { button->setIconSize(scaled(size)); });
    button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return button;
}

QWidget *rowOf(QWidget *field, QWidget *beside) {
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    layout->addWidget(field, 1);
    if (beside)
        layout->addWidget(beside, 0, Qt::AlignTop);
    return row;
}

QToolButton *crossOf(const QString &words) {
    auto *cross = new QToolButton;
    cross->setText(u"✕"_s);
    cross->setAutoRaise(true);
    cross->setToolTip(words);
    cross->setAccessibleName(words);
    return cross;
}

QWidget *addNamedRow(QFormLayout &form, const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
    nameScreenPart(*row, clause, label);
    auto *name = new QLabel(label);
    name->setBuddy(field);
    form.addRow(name, row);
    return row;
}

QWidget *addPart(NamedParts &parts, QFormLayout &form, const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
    parts.append({row, clause});
    return addNamedRow(form, label, field, row, clause);
}

void fillOperations(QComboBox &operation) {
    operation.addItem(PanelWords::tr("New body"), u"new_body"_s);
    operation.addItem(PanelWords::tr("Join"), u"join"_s);
    operation.addItem(PanelWords::tr("Cut"), u"cut"_s);
    operation.addItem(PanelWords::tr("Intersect"), u"intersect"_s);
    operation.setAccessibleName(PanelWords::tr("Operation"));
}

void addScrolled(QVBoxLayout &layout, QWidget *fields) {
    auto *scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *holder = new QWidget;
    auto *held = new QVBoxLayout(holder);
    held->setContentsMargins(0, 0, 0, 0);
    held->addWidget(fields);
    held->addStretch(1);
    scroll->setWidget(holder);
    layout.addWidget(scroll, 1);
}

QFormLayout *addFoot(QVBoxLayout &layout) {
    auto *foot = new QWidget;
    layout.addWidget(foot);
    return formOf(*foot);
}

OkCancel addOkCancel(QVBoxLayout &layout, QLatin1StringView prefix) {
    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    auto *cancel = new QPushButton(PanelWords::tr("Cancel"));
    auto *ok = new QPushButton(PanelWords::tr("OK"));
    ok->setDefault(true);
    row->addWidget(cancel);
    row->addWidget(ok);
    ok->setObjectName(prefix + u"Ok"_s);
    cancel->setObjectName(prefix + u"Cancel"_s);
    layout.addWidget(buttons);
    return {.row = buttons, .ok = ok, .cancel = cancel};
}

void showProblem(QLabel &problem, const QWidget &panel, QFormLayout &form, const QString &reason) {
    problem.setText(reason);
    QPalette palette = problem.palette();
    palette.setColor(QPalette::WindowText, wrongColour(panel.palette()));
    problem.setPalette(palette);
    form.setRowVisible(&problem, !reason.isEmpty());
}

bool isEnter(QObject *watched, QEvent *event) {
    if (event->type() != QEvent::KeyPress)
        return false;
    const auto key = static_cast<QKeyEvent *>(event)->key();
    const auto *box = qobject_cast<QComboBox *>(watched);
    return (key == Qt::Key_Return || key == Qt::Key_Enter) && !(box && box->view()->isVisible());
}

QString shortFileName(const QString &file) {
    constexpr qsizetype MOST = 28, END = 12; // characters; the end has the extension
    return file.size() <= MOST ? file : file.first(MOST - END - 1) + u'…' + file.last(END);
}

QStringList textsIn(const QJsonValue &list) {
    QStringList all;
    for (const auto &one : list.toArray())
        all << one.toString();
    return all;
}

} // namespace operation_panel
