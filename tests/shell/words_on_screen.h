/**
 * @file
 * What a window says, for the tests of the marked language (R-APP-027 V1) and of the names that screen readers read (R-APP-025 C5).
 */
#pragma once

#include <QString>
#include <QStringList>
#include <QTranslator>

class Project;
class QWidget;

/** A test language that wraps every text it is asked for, as "[!! Save !!]", so that a text which is not translated stands out. */
class MarkingTranslator : public QTranslator {
public:
    QString translate(const char *context, const char *source, const char *disambiguation, int n) const override;
    bool isEmpty() const override { return false; }
    /** A text as this language has it. */
    static QString marked(const QString &text);
};

/** The names in a project, which are the member's and stay as they are in every language: of its parts, steps and file. */
QStringList namesIn(const Project &project);

/**
 * The texts that can be seen in a window and are not marked, other than numbers, units, names of the project and file names: each as
 * "QLabel \"name\": its text". With the marking language every one of them is a text that cannot be translated.
 */
QStringList unmarkedTexts(const QWidget &window, const QStringList &names);

/** The controls that a member can reach with the keyboard and that have no name for screen readers, and the value fields without their unit. */
QStringList unnamedControls(const QWidget &window);
