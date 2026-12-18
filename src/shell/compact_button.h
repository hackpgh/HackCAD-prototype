/**
 * @file
 * A button with a compact form for a crowded row: ChoiceButton and PictureToggle.
 */
#pragma once

#include <QString>

/** The tooltip of a button: in its compact form, its words lead what the tooltip says about it. */
QString compactTip(bool compact, const QString &words, const QString &tip);

/**
 * A button of the kind `Button` (a QPushButton or a QToolButton) that shows something shorter than its words where the row is
 * crowded. Compact or not, its tooltip says what the button does, and in the compact form it begins with the button's words; its
 * size follows the form. Whoever holds the row decides between the two forms; the button decides what the compact form shows.
 */
template <class Button>
class CompactButton : public Button {
public:
    using Button::Button;

    /** Shows the compact form, if it has one, or its words; the size and the tooltip follow. */
    void setCompact(bool compact) {
        compact = compact && hasCompactForm();
        if (m_compact == compact)
            return;
        m_compact = compact;
        useTip();
        this->updateGeometry();
        this->update();
    }
    /** Whether it shows the compact form. */
    bool isCompact() const { return m_compact; }
    /** How wide it is with its words. */
    int fullWidth() const { return Button::sizeHint().width(); }

protected:
    /** Whether it has a compact form now. */
    virtual bool hasCompactForm() const { return true; }
    /** Sets what the tooltip says about the button. */
    void setTip(const QString &tip) {
        m_tip = tip;
        useTip();
    }

private:
    void useTip() { this->setToolTip(compactTip(m_compact, this->text(), m_tip)); }

    QString m_tip;
    bool m_compact = false;
};
