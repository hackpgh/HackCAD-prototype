/**
 * @file
 * Measure my display (DLG-ELEC-08, R-ELEC-038 C3 to C6): a display that is on no shelf, from seven readings to a part of the member.
 */
#pragma once

#include "display_picture.h"

#include <QDialog>
#include <QJsonObject>
#include <QString>

#include <array>
#include <optional>

class LibraryRail;
class MeasuredPart;
class Project;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedLayout;
class SteadyScrollArea;

/**
 * Asks for one reading after the other (E2) with a picture that shows where to put the calliper (E1). Enter or Next takes it, Back returns to
 * the one before, and what was read stays. A reading that cannot be is refused with the reason (S1, S2). Then one sentence says where the
 * picture is (E3), and Save puts the display into My library. The core works all of it out; the project is not changed here.
 */
class MeasureDisplayDialog : public QDialog {
    Q_OBJECT
public:
    /** Both must live longer. */
    MeasureDisplayDialog(Project &project, LibraryRail &rail, QWidget *parent = nullptr);

    /** The ID of the display in the library, once it is saved. */
    QString part() const { return m_id; }

private:
    /** One reading: a field while it is taken, and its value afterwards. */
    struct Row {
        QLabel *mark = nullptr, *word = nullptr, *value = nullptr;
        QLineEdit *line = nullptr;
        QStackedLayout *places = nullptr;
    };

    QWidget *makeReadings();
    QWidget *makeName();
    void next();
    void back();
    void showStep();
    void follow();
    QString faultWords(const QJsonObject &fault) const;
    QString offsetWords(double right, double up) const;
    DisplayPicture::Readings readings(int until) const;
    QJsonObject described(int until) const;
    void alignWords();
    QSize wantedSize() const;

    Project &m_project;
    MeasuredPart *m_part;
    std::array<Row, DisplayPicture::Count> m_rows;
    std::array<std::optional<double>, DisplayPicture::Count> m_lengths; ///< What was taken; a typed one counts from Next on.
    int m_step = 0;                                                    ///< The reading that is asked for; Count once all are there.
    DisplayPicture *m_picture;
    QLabel *m_count, *m_hint, *m_sentence, *m_refusal;
    QLineEdit *m_name;
    QPushButton *m_back, *m_next, *m_save;
    QWidget *m_content = nullptr;
    SteadyScrollArea *m_scroll = nullptr;
    QString m_file, m_id; ///< The part file, empty while something is missing or wrong, and the ID of its name.
};
