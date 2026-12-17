/**
 * @file
 * The list of the named features of a part, DLG-SKETCH-04, from which Project ▸ From part takes them by name.
 */
#pragma once

#include "floating_card.h"

#include <QJsonObject>
#include <QList>
#include <QPoint>
#include <QString>

class QAbstractButton;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class QWidget;

/**
 * DLG-SKETCH-04 (R-SKT-037): the part (E1), a check box for each of its named features (E2), a search field when there are more than
 * ten (E3) and Done (E4); a part without any says so (S1). It is no window, so the view can still be turned. It asks for nothing
 * itself: whoever has it executes what a tick wants, and fills it again from the core, which says what is ticked (S2).
 */
class NamedFeaturesCard : public FloatingCard {
    Q_OBJECT
public:
    /** The most rows that are shown without the search field (C7). */
    static constexpr int ROWS_WITHOUT_SEARCH = 10;

    /** A hidden card over a view. `needsWindow`: over a picture that is drawn into the view's own window. */
    NamedFeaturesCard(QWidget &view, bool needsWindow);

    /** Shows the list as the view named_features gives it, beside a point of the view and clear of its edges. */
    void open(const QJsonObject &list, const QPoint &at);
    /** Shows the list again as the core has it now, where the card is; the rows that stay keep the focus and the pointer. */
    void fill(const QJsonObject &list);
    /** Puts it beside another point of the view, as the part it was opened at is there now. */
    void moveTo(const QPoint &at);
    /** Does not lie over another child of the view, such as the cube and its buttons in the corner. */
    void keepClearOf(QWidget &other);
    /** Hides it, as Done does. */
    void close();
    /** The part that it lists; empty while it is hidden. */
    const QString &part() const { return m_part; }
    /** The rows that the search leaves, with their features as the core names them. */
    QList<QCheckBox *> rows() const;

signals:
    /** E1: another part was chosen. */
    void partWanted(const QString &part);
    /** E2: a row was ticked or unticked; it shows what the core does with it once the card is filled again. */
    void tickWanted(const QString &feature, bool on);
    /** I2: the pointer or the focus is on the row of a feature now; empty when it is on none. */
    void hovered(const QString &feature);
    /** E4, or Esc in the card. */
    void closed();

protected:
    QList<QAbstractButton *> buttons() const override;
    QColor lineColour() const override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void search();
    void fit();

    QString m_part;
    QPoint m_at; ///< Where the card was opened, in the view.
    QWidget *m_clearOf = nullptr;
    QComboBox *m_parts;
    QLineEdit *m_search;
    QScrollArea *m_scroll;
    QWidget *m_list;
    QVBoxLayout *m_rows;
    QLabel *m_empty;
    QPushButton *m_done;
    QList<QCheckBox *> m_boxes;
};
