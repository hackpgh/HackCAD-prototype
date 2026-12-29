/**
 * @file
 * The tool library: the bits of the space, those that HackCAD knows, and the bits of the open job (SCR-CAM-06, R-CAM-005).
 */
#pragma once

#include "bit_library.h"
#include "cam_job.h"

#include <QDialog>
#include <QJsonObject>
#include <QList>
#include <QString>

class BitEditor;
class QComboBox;
class QLabel;
class QLayout;
class QPushButton;
class QTableWidget;
class SteadyScrollArea;

/**
 * What the space or the member has comes first with its drawer, the starter set below it. A chosen bit is shown beside the lists, where it is
 * changed or added. A change is written beside the window and its outcome shown here. It changes nothing in the project: it only says which
 * bit is to be used, and that the tools of the job are to be numbered again.
 */
class ToolLibraryDialog : public QDialog {
    Q_OBJECT
public:
    /** The library must live longer. It is read again now. */
    explicit ToolLibraryDialog(BitLibrary &bits, QWidget *parent = nullptr);

    /** Offers to use the chosen bit for a cut; without this the dialog only shows and changes the library. */
    void offerUse();
    /** Shows the tools of a job and what is wrong with their numbers (E4). */
    void showTools(const QList<CamTool> &tools, const QString &gap);
    /** Opens a new bit with what is known of it (I2). */
    void addBit(const QJsonObject &bit);
    /** Chooses a bit of the lists; false when it is in none. */
    bool choose(const QString &id);

signals:
    /** This bit is to be used for the cut. */
    void used(const QJsonObject &bit);
    void renumberWanted();

private:
    QWidget *makeLists();
    QWidget *makeEditor();
    QLayout *makeFooter();
    QTableWidget *makeTable(QLatin1StringView clause, const QString &name);
    void showLibrary();
    void showSizes();
    void showTables();
    void showChosen(const QTableWidget *table);
    void showBit(const QJsonObject &bit);
    void showButtons();
    void save();
    void say(const QString &problem);

    BitLibrary &m_bits;
    QJsonObject m_shown;     ///< The bit in the editor as the library has it; without an ID for a new one.
    QString m_savedName;     ///< Of the new bit that was just saved, to choose it once it was read.
    bool m_isUsing = false;
    bool m_isChanging = false; ///< A change of the library is being written.
    QComboBox *m_type, *m_size, *m_keep;
    QTableWidget *m_owned, *m_rest;
    QLabel *m_state, *m_heading, *m_origin, *m_problem, *m_tools, *m_gap;
    BitEditor *m_editor;
    QPushButton *m_save, *m_remove, *m_use;
    QWidget *m_job;
    SteadyScrollArea *m_scroll;
};
