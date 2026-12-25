/**
 * @file
 * The panel of the section view in the properties (SCR-SHELL-07): the plane, the offset, Flip and the buttons. It knows nothing of the
 * view.
 */
#pragma once

#include <QString>
#include <QWidget>

#include <array>

class LengthField;
class Project;
class QLabel;
class QPushButton;

/** The planes, the offset with the arrow keys, Flip, what is wrong or wanted, and Close section and Done. */
class SectionPanel : public QWidget {
    Q_OBJECT
public:
    /** The choices of "Plane" (E1), in the order of their buttons. */
    enum class Plane { Front, Top, Right, Face };
    /** What the panel shows. */
    struct Shown {
        Plane plane = Plane::Front;
        double offset = 0; ///< In mm.
        QString say;       ///< What to click next, or what is wrong (S2, S3); empty for neither.
        bool isWrong = false;
        bool operator==(const Shown &) const = default;
    };

    /** A panel for a project, which must live longer. */
    explicit SectionPanel(Project &project, QWidget *parent = nullptr);

    void show(const Shown &shown);
    const Shown &shown() const { return m_shown; }
    using QWidget::show;
    /** Puts the keys into the offset, with its text selected, so that a number can be typed at once. */
    void startTyping();

signals:
    void planeChosen(SectionPanel::Plane plane);
    /** Another offset was typed or stepped to, in mm. */
    void offsetChanged(double offset);
    void flipped();
    /** "Close section" (E5): the whole view comes back. */
    void closed();
    /** "Done" (E5): the slice stays. */
    void done();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    Project &m_project;
    Shown m_shown;
    std::array<QPushButton *, 4> m_planes{};
    LengthField *m_offset;
    QLabel *m_say;
};
