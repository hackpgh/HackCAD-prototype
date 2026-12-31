/**
 * @file
 * The fields of one bit of the tool library (SCR-CAM-06 E3, R-CAM-005).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QWidget>

#include <optional>

class QCheckBox;
class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QSpinBox;

/**
 * What the shop calls a bit, its drawer, its sizes in the unit they were entered in, and for each material how much an edge takes off,
 * how deep a pass goes and how fast it turns. Whether the sizes can be right is for the core to say when the bit is saved.
 */
class BitEditor : public QWidget {
    Q_OBJECT
public:
    explicit BitEditor(QWidget *parent = nullptr);

    /** Shows a bit as the core gives it, or as much as is known of a new one. */
    void showBit(const QJsonObject &bit);
    /** The bit with what was typed; nothing when a field holds no number, whose name is then in problem(). */
    std::optional<QJsonObject> bit();
    const QString &problem() const { return m_problem; }
    /** Shows the numbers for this material, one of `MATERIALS` of the core. */
    void showMaterial(const QString &id);

    /** A number as people type it: with the decimal sign of their language, or as a fraction such as 1/4 or 1 1/2. */
    static std::optional<double> numberIn(const QString &text);

private:
    /** A field with a number and the name it has in the schema. */
    struct Number {
        const char *key;
        QLineEdit *field;
        QString name, shown = {};
    };
    /** Shows a number of the record in its field. */
    static void show(Number &number, const QJsonValue &value, bool isInches = false);
    QLineEdit *addNumber(QFormLayout &form, const char *key, const QString &name, QList<Number> &numbers);
    void showType();
    void showCutting();
    bool keepCutting();
    bool take(const Number &number, QJsonObject &into);

    QJsonObject m_bit;
    QString m_material, m_problem;
    QLineEdit *m_name, *m_drawer;
    QCheckBox *m_isThere;
    QComboBox *m_type, *m_flute, *m_unit, *m_materials;
    QSpinBox *m_flutes;
    QCheckBox *m_isCentreCutting;
    QList<Number> m_sizes, m_cutting;
    QLabel *m_note;
    QFormLayout *m_form;
};
