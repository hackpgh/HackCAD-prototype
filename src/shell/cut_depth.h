#pragma once

#include <QJsonObject>
#include <QObject>

#include <optional>

class LengthField;
class Project;
class QFormLayout;
class QLabel;

/**
 * How deep a cut goes, in the panel of a cut (SCR-CAM-02 E2): one number, shown and typed from the top of the blank as it lies on
 * the machine, and below it in words where it counts from. The core turns what somebody typed into the depth that the project
 * keeps (R-CAM-040), so the panel hands on both and never works one out from the other.
 */
class CutDepth : public QObject {
    Q_OBJECT
public:
    CutDepth(Project &project, QObject &panel);

    void addRow(QFormLayout &form);
    /** Shows the depth for a kind of cut; that of a countersink and of engraved lines is only to be read. */
    void showType(const QString &type);
    /** An operation that is there, by its settings, or a new one; the number comes with show(). */
    void start(const QJsonObject &settings);
    /** Takes the answer of the view `bit_choice`. */
    void show(const QJsonObject &choice);
    /** Whether somebody typed the depth and it does not follow the model. */
    bool isTyped() const { return m_kept || m_typed; }
    void reset();
    /** Takes what stands in the field, though it still has the keys. */
    void read();
    /** Adds the depth that the operation has to its `settings`, and what was typed beside them. */
    void addTo(QJsonObject &args) const;

signals:
    void edited();

private:
    QString words(const QJsonObject &depth) const;

    Project &m_project;
    LengthField *m_field;
    QLabel *m_from;
    QString m_type;
    std::optional<double> m_kept;  ///< Below the top of the part, as the project keeps it.
    std::optional<double> m_typed; ///< Below the top of the blank, since the panel opened.
};
