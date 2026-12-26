/**
 * @file
 * The panel with the named values of a project, over the 3D view.
 */
#pragma once

#include "parameters.h"
#include "project.h"

#include <QFrame>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <optional>

class QBoxLayout;
class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QTabBar;
class QToolButton;
class ParametersEditor;
class ParametersTree;
class Selection;
class VariantPictures;
class VariantsPage;

/**
 * The panel "Parameters", SCR-PARAM-01: the values that count in the whole project, those of each part, and those that the
 * printer, the stocks and the library parts give, each under its own heading. Here they are added, changed, renamed, put in an order
 * and in groups, copied, pasted and deleted. ParametersTree shows them, ParametersEditor types in them.
 *
 * The panel is a child of the 3D view and keeps off the buttons at its right edge.
 */
class ParametersPanel : public QFrame {
    Q_OBJECT
public:
    /**
     * A hidden panel; open() shows it.
     * @param selection shows the place that is clicked when a value in use is deleted
     * @param view what the panel lies over; it deletes the panel
     * @param needsWindow whether the view is drawn by the graphics card, so that the panel needs a window of its own
     */
    ParametersPanel(Project &project, Selection &selection, QWidget &view, bool needsWindow);

    /** Shows the panel and puts the focus into the list. */
    void open();
    /** Chooses the row of a parameter in the open panel and brings it in sight. */
    void showParameter(const QString &parameter);
    /** Hides it, also what is being typed, which is there again when it opens; the focus goes to the view if the panel had it. */
    void close();
    /** The page of the Variants tab, SCR-PARAM-03. */
    VariantsPage &variants() const { return *m_variants; }
    /** The pictures of the variants, drawn while the Variants tab is open. */
    VariantPictures &pictures() const { return *m_pictures; }
    /** Goes to the tab Values (0) or Variants (1). */
    void showTab(int tab);

signals:
    /** Somebody goes to the stock that gives a value (E6). */
    void stockWanted(const QString &id);
    /** Somebody is done with it. */
    void doneWanted();

protected:
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    QWidget *makeTop();
    QWidget *makeBottom();
    void placeLater();
    void place();
    void showAll();
    void showEmpty();
    bool findPressed(QEvent &event);
    void fillMenu();
    void addPlaces(const ParameterShown *parameter, const QString &why);
    void addGroups(const QStringList &ids, const QString &why);
    QString whyNotBy(bool up) const;
    void moveBy(bool up);
    void move(const QString &parameter, const QString &part);
    void arrange(const QStringList &parameters, const QString &scope, const std::optional<QString> &group, const QString &before);
    void switchOver(const QString &parameter);
    void copySet();
    /** Adds a set: the one on the clipboard, or that of `source` as pasteParameters() takes it. */
    void paste(const QJsonObject &source = {});
    void remove();
    void say(const QString &text, bool wrong);
    bool showsVariants() const;
    void switchTab();

    Project &m_project;
    Selection &m_selection;
    ParametersTree *m_tree;
    ParametersEditor *m_editor;
    QLabel *m_empty, *m_message;
    QMenu *m_menu;
    QToolButton *m_more = nullptr;
    QBoxLayout *m_top = nullptr;
    QLineEdit *m_find = nullptr;
    QPushButton *m_add = nullptr, *m_paste = nullptr;
    QTabBar *m_tabs = nullptr;
    VariantPictures *m_pictures;
    VariantsPage *m_variants;
};
