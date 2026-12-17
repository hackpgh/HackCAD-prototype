/**
 * @file
 * The controls of a sketch around the 3D view: its toolbar and its banner.
 */
#pragma once

#include "search_index.h"

#include <QFrame>
#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

class QAction;
class QMenu;
class QPushButton;
class ToolStrip;

/**
 * The toolbar of a sketch, SCR-SKETCH-01.E1 and E2, which is in the place of the Model toolbar while a sketch is open. Tools
 * that are not built yet say so.
 */
class SketchBar : public QWidget {
    Q_OBJECT
public:
    explicit SketchBar(QWidget *parent = nullptr);

    /** Shows which tool is on, or none, and whether something is selected that can become construction. */
    void showTool(const QString &tool, bool isSelected);
    /** Offers these rules in the menu Constrain, by their IDs; the others say what to select for them (R-SKT-019 C6). */
    void showFitting(const QStringList &rules);

    /** The tools and the rules for the command search; they can be used while a sketch is open. */
    QList<SearchEntry> searchEntries(bool isOpen) const;
    /** Does what one of these entries stands for. */
    void use(const QString &entry);

signals:
    /** A tool was chosen, by its ID such as `line`; the same one again means that it ends. */
    void toolWanted(const QString &tool);
    /** "Construction" was chosen. */
    void constructionWanted();
    /** A rule was chosen, by its ID such as `parallel`. */
    void ruleWanted(const QString &rule);
    /** The menu Constrain opens, and needs to know what fits. */
    void menuOpens();
    /** The button "Finish sketch". */
    void finishWanted();

protected:
    void changeEvent(QEvent *event) override;

private:
    void makeRules(QAction &constrain);
    void makeProjectMenu(QAction &project);
    void useFont();

    ToolStrip *m_strip;
    QList<QAction *> m_tools; ///< Those that can be on.
    QAction *m_construction = nullptr;
    QMenu *m_rules = nullptr;
    QPushButton *m_finish;
};

/** Says that a sketch lost its face, SCR-SKETCH-01.S7. */
class LostFaceBanner : public QFrame {
    Q_OBJECT
public:
    explicit LostFaceBanner(QWidget *parent = nullptr);

signals:
    /** The button "Pick a new face". */
    void pickWanted();
};
