/**
 * @file
 * The row of the workspace tabs, the project type and the command search (SCR-SHELL-02.E1 to E3), which fits the window (#189).
 */
#pragma once

#include <QHBoxLayout>

class SearchField;
class WorkspaceTabs;

/**
 * Puts the tabs and the type at the left and the search field in the middle of what is left, as a QHBoxLayout does while the
 * window has room for the whole names and the field. In a narrower window the field becomes its icon beside the type, and then the
 * tabs shorten their names, so that the row never makes the window wider than the smallest screen: its least width is that of the
 * shortened tabs, the type and the icon.
 */
class TopRow : public QHBoxLayout {
public:
    /** Lays out the three in `parent`; they must live as long as it. */
    TopRow(WorkspaceTabs &tabs, QWidget &type, SearchField &search, QWidget *parent);

    QSize minimumSize() const override;
    void setGeometry(const QRect &rect) override;

private:
    WorkspaceTabs &m_tabs;
    QWidget &m_type;
    SearchField &m_search;
};
