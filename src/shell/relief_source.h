/**
 * @file
 * The rows of the panel of a relief for where its depth picture comes from: a file, or a model seen from one side (DLG-CAM-05 E1).
 */
#pragma once

#include "apart_reader.h"
#include "depth_picture_file.h"
#include "operation_panel_parts.h"

#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>

#include <functional>
#include <optional>
#include <utility>

class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class QToolButton;
class QWidget;
class WrappedLabel;

/**
 * "Choose image" and "From a model", with the body and the side it is seen from, and below them a small picture with what it has. Both
 * are read beside the window. A model is read once: the relief does not follow when the model changes (R-CAM-032).
 */
class ReliefSource : public QObject {
    Q_OBJECT
public:
    /** How large the model is that was read, in mm, and what is not carved of it. */
    struct Model {
        double width, height, range;
        double hidden; ///< The share of the surface under an overhang, from 0 to 1.
        double spacing;
        bool isCoarser; ///< The samples are further apart than usual.
    };

    ReliefSource(Project &project, QObject *parent);

    /** Adds the rows to a form, and their names to `parts`. */
    void addTo(QFormLayout &form, operation_panel::NamedParts &parts);
    /** Starts again without a picture. */
    void reset();
    /** Shows the picture that a relief of the project has. */
    void load(const QString &relief);
    /** Reads a file; edited() follows when it is read. */
    void read(const QString &path);
    /** The bodies to choose from, as ID and name, and the one to begin with. */
    void setBodies(const QList<std::pair<QString, QString>> &bodies, const QString &first);
    /** Says how a file is asked for; for tests, and for the folder to start in. */
    void setAsk(std::function<QString()> ask) { m_ask = std::move(ask); }

    bool hasPicture() const { return !m_picture.kept.isEmpty(); }
    /** Whether the picture is the one that the relief has in the project already. */
    bool isStored() const { return m_isStored; }
    bool isReading() const { return m_file.isReading() || m_waits || m_reader.isRunning(); }
    const DepthPicture &picture() const { return m_picture; }
    /** Of a model; nothing for a file. */
    const std::optional<Model> &model() const { return m_model; }
    /** Why there is no picture to use; empty when there is or none was asked for. */
    const QString &problem() const { return m_problem; }
    /** Puts the focus on the first thing to fill in. */
    void focus();

    QToolButton &fileButton() const { return *m_choose; }
    QToolButton &modelButton() const { return *m_fromModel; }
    QComboBox &bodyBox() const { return *m_body; }
    QComboBox &sideBox() const { return *m_side; }
    QPushButton &saveButton() const { return *m_save; }
    QLabel &words() const;

signals:
    /** Another picture, or none. */
    void edited();
    /** Another picture was read, before edited(): the sizes start from it. */
    void picked();
    /** Somebody wants the depth picture as a file (R-CAM-032 C7). */
    void saveWanted();

private:
    void take(const DepthPicture &read);
    void takeModel(const QJsonObject &answer);
    void readModel();
    void showWords();
    void showRows();

    Project &m_project;
    std::function<QString()> m_ask;
    QToolButton *m_choose, *m_fromModel, *m_clear;
    QLabel *m_small;
    WrappedLabel *m_words;
    QComboBox *m_body = nullptr, *m_side = nullptr;
    QPushButton *m_save;
    QFormLayout *m_form = nullptr;
    QWidget *m_pictureRow = nullptr;
    DepthPicture m_picture;
    std::optional<Model> m_model, m_coming;
    QString m_problem, m_reading;
    bool m_isStored = false, m_opensStored = false, m_filling = false;
    bool m_waits = false;  ///< The model is asked for again when the project is rebuilt.
    DepthPictureFile m_file; // these two last: they end their jobs first
    ApartReader m_reader;
};
