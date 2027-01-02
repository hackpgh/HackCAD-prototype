/**
 * @file
 * The parts that the panels of the model tools share: Extrude (SCR-MODEL-05) and Revolve, Sweep and Loft (SCR-MODEL-13).
 */
#pragma once

#include "translations.h"

#include <QLatin1StringView>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <utility>

class QButtonGroup;
class QComboBox;
class QEvent;
class QFormLayout;
class QLabel;
class QJsonValue;
class QListWidget;
class QMenu;
class QObject;
class QPushButton;
class QSize;
class QToolButton;
class QVBoxLayout;
class QWidget;

namespace operation_panel {

/** The layout of a panel: no margins, its parts 8 points apart. */
QVBoxLayout *panelLayout(QWidget &panel);

/** The form of the fields: no margins, the fields as wide as the panel, the names on the left. */
QFormLayout *formOf(QWidget &fields);

/** A list of sentences in a panel: long ones take two lines instead of a scroll bar. */
QListWidget *rowList(const QString &name, const QString &spoken);

/** Makes a list as high as its rows as they are laid out, up to six of them. */
void fitRows(QListWidget &list);

/** Adds a choice among words with its label in front; each entry has its words and its data, and `name` is the object name. */
QComboBox *addChoice(QFormLayout &form, const QString &name, const QString &words, const QString &tip, const QList<std::pair<QString, QVariant>> &entries);

/** The name of a group of fields, in bold. */
QLabel *headingOf(const QString &text);

/** A label with several lines that is hidden while it is empty; showIn() fills it. */
QLabel *hiddenNote(const QString &name, WordsFrom words = WordsFrom::data);
/** Shows a text in such a label, or hides it for an empty one. */
void showIn(QLabel &label, const QString &text);

/** Makes a button with this text that opens a menu, with an arrow behind the text that leaves it room. */
void opensMenu(QToolButton &button, const QString &text, QMenu &menu);

/** Takes the mark from all buttons of a group, which an exclusive one does not allow. */
void clearChoice(QButtonGroup &group);

/** A row of a field and what stands beside it. */
QWidget *rowOf(QWidget *field, QWidget *beside = nullptr);

/** Lets a list be narrower than its longest choice, which then ends in "…", so that it never makes a panel wider than Properties. */
void mayBeNarrow(QComboBox &list);

/** A choice shown as a picture over its words, which stays down while it is chosen; `size` is that of the picture at 100 %. */
QToolButton *pictureChoice(const QString &words, const QString &picture, const QSize &size);

/** A small cross that takes away what a row picked; `words` are its tip and its spoken name. */
QToolButton *crossOf(const QString &words);

/** Adds a row named by its clause, with a name whose buddy is `field`; returns the row. */
QWidget *addNamedRow(QFormLayout &form, const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause);

/** The parts of a panel with the clauses that name them, which it names again when names are shown. */
using NamedParts = QList<std::pair<QWidget *, QLatin1StringView>>;

/** Adds a row as addNamedRow() does and keeps it in `parts`; returns the row. */
QWidget *addPart(NamedParts &parts, QFormLayout &form, const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause);

/** Fills the list of the operation (SCR-MODEL-05 E6, SCR-MODEL-13 E9): a new body, join, cut or intersect. */
void fillOperations(QComboBox &operation);

/** The fields of a panel in a scroll area that takes the rest of its height, so that they scroll when the window is low. */
void addScrolled(QVBoxLayout &layout, QWidget *fields);

/** Adds a form below the scrolled fields that always stays in sight, for why the step cannot be made and what helps. */
QFormLayout *addFoot(QVBoxLayout &layout);

/** OK and Cancel at the bottom of a panel, named `<prefix>Ok` and `<prefix>Cancel`. */
struct OkCancel {
    QWidget *row;
    QPushButton *ok;
    QPushButton *cancel;
};

/** Adds OK and Cancel to the bottom of a panel's layout, OK the default. */
OkCancel addOkCancel(QVBoxLayout &layout, QLatin1StringView prefix);

/** Shows `reason` in the problem row of a form, in the colour of what is wrong; an empty reason hides the row. */
void showProblem(QLabel &problem, const QWidget &panel, QFormLayout &form, const QString &reason);

/** Whether an event is Enter or Return pressed in a field, but not in a list that is open. */
bool isEnter(QObject *watched, QEvent *event);

/** The name of a file in a sentence: a long one has no space to break at and would make the panel wider, so its middle is left out. */
QString shortFileName(const QString &file);

/** The texts of a list in an answer of the core. */
QStringList textsIn(const QJsonValue &list);

} // namespace operation_panel
