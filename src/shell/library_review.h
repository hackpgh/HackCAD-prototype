/**
 * @file
 * Review a request (DLG-LIB-04, R-LIB-008 C3 to C6): the admin of a space library looks at the parts sent to it, tries their
 * sizes, sees what a new version changes, and approves one or returns it with a reason.
 */
#pragma once

#include "latest_job.h"
#include "library_parts.h"

#include <QDialog>
#include <QImage>
#include <QJsonObject>

#include <memory>

class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTreeWidget;
class LibrarySuggestions;
class SteadyScrollArea;

/**
 * The requests on the left (E1), the chosen part with its picture and the settings of a size (E2), what it changes against the
 * part on the shelf (E3), and Approve or Return with reason (E4). A part that does not build here is marked and Approve is off
 * (S2); with no request it says "Nothing to review" (S1). The space's "Ask for approval" is switched here too (R-LIB-008 C6). Under
 * them the owner of parts finds the suggestions to them (E5); a member who is not the admin sees only those.
 * It changes nothing itself: it asks, and is shown the library again when it was read.
 */
class LibraryReview : public QDialog {
    Q_OBJECT
public:
    explicit LibraryReview(QWidget *parent = nullptr);

    /** Shows the requests of a reading, keeping the chosen one when it is still there. */
    void showRequests(std::shared_ptr<const LibraryParts> parts);
    /** Says why a change was refused, until the next one (empty: nothing to say). */
    void showRefusal(const QString &reason);
    /** Whether the picture is still being drawn. */
    bool isDrawing() const { return m_drawing.isRunning(); }

signals:
    /** A change of the space library: `space_library_change` in the schema without the folder. */
    void changeWanted(const QJsonObject &change);

private:
    struct Wanted {
        std::shared_ptr<const LibraryParts> parts;
        QString id, size;
        QSize pixels;
    };

    void showRequest();
    void showSize();
    const LibraryParts::Request *chosen() const;
    QSize wantedSize() const;

    std::shared_ptr<const LibraryParts> m_parts, m_requestParts;
    QListWidget *m_list;
    QLabel *m_empty, *m_name, *m_picture, *m_fault, *m_refusal;
    QComboBox *m_sizes;
    QFormLayout *m_settings;
    QTreeWidget *m_changes;
    QLineEdit *m_reason;
    QPushButton *m_return, *m_approve;
    QCheckBox *m_ask;
    QWidget *m_part, *m_requests, *m_content;
    SteadyScrollArea *m_scroll = nullptr;
    LibrarySuggestions *m_suggestions;
    LatestJob<Wanted, QImage> m_drawing;
};
