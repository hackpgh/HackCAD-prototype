/**
 * @file
 * Tooltips for those who work with the keyboard.
 */
#pragma once

class QWidget;

/** Shows the tooltip of a widget also when Tab or Shift+Tab reaches it, under it, as with the pointer. Once for each widget. */
void showsTipOnFocus(QWidget &widget);
