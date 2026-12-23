/**
 * @file
 * The Variants tab of the Parameters panel, SCR-PARAM-03 (R-PRM-014, R-PRM-015).
 */
#pragma once

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

class Project;
class QCheckBox;
class QHBoxLayout;
class QScrollArea;
class QLabel;
class QPushButton;
class QTableWidget;
class VariantPictures;

/**
 * The table of variants: the parameters that vary (E1), a row for each variant with its picture, its name, a value for each varied
 * parameter and how many are wanted (E2), whether it builds (E5); "+ Add variant" (E3), "Show all" (E4) and the link to the batch export
 * (E6). A click on a row's picture or name brings the model to its sizes, as one step of undo (R-PRM-015 C1); the row the model is at
 * is highlighted, none when a value was changed by hand (C2). Delete removes the chosen row, and a row is dragged by its handle.
 *
 * A cell takes what a value field takes; one that the project refuses, such as a value that uses itself, keeps the value before it and
 * says why (R-PRM-014 C7).
 */
class VariantsPage : public QWidget {
    Q_OBJECT
public:
    VariantsPage(Project &project, VariantPictures &pictures, QWidget *parent = nullptr);

    /** Reads the table again, as when the tab is shown. */
    void showAll();

    /** The ID of the variant with this name; empty when there is none. */
    QString variantId(const QString &name) const;
    /** The row of a variant in the table; -1 when it has none. */
    int rowOf(const QString &id) const;
    /** The variant whose values the model has; empty when none. */
    const QString &highlighted() const { return m_current; }
    /** What E5 says of a variant: "✓", or "⚠" with the reason, or "…" while it is built. */
    QString statusOf(const QString &id) const;
    /** Whether the row of a variant is red (S4). */
    bool isRed(const QString &id) const;
    /** Whether the variants are shown side by side (E4). */
    bool showsAll() const;
    /** Takes Show all back, as when the tab is left. */
    void stopShowingAll();

signals:
    /** The link of S2 to the Values tab. */
    void valuesWanted();
    /** E6. */
    void batchWanted();
    /** E4 was switched. */
    void showAllWanted(bool shows);
    /** The page wants another height. */
    void resized();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** A row as the view `variants` gives it. */
    struct Row {
        QString id, name, problem;
        int quantity = 1;
        QHash<QString, QString> formulas; ///< By parameter.
    };
    QWidget *makeColumns();
    QWidget *makeButtons();
    void read();
    void showColumns(const QJsonArray &candidates);
    void fitStrip();
    void fill();
    void fillRow(int at, const Row &row);
    void fitSizes();
    QWidget *cellFor(const Row &row, const QJsonObject &column);
    void update();
    void showStatus(int at, const Row &row);
    void showPictures();
    void addVariant();
    void removeChosen();
    void rowMoved(int from, int to);
    void nameEdited(int at, int column);
    bool change(const QString &type, const QJsonObject &arguments);
    void say(const QString &text);

    Project &m_project;
    VariantPictures &m_pictures;
    QList<QJsonObject> m_columns;
    QList<Row> m_rows;
    QString m_current;
    QStringList m_shape;   ///< The columns and rows that the table was filled for; the values change in place.
    QStringList m_offered; ///< The parameters of E1.
    bool m_filling = false;

    QWidget *m_columnsPart;
    QScrollArea *m_strip;
    QHBoxLayout *m_boxes;
    QHash<QString, QCheckBox *> m_varied;
    QLabel *m_empty, *m_message;
    QTableWidget *m_table;
    QWidget *m_buttons;
    QPushButton *m_add, *m_showAll;
};
