/**
 * @file
 * The one offer to hide the pictures of the toolbar, when the member knows its tools (R-TYPE-011 C4, SCR-SHELL-05.E6).
 */
#pragma once

#include <QFrame>

class Settings;
class ToolBar;

/**
 * SCR-SHELL-05.E6, FL-SHELL-06: a strip under the toolbar, not a dialog, "You know these tools now. Hide the pictures to see more of
 * your model?" with "Hide pictures" and "Keep them". It shows once, when the tools show as cards that nobody chose, and every tool
 * in the row has been used 20 times; an answer ends it for good, and so does a choice with the toggle.
 */
class PictureOffer : public QFrame {
    Q_OBJECT
public:
    /** How often each tool of the row has been used before the offer comes. */
    static constexpr int USES = 20;

    /** An offer for the tools of a bar; both must live longer. */
    PictureOffer(Settings &settings, ToolBar &bar, QWidget *parent = nullptr);

private:
    void check();
    void answer(bool hide);

    Settings &m_settings;
    ToolBar &m_bar;
};
