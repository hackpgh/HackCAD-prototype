#include "machined_panel.h"

#include "finish_choice.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QEvent>
#include <QFormLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;
using namespace operation_panel;

MachinedPanel::MachinedPanel(QWidget *parent)
    : ToolPanel(parent), m_finish(new FinishChoice("machined"_L1)), m_list(new QTreeWidget), m_remove(new QPushButton(tr("Remove mark"))),
      m_none(new QLabel(tr("No face is marked yet · Click the faces in the model that a machine will cut to size"))), m_problem(new QLabel) {
    auto *layout = panelLayout(*this);
    auto *parts = new QWidget; // a window too short for all of it scrolls this part, the buttons stay
    auto *held = new QVBoxLayout(parts);
    setScaledMargins(*held, 0);
    setScaledSpacing(*held, 8);
    held->addWidget(headingOf(tr("Finish")));
    m_finish->setAccessibleName(tr("Finish"));
    held->addWidget(m_finish);
    connect(m_finish, &FinishChoice::changed, this, &MachinedPanel::edited);
    connect(m_finish, &FinishChoice::entered, this, &MachinedPanel::accepted);

    held->addWidget(headingOf(tr("Faces")));
    m_none->setObjectName(u"machinedNone"_s);
    m_none->setWordWrap(true);
    held->addWidget(m_none);
    m_list->setObjectName(u"machinedFaces"_s);
    m_list->setAccessibleName(tr("Machined faces"));
    showsWordsFrom(*m_list, WordsFrom::core); // the names of faces
    m_list->setColumnCount(2);
    m_list->setHeaderHidden(true);
    m_list->setRootIsDecorated(false);
    m_list->header()->setStretchLastSection(false);
    m_list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_list->setMinimumHeight(fontMetrics().height() * 2);
    m_list->setMouseTracking(true);
    m_list->installEventFilter(this);
    m_list->viewport()->installEventFilter(this);
    held->addWidget(m_list, 1);
    connect(m_list, &QTreeWidget::itemEntered, this, [this](QTreeWidgetItem *row) { emit rowShown(m_list->indexOfTopLevelItem(row)); });
    connect(m_list, &QTreeWidget::currentItemChanged, this, [this] {
        m_remove->setEnabled(current() >= 0);
        if (m_list->hasFocus())
            emit rowShown(current());
    });
    connect(m_list, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *row) { emit rowPicked(m_list->indexOfTopLevelItem(row)); });
    m_remove->setObjectName(u"machinedRemove"_s);
    m_remove->setAutoDefault(false);
    m_remove->setToolTip(tr("Takes the mark off the chosen face; the face itself stays"));
    held->addWidget(m_remove, 0, Qt::AlignLeft);
    connect(m_remove, &QPushButton::clicked, this, &MachinedPanel::remove);

    addScrolled(*layout, parts);

    m_form = addFoot(*layout);
    m_problem->setObjectName(u"machinedProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_form->addRow(m_problem);
    const auto buttons = addOkCancel(*layout, "machined"_L1);
    connect(buttons.ok, &QPushButton::clicked, this, &MachinedPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &MachinedPanel::cancelled);
    attachStatus(*this, *m_form, *m_problem, nullptr, *buttons.ok);
    refuse({});
    showFaces({});
}

int MachinedPanel::current() const { return m_list->currentItem() ? m_list->indexOfTopLevelItem(m_list->currentItem()) : -1; }

void MachinedPanel::remove() {
    if (const int row = current(); row >= 0)
        emit removeWanted(row);
}

void MachinedPanel::showFaces(const QList<MachinedFace> &faces) {
    const auto wasOn = current() >= 0 ? m_faces.at(current()).id : QString();
    m_faces = faces;
    const QSignalBlocker quiet(m_list);
    m_list->clear();
    for (const auto &face : faces) {
        auto *row = new QTreeWidgetItem(m_list, {face.name, u"√ "_s + finishText(face.finish)});
        row->setForeground(1, face.body.isEmpty() ? checkColour(palette()) : rightColour(palette()));
        if (face.body.isEmpty())
            row->setForeground(0, checkColour(palette()));
        if (face.isPicked) { // its finish is not kept before OK
            auto font = row->font(1);
            font.setItalic(true);
            row->setFont(1, font);
        }
        const auto tip = face.note.isEmpty() ? face.name : face.note;
        row->setToolTip(0, tip);
        row->setToolTip(1, tip);
        row->setData(0, Qt::AccessibleTextRole, face.note.isEmpty() ? tr("%1, finish %2").arg(face.name, finishText(face.finish)) : face.note);
        if (!wasOn.isEmpty() && face.id == wasOn)
            m_list->setCurrentItem(row);
    }
    m_none->setVisible(faces.isEmpty());
    m_list->setVisible(!faces.isEmpty());
    m_remove->setVisible(!faces.isEmpty());
    m_remove->setEnabled(current() >= 0);
}

void MachinedPanel::nameParts(bool named) {
    const auto name = [named](QWidget *part, QLatin1StringView clause, const QString &plain) { part->setObjectName(named ? QString(clause) : plain); };
    name(m_finish, "SCR-MACH-04.E1"_L1, u"machinedFinish"_s);
    name(m_list, "SCR-MACH-04.E2"_L1, u"machinedFaces"_s);
}

bool MachinedPanel::eventFilter(QObject *object, QEvent *event) {
    if (object == m_list->viewport() && event->type() == QEvent::Leave)
        emit rowShown(m_list->hasFocus() ? current() : -1);
    if (object == m_list && event->type() == QEvent::FocusOut)
        emit rowShown(-1);
    if (object == m_list && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        if (key == Qt::Key_Delete || key == Qt::Key_Backspace) {
            remove();
            return true;
        }
        if (key == Qt::Key_Space && current() >= 0) {
            emit rowPicked(current());
            return true;
        }
    }
    return ToolPanel::eventFilter(object, event);
}
