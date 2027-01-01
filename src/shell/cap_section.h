/**
 * @file
 * The picture that shows how a control, its cap and the opening for it stack up, cut through the middle (DLG-ELEC-04 E4).
 */
#pragma once

#include <QString>
#include <QWidget>

#include <optional>

/** What the picture shows, in mm; heights are measured from the face of the board that the control stands on. */
struct CapStack {
    std::optional<double> control; ///< How high the control is.
    std::optional<double> height;  ///< Of the cap above it.
    std::optional<double> neck, thick; ///< Of a stick.
    double size = 0, opening = 0, chamfer = 0;
    double inside = 0, outside = 0; ///< Of the shell.

    /** How far the cap stands out of the shell; nothing while a height is missing. */
    std::optional<double> above() const;
    bool operator==(const CapStack &) const = default;
};

/** The section, drawn to scale. What it shows is also written below it, as its accessible name says. */
class CapSection : public QWidget {
    Q_OBJECT
public:
    explicit CapSection(QWidget *parent = nullptr);

    /** Shows a stack; `sizes` are the words for its sizes. */
    void show(const CapStack &stack, const QString &sizes);
    const CapStack &stack() const { return m_stack; }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    CapStack m_stack;
};
