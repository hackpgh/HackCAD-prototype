/**
 * @file
 * The frame that the export, import and printer dialogs share: a column that scrolls above a row of buttons, and the size
 * that the dialog asks for (A-UI-1). The sizing is subtle (large letters, the smallest screen, never smaller under the
 * pointer), so it is written once.
 */
#pragma once

#include <QSize>

#include <functional>

class QDialog;
class QLayout;
class QPushButton;
class QWidget;
class SteadyScrollArea;

namespace scroll_dialog {

/** Puts `content` into a scroll area without focus, and that above `buttons`, in the layout of `dialog` with the margins and
 *  spacing that the dialogs share. Returns the area. */
SteadyScrollArea *fill(QDialog &dialog, QWidget *content, QLayout *buttons);

/** What the dialog asks for: as wide as its content, but at least `leastWidth` (at 100 %) and as the screen allows; as high as
 *  its content at that width, with `mostHeight` (at 100 %, 0 for none) as the limit, above the default button's row. */
QSize wantedSize(const QDialog &dialog, const QWidget &content, const SteadyScrollArea &scroll, const QPushButton &button,
                 int leastWidth, int mostHeight = 0);

/** Gives the dialog its size once all of it is in, and again whenever the scale changes. */
void fit(QDialog &dialog, const std::function<QSize()> &wanted);

} // namespace scroll_dialog
