/**
 * @file
 * The dialog Add board (DLG-ELEC-01): how to make the circuit board.
 */
#pragma once

#include <QDialog>
#include <QJsonObject>
#include <QString>

#include <functional>

class QLabel;
class QPushButton;
class ProtoTypes;
class TypeCard;
class WrappedLabel;

/**
 * Shows the five ways to a board as cards: drawing one here, linking one from KiCad, one with holes, one that was measured and one that is
 * ready to change. Who opens it picks the KiCad file and reads it; the dialog stays open until that has worked.
 */
class AddBoardDialog : public QDialog {
    Q_OBJECT
public:
    /** @param why a line above the cards, such as why a tool needs a board first; empty for none */
    explicit AddBoardDialog(const QString &why = {}, QWidget *parent = nullptr);

    /** The arguments of `add_layout` for the board with holes that was chosen; empty when the board is drawn. */
    QJsonObject protoBoard() const;
    /** The ID of the ready board with parts and traces that was chosen; empty for none. */
    QString boardTemplate() const;
    /** Whether a board that people have is typed instead, with the tool of that name. */
    bool isReferenceWanted() const;

    /** Picks the card "Link a KiCad file", as the member asked for it elsewhere. */
    void chooseKicad();
    /** A file is being read: only Cancel can be used. */
    void showReading(const QString &file);
    /** The file could not be linked, for a reason that the core gives; another one can be picked. */
    void showRefusal(const QString &problem);

signals:
    /** A file shall be picked for the link. */
    void fileWanted();

private:
    void showChoice();
    QWidget *makeFileRow();
    void tellFile(const QString &words, const QString &reason, const QString &advice);

    TypeCard *m_draw = nullptr, *m_kicad = nullptr, *m_proto = nullptr, *m_reference = nullptr, *m_controller = nullptr;
    ProtoTypes *m_types = nullptr;
    QWidget *m_cards = nullptr, *m_file = nullptr;
    WrappedLabel *m_fileWords = nullptr, *m_fileReason = nullptr, *m_fileAdvice = nullptr;
    QPushButton *m_continue = nullptr, *m_browse = nullptr;
    QLabel *m_hint = nullptr;
    std::function<void()> m_grow; ///< Gives the dialog the room that it needs by now.
};
