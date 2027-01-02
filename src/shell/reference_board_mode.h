/**
 * @file
 * The tool Reference board: a board that people have, typed from measurements (R-ELEC-025, DLG-ELEC-07).
 */
#pragma once

#include "previewed_mode.h"
#include "reference_board_panel.h"

#include <QString>

#include <functional>
#include <utility>

/** The tool "reference_board". The view shows the board with its holes and ports; a click on an edge of it adds a port there (E3). */
class ReferenceBoardMode : public PreviewedMode {
    Q_OBJECT
public:
    explicit ReferenceBoardMode(const ModeHost &host);
    ReferenceBoardPanel &panel() const { return *m_panel; }

    /** Opens the photo of the board, to trace it (E5); the one that was traced before comes back. */
    void tracePhoto();
    /** Lets a test choose the photo instead of the dialog of the system. */
    void setAskPhoto(std::function<QString()> ask) { m_askPhoto = std::move(ask); }

    MODEL_OPERATION_PUBLIC_OVERRIDES

private:
    PREVIEWED_MODE_OVERRIDES

    ReferenceBoardPanel *m_panel;
    QJsonObject arguments() const;
    QString askPhoto() const;

    Settings &m_settings;
    std::function<QString()> m_askPhoto;
    QJsonObject m_place;        ///< Of a board that is there.
    QJsonObject m_photo;        ///< The photo and its trace while the tool is open, kept in the project or not.
    bool m_hasPhoto = false;    ///< Whether the board that is there keeps a photo.
    bool m_keepsPhoto = false, m_isTraced = false; ///< What the member chose, once the trace was used.
};
