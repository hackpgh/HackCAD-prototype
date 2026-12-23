/**
 * @file
 * Move a reference, DLG-EXPORT-05 (R-XCH-008 C5).
 */
#pragma once

#include <QDialog>
#include <QString>

#include <array>

class LengthField;
class Project;
class QLabel;
struct ImportedBody;

/**
 * Asks where the zero point of a reference lies in the project, as three lengths, and puts it there as one step of undo. It does not
 * turn the reference, and keeps the turn that a STEP file gives it.
 */
class MoveReferenceDialog : public QDialog {
    Q_OBJECT
public:
    /** @param body what is moved; the project must live longer than the dialog */
    MoveReferenceDialog(Project &project, const ImportedBody &body, QWidget *parent = nullptr);

    void accept() override;

private:
    void refuse(const QString &reason);

    Project &m_project;
    const QString m_id;
    const QString m_command; ///< `move_reference`, or `edit_part` for a library part.
    const std::array<double, 12> m_at;
    std::array<LengthField *, 3> m_fields{};
    QLabel *m_problem;
};
