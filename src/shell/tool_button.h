/**
 * @file
 * The buttons of the toolbar: one for each tool, and the headers of the groups.
 */
#pragma once

#include <QString>
#include <QToolButton>

/** A button for a tool. One that cannot be used has a readable name, in grey, and does not react to the pointer. */
class ToolButton : public QToolButton {
    Q_OBJECT
public:
    /** A button without a name. */
    explicit ToolButton(QWidget *parent);
    /** Shows the tool as one that cannot be used now, also when the button is enabled. */
    void setMarked(bool marked);

protected:
    void initStyleOption(QStyleOptionToolButton *option) const override;

private:
    bool m_marked = false;
};

/**
 * The header of a group of tools, SCR-SHELL-05.E7: "▾ Motion" while the group is open, "▸ Motion · 5" while it is shrunk. A
 * click, Space or Enter asks for the other of the two; screen readers are told which it is.
 */
class GroupHeader : public ToolButton {
    Q_OBJECT
public:
    /** The header of a group with this name and this many tools, open at first. */
    GroupHeader(const QString &group, qsizetype tools, QWidget *parent);

    /** The name of the group. */
    const QString &group() const { return m_group; }
    /** Whether the group shows only its header. */
    bool isShrunk() const { return m_shrunk; }
    /** Shows the group as shrunk, or as open. */
    void setShrunk(bool shrunk);

    /** The width for the whole text. */
    int fullWidth() const;
    /** A width in which the name can still be recognized, such as "▸ Woodwo… · 4"; never more than fullWidth(). */
    int readableWidth() const;
    /** The smallest width that still has a letter of the name. */
    int smallestWidth() const;
    /** Shortens the text with "…" when it does not fit into a width. The tooltip always has the whole name. */
    void fitInto(int width);

signals:
    /** The group should open or shrink; with `alone` it should be the only open one. */
    void toggled(bool alone);

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    QString fullText() const;
    int widthWith(const QString &text) const;
    void describe();

    QString m_group;
    qsizetype m_tools;
    bool m_shrunk = false, m_alone = false;
};
