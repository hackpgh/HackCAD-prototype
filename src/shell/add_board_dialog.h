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

/** Shows the four ways to a board as cards: drawing one here and the boards with holes are built so far, the others say so. */
class AddBoardDialog : public QDialog {
    Q_OBJECT
public:
    /** @param why a line above the cards, such as why a tool needs a board first; empty for none */
    explicit AddBoardDialog(const QString &why = {}, QWidget *parent = nullptr);

    /** The arguments of `add_layout` for the board with holes that was chosen; empty when the board is drawn. */
    QJsonObject protoBoard() const;

private:
    void showChoice();

    TypeCard *m_draw = nullptr, *m_proto = nullptr;
    ProtoTypes *m_types = nullptr;
    QPushButton *m_continue = nullptr;
    QLabel *m_hint = nullptr;
};
