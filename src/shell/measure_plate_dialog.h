/**
 * @file
 * Measure from my plate (DLG-LIB-03, R-LIB-016 C3 to C6): a router plate that is on no shelf, from its measures to a part of the member.
 */
#pragma once

#include <QDialog>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <optional>

class LibraryRail;
class PlatePicture;
class Project;
class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QVBoxLayout;
class SteadyScrollArea;

/**
 * The shape (E1), the measures in the order in which they are taken (E2 to E5), the name (E6) and a picture to scale with their
 * numbers (E7), which follows each key. One line says what is missing or wrong; Save is on when nothing is. The core works out the
 * plate and makes its part file, which goes to My library through the rail; the project is never changed.
 */
class MeasurePlateDialog : public QDialog {
    Q_OBJECT
public:
    /** Both must live longer. */
    MeasurePlateDialog(Project &project, LibraryRail &rail, QWidget *parent = nullptr);

private:
    /** A measure with its field: how people call it, with its number once the shape is known. */
    struct Field {
        QLineEdit *line = nullptr;
        QLabel *label = nullptr;
        QString word;
    };

    QWidget *makeShape();
    QWidget *makeSize();
    QWidget *makeThickness();
    QWidget *makeHoles();
    QWidget *makePlaces();
    QWidget *makeOpening();
    QWidget *makeName();
    QLineEdit *newLine(const QString &measure, const QString &name, const QString &how);
    void addMeasure(QVBoxLayout &rows, const QString &measure, const QString &word, const QString &how);
    void alignLabels();
    void showFields();
    void follow();
    void showStatus(const QJsonObject &answer, const QString &unread);
    QString nextWords(const QString &measure, int hole) const;
    bool isTaken(const QString &id) const;
    QString freeName() const;
    void save();
    void saved(const QJsonObject &change, const QString &refusal);
    QSize wantedSize() const;

    Project &m_project;
    LibraryRail &m_rail;
    QHash<QString, Field> m_measures;
    QList<QLabel *> m_labels; ///< In one column.
    QList<QWidget *> m_places; ///< The rows of the holes by place.
    QRadioButton *m_round, *m_rectangular, *m_onCircle, *m_byPlace;
    QSpinBox *m_count;
    QCheckBox *m_edgeToEdge;
    QLabel *m_workedOut, *m_status, *m_refusal;
    QWidget *m_circle = nullptr, *m_byPlaces = nullptr, *m_content = nullptr;
    PlatePicture *m_picture;
    QPushButton *m_save;
    SteadyScrollArea *m_scroll = nullptr;
    QString m_file; ///< The part file of the plate; empty while something is missing or wrong.
    QString m_sent; ///< The one that is being saved.
};
