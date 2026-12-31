/**
 * @file
 * The panel below the view with the cut list, the lumber order and the sheet layout (SCR-WOOD-08).
 */
#pragma once

#include <QStringList>
#include <QWidget>

class CutListPage;
class LumberOrderPage;
class Project;
class QCheckBox;
class QHBoxLayout;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTabBar;
class QVBoxLayout;
class SheetLayoutPage;

/** The three tabs, with Rough sizes, Save CSV and Print, which all of them share. It is closed until somebody opens it. */
class CutListPanel : public QWidget {
    Q_OBJECT
public:
    enum Tab { List, Order, Layout };

    explicit CutListPanel(Project &project, QWidget *parent = nullptr);

    CutListPage &list() const { return *m_list; }
    LumberOrderPage &order() const { return *m_order; }
    SheetLayoutPage &layoutPage() const { return *m_layout; }
    Tab tab() const;
    void openTab(Tab tab);
    /** Whether the sizes are shown with what is added for milling (E3). */
    bool wantsRough() const;
    /** Says something under the tabs, also to screen readers; empty for nothing. */
    void say(const QString &words);
    QString said() const;
    /** Names the parts that are not bought and not laid out because they stand nowhere in the assembly; the tab with the list says it itself. */
    void showNotPlaced(const QStringList &names);
    /** What it says of them; empty for nothing. */
    QString notPlaced() const;
    /** Save CSV waits while the file is made. */
    void setSaving(bool isSaving);

    QSize sizeHint() const override;

signals:
    void tabOpened(CutListPanel::Tab tab);
    void roughChanged();
    void saveWanted();
    void printWanted();
    void closeWanted();

protected:
    bool event(QEvent *event) override;

private:
    void showTab();
    void placeTools();

    QTabBar *m_tabs;
    QWidget *m_tools;
    QHBoxLayout *m_top = nullptr;
    QVBoxLayout *m_rows = nullptr;
    QCheckBox *m_rough;
    QPushButton *m_save, *m_print;
    QStackedWidget *m_pages;
    CutListPage *m_list;
    LumberOrderPage *m_order;
    SheetLayoutPage *m_layout;
    QLabel *m_said, *m_notPlaced;
};
