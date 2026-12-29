/**
 * @file
 * The choice of a board with holes in the dialog Add board (DLG-ELEC-01 E4, E5): a breadboard, perfboard, stripboard or bus-pattern board.
 */
#pragma once

#include <QJsonObject>
#include <QWidget>

class QLabel;
class QSpinBox;
class TypeCard;

/** Shows the four types with their holes, and below them the sizes of the one that is chosen. */
class ProtoTypes : public QWidget {
    Q_OBJECT
public:
    explicit ProtoTypes(QWidget *parent = nullptr);

    /** The arguments of `add_layout`; empty while no type is chosen or its size is not valid. */
    QJsonObject layout() const;

signals:
    void changed();

private:
    QWidget *makeCards();
    QWidget *makeSizes();
    void show(const QString &type);

    TypeCard *m_breadboard = nullptr;
    QString m_type; ///< As `add_layout` calls it, but `breadboard` for all three sizes; empty for none.
    QString m_size = QStringLiteral("half");
    QWidget *m_sizes, *m_holes, *m_rowsBox;
    QSpinBox *m_columns, *m_rows;
    QLabel *m_problem;
};
