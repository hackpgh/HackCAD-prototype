/**
 * @file
 * A board from a photo (DLG-ELEC-07 E5 to E8, R-ELEC-039): its outline, holes and ports traced on a photo with a ruler in it.
 */
#pragma once

#include "latest_job.h"
#include "photo_canvas.h"
#include "photo_file.h"

#include <QButtonGroup>
#include <QDialog>
#include <QJsonObject>
#include <QString>

#include <functional>
#include <optional>

class Project;
class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class ShortLabel;
class SteadyScrollArea;

/**
 * Opens a photo beside the window's thread, takes the line along the ruler and then the trace, and turns both into the measurements of a
 * board, which the core works out. It changes nothing in the project: the tool Reference board takes the result.
 */
class BoardPhotoDialog : public QDialog {
    Q_OBJECT
public:
    using AskFile = std::function<QString()>;

    /** @param askFile gives the path of a photo, or nothing; the project must live longer. */
    BoardPhotoDialog(Project &project, AskFile askFile, QWidget *parent = nullptr);

    /** Shows a photo that was opened before, with its trace: `image` and `trace` as photo() gives them. */
    void showAgain(const QJsonObject &photo, bool isKept);

    /** The board in mm, as `traced_board_answer` has it; empty until all is measured. */
    const QJsonObject &board() const { return m_board; }
    /** The photo without anything that the camera wrote beside it, and its trace; empty without a photo. */
    QJsonObject photo() const;
    /** Whether the member wants the photo in the project (I3). */
    bool keepsPhoto() const;

    PhotoCanvas &canvas() const { return *m_canvas; }

private:
    struct Wanted {
        QString path;
        QByteArray kept;   ///< Instead of a path: a photo in Base64.
        QJsonObject trace;
    };

    QWidget *makePhoto();
    QWidget *makeColumn();
    void openPhoto();
    void start(Wanted wanted);
    void take(const Wanted &wanted, photo_file::Photo photo);
    void showTool(PhotoCanvas::Tool tool);
    void canvasEdited();
    void follow();
    QJsonObject trace() const;
    QString nextWords(const QString &missing) const;
    QString boardWords() const;
    std::optional<double> lengthIn(QLineEdit &field) const;
    QSize wantedSize() const;

    Project &m_project;
    AskFile m_askFile;
    PhotoCanvas *m_canvas;
    QPushButton *m_open, *m_closer, *m_farther, *m_whole, *m_use;
    QButtonGroup m_tools;
    ShortLabel *m_file;
    QLabel *m_status, *m_traced, *m_tilted;
    QLineEdit *m_rulerLength, *m_trueLength;
    QCheckBox *m_keep;
    QWidget *m_content;
    SteadyScrollArea *m_scroll;
    QByteArray m_kept;
    QString m_problem; ///< Why a photo was not opened.
    QJsonObject m_board;
    bool m_hadRuler = false;
    LatestJob<Wanted, photo_file::Photo> m_reading; ///< Last, so that it ends first.
};
