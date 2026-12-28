/**
 * @file
 * The tool Cut list: opens the panel below the view and keeps it in line with the project (SCR-WOOD-08, R-WOOD-016 to R-WOOD-018).
 */
#pragma once

#include "apart_reader.h"
#include "cut_list_panel.h"
#include "file_saving.h"
#include "sheet_pdf.h"
#include "workspace_mode.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>

#include <functional>
#include <optional>

/** The panel stays open while other tools change the parts, so that the lists follow; the tool ends as soon as it opened it. */
class CutListMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** What leaves the window, so that tests can stand in for it. */
    struct Work {
        FileSaving::AskFile askFile;
        std::function<bool(QWidget &over, const QList<PaperPage> &pages, const QString &title)> print;
    };
    /** The dialogs of the system. */
    static Work systemWork();

    /** Joins the list of the host, and makes the tool "cut_list" work. */
    explicit CutListMode(const ModeHost &host);
    ~CutListMode() override;

    CutListPanel &panel() const { return *m_panel; }
    bool isShown() const;
    void setWork(Work work) { m_work = std::move(work); }
    /** Whether an answer of the core is awaited. */
    bool isReading() const;

    std::optional<QString> hint() const override;
    void projectStarted() override { close(); }
    void workspaceLeft() override { close(); }

private:
    void open();
    void close();
    void read();
    void readLayout();
    void showLayoutState();
    void takeList(const QJsonObject &list);
    void takeLayout(const QJsonObject &layout);
    void change(const QString &setting, const QJsonValue &value);
    void selectBodies(const QStringList &bodies);
    void markSelected();
    void saveTable();
    void takeTable(const QJsonObject &table);
    void print();
    bool isOnLetter() const;

    const ModeHost m_host;
    QPointer<CutListPanel> m_panel;
    Work m_work = systemWork();
    QTimer m_soon;        ///< Several changes in a row are read once.
    QString m_key;        ///< Of the parts as they are, to see whether the layout is out of date.
    bool m_isSelecting = false, m_layoutWaits = false; ///< A layout is asked for as soon as the core can.
    ApartReader m_list, m_order, m_layout, m_table; ///< Last, as they deliver to what is above.
};
