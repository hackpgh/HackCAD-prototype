/**
 * @file
 * The dialog Add board (DLG-ELEC-01): how to make the circuit board.
 */
#pragma once

#include <QDialog>
#include <QJsonObject>
#include <QString>

class QLabel;
class QPushButton;
class ProtoTypes;
class TypeCard;

/**
 * Shows the five ways to a board as cards: drawing one here, one with holes, one that was measured and one that is ready to change; the
 * link to KiCad is not built so far and says so.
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

private:
    void showChoice();

    TypeCard *m_draw = nullptr, *m_proto = nullptr, *m_reference = nullptr, *m_controller = nullptr;
    ProtoTypes *m_types = nullptr;
    QPushButton *m_continue = nullptr;
    QLabel *m_hint = nullptr;
};
