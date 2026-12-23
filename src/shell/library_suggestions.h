/**
 * @file
 * The suggestions to a member's parts of the space library (DLG-LIB-04.E5, R-LIB-010 C3), in Review a request or a suggestion.
 */
#pragma once

#include "library_parts.h"

#include <QJsonObject>
#include <QWidget>

#include <memory>

class QPlainTextEdit;
class QLineEdit;
class QListWidget;
class QPushButton;

/**
 * The open suggestions to the parts that the member owns: the part, who sent it, when, and what it says. Take over opens the
 * changed copy that came with one for editing; Close with reply answers it and closes it. It changes nothing itself: it asks.
 */
class LibrarySuggestions : public QWidget {
    Q_OBJECT
public:
    explicit LibrarySuggestions(QWidget *parent = nullptr);

    /** Shows the open suggestions of a reading, keeping the chosen one when it is still there. */
    void showSuggestions(const std::shared_ptr<const LibraryParts> &parts);
    /** How many there are. */
    int count() const;

signals:
    /** A change of the space library: `takeOver` or `closeSuggestion`, as `space_library_change` has them without the folders. */
    void changeWanted(const QJsonObject &change);

private:
    const LibraryParts::Suggestion *chosen() const;
    void showChosen();

    std::shared_ptr<const LibraryParts> m_parts;
    QListWidget *m_list;
    QPlainTextEdit *m_text;
    QLineEdit *m_reply;
    QPushButton *m_takeOver, *m_close;
};
