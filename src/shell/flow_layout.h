/**
 * @file
 * A layout that puts its widgets side by side and goes on in a new line where the width ends, for a row of chips on a narrow panel
 * that must not make the panel wider at a large interface scale (R-APP-026 C1).
 */
#pragma once

#include <QLayout>
#include <QList>

/** Widgets in lines, each as wide as it asks, left to right and top to bottom; its height follows its width. */
class FlowLayout : public QLayout {
public:
    explicit FlowLayout(QWidget *parent = nullptr);
    ~FlowLayout() override;

    void addItem(QLayoutItem *item) override;
    int count() const override;
    QLayoutItem *itemAt(int index) const override;
    QLayoutItem *takeAt(int index) override;
    Qt::Orientations expandingDirections() const override;
    bool hasHeightForWidth() const override;
    int heightForWidth(int width) const override;
    QSize minimumSize() const override;
    QSize sizeHint() const override;
    void setGeometry(const QRect &rect) override;

private:
    /** Places the widgets in `rect`, or only measures when `place` is false; the height that they take. */
    int arrange(const QRect &rect, bool place) const;
    /** The room between two widgets. */
    int gap() const;

    QList<QLayoutItem *> m_items;
};
