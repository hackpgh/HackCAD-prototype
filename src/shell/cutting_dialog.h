/**
 * @file
 * The options of a cutting file, DLG-EXPORT-02 (R-XCH-010 to R-XCH-013): a flat face or a sketch as a DXF or SVG file for a laser or
 * a cutter.
 */
#pragma once

#include "cutting_job.h"

#include <QDialog>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QSize>
#include <QString>

#include <functional>
#include <memory>

class ChoiceButton;
class CuttingPreview;
class Project;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QPushButton;
class QVBoxLayout;
class QWidget;
class Settings;
class SteadyScrollArea;

/**
 * Shows the contours of a face or a sketch as they would be cut, before the file is written (R-XCH-012): how many are closed (E7),
 * the gaps in red with Join (S1 to S3), and, when open lines are left, a box to tick before Export (S4). The format (E1), the DXF
 * version (E2), the profile with its layers (E3) and the kerf (E6) are chosen beside the preview (E4), and each contour has its
 * operation (E5). The choices are remembered for the project, and the profile for the next project (R-XCH-013 C5).
 */
class CuttingDialog : public QDialog {
    Q_OBJECT
public:
    /** What is cut: `cutting_source` of hc_schema.json, and what the member knows it by. */
    struct Source {
        QByteArray request; ///< `{"sketch":id}` or `{"body":id,"face":n}`.
        QString key;        ///< Under which its operations are remembered, such as `sketch-1`.
        QString name;       ///< For the name of the file, such as `Sketch 1`.
        QString format;     ///< `dxf` or `svg` when the member chose one already; else empty.
    };
    /** What the dialog has others do; tests put their own here. */
    struct Work {
        /** The file to write, suggested as it is; empty is Cancel. */
        std::function<QString(QWidget &over, const QString &suggested, const QString &format)> askFile;
        /** A question with "Close it" and "Leave it": true for Close it (S3). */
        std::function<bool(QWidget &over, const QString &question)> ask;
    };
    /** The file dialog and a message box of the system. */
    static Work systemWork();

    /** @param project of the face or sketch; it must live longer, as the settings */
    CuttingDialog(Project &project, Settings &settings, Source source, Work work = systemWork(), QWidget *parent = nullptr);
    ~CuttingDialog() override;

    /** The last check, for tests. */
    const CutReport &report() const { return m_report; }
    /** The file that was written; empty until one is. */
    const QString &written() const { return m_written; }

private:
    /** A row of E5. */
    struct Row {
        QFrame *frame;
        QLabel *sample;
        QComboBox *operation;
    };

    QWidget *makePreview();
    QWidget *makeForm();
    QWidget *makeList();
    void addChoices(QWidget &part, QList<ChoiceButton *> &buttons, const QStringList &ids, const QStringList &words, const QString &now);
    QSize wantedSize() const;

    void restore();
    const CutProfile *profile() const;
    CutOptions options() const;
    void check();
    void showRows();
    void showCount();
    void showNotes();
    void choose(const QString &key);
    void join();
    void exportFile();
    void remember(const QString &folder);
    QString suggestedPath() const;

    Project &m_project;
    Settings &m_settings;
    const Source m_source;
    const Work m_work;
    std::shared_ptr<hc_cutting> m_taken;
    QString m_problem; ///< Why the face or sketch cannot be cut (S6), or why the file was not written.
    CutProfiles m_profiles;
    CutReport m_report;
    QHash<QString, QString> m_operations; ///< Chosen by the member, by key of contour.
    QString m_chosen;                     ///< The key of the contour whose row is chosen.
    QString m_written;

    QWidget *m_content = nullptr;
    SteadyScrollArea *m_scroll = nullptr;
    CuttingPreview *m_preview = nullptr;
    QLabel *m_tick = nullptr; ///< The green check mark of E7, when all are closed.
    QLabel *m_count = nullptr;
    QPushButton *m_join = nullptr;
    QList<ChoiceButton *> m_formats, m_versions;
    QWidget *m_versionPart = nullptr;
    QCheckBox *m_polylines = nullptr;
    QComboBox *m_profile = nullptr;
    QDoubleSpinBox *m_kerf = nullptr;
    QVBoxLayout *m_rows = nullptr;
    QHash<QString, Row> m_rowOf;
    QStringList m_shownKeys; ///< Of the rows that are there.
    QCheckBox *m_openAgreed = nullptr;
    QLabel *m_note = nullptr;
    QPushButton *m_export = nullptr;
};
