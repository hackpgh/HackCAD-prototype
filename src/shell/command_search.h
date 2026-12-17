/**
 * @file
 * The command search.
 */
#pragma once

#include "project.h"
#include "project_types.h"
#include "search_index.h"
#include "settings.h"
#include "tool_register.h"

#include <QFrame>
#include <QLineEdit>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>
#include <utility>

class QListWidget;
class QListWidgetItem;

/**
 * The field in the window that opens the command search. Nothing is typed into it: the search has a field of its own. Given less
 * than its least width it is only a magnifying glass, which opens the search as the field does (#189).
 */
class SearchField : public QLineEdit {
    Q_OBJECT
public:
    /** A field that looks like one to type into. */
    explicit SearchField(QWidget *parent = nullptr);

    /** Says what can be searched and with which keys; with larger letters as much of it as fits, and at least `brief`. */
    void setWords(const QString &words, const QString &keys, const QString &brief);
    /** The least width of the field with words in it, which layouts take for its least width; narrower, it is an icon. */
    void setLeastWidth(int width);
    /** The width of the field as an icon, square. */
    int iconWidth() const { return sizeHint().height(); }
    /** Whether it is narrower than the field with words, and shows the icon. */
    bool isIcon() const { return width() < m_least; }

    QSize minimumSizeHint() const override;

signals:
    /** Somebody clicked the field or typed this text into it, which is empty for a click or Enter. */
    void searchWanted(const QString &text);

protected:
    bool event(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void showWords();

    QStringList m_words; // the longest first
    QString m_keys;
    int m_least = 0;
};

/**
 * Finds every tool of every project type, the shelves of the library and the settings, SCR-SHELL-03. It opens over the window and
 * closes when something was chosen, with Esc, or with a click beside it.
 */
class CommandSearch : public QFrame {
    Q_OBJECT
public:
    /** A search in a window; everything given must live longer. */
    CommandSearch(Project &project, const ProjectTypes &types, Settings &settings, ToolRegister &tools, QWidget *parent);

    /**
     * Opens the search over a field of the window, with a text that was typed already.
     * @param toolsAt the workspace that choosing a tool goes to; empty when it is shown already
     */
    void openOver(const QWidget &field, const QString &toolsAt, const QString &text = {});

    /** Finds more than the tools of the project, such as those of a sketch. It is asked whenever the search opens. */
    void setMore(std::function<QList<SearchEntry>()> more) { m_more = std::move(more); }

signals:
    /** Somebody chose a tool that is built. The search is closed. */
    void toolWanted(const QString &id);
    /** Somebody chose one of the entries of setMore() that can be used now. The search is closed. */
    void moreWanted(const QString &id);
    /** Somebody chose a setting, by the object name of its control. The search is closed. */
    void settingWanted(const QString &control);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QList<SearchEntry> allEntries() const;
    SearchEntry toolEntry(const QString &id) const;
    void showResults();
    void showRecent();
    void showAllTools();
    void addHeading(const QString &text);
    void addRow(const SearchEntry &entry);
    void finishRows(const QString &announcement);
    void step(int by);
    void choose(QListWidgetItem *item);
    void announce();

    Project &m_project;
    const ProjectTypes &m_types;
    Settings &m_settings;
    ToolRegister &m_tools;
    QLineEdit *m_field;
    QListWidget *m_list;
    std::function<QList<SearchEntry>()> m_more;
    QList<SearchEntry> m_entries; ///< Everything there is, since the search opened.
    QString m_toolsAt, m_summary;
    int m_top = 0;
};
