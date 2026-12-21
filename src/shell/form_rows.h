/**
 * @file
 * The rows of a dialog that asks for several things: a word, and beside it what is chosen.
 */
#pragma once

#include <QString>

class QGridLayout;
class QHBoxLayout;
class QLayout;
class QWidget;

/** An empty row without margins, its parts 8 pixels apart at the size of the letters. */
QHBoxLayout *newFormRow();

/**
 * Adds a row at the end of a form.
 * @param word stands in the first column and belongs to `part`
 * @param top the first line of the row when it has several, which the word stands beside
 */
void addFormRow(QGridLayout &form, const QString &word, QWidget &part, QLayout *row, const QWidget *top = nullptr);
