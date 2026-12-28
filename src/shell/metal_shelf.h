/**
 * @file
 * The shelf with the metal stock of the library: a shape, a size and an alloy (SCR-MACH-01).
 */
#pragma once

#include "stock_facts.h"

#include <QList>
#include <QString>
#include <QWidget>

class Project;
class QAbstractButton;
class QButtonGroup;
class QComboBox;
class QLineEdit;
class QListWidget;
class QPushButton;
class SentenceButton;

/**
 * The sizes of one shape at a time, those in the units of the project first (SCR-MACH-01 E1, E2), as the hundreds of sizes would be too
 * many cards. A double-click or Enter on a size, or dragging it into the view, makes a part of it (I1); Use this stock gives it to the
 * selected part (I2). It changes nothing itself.
 */
class MetalShelf : public QWidget {
    Q_OBJECT
public:
    /** The project, whose units come first, must live longer. */
    explicit MetalShelf(Project &project, QWidget *parent = nullptr);

    /** Shows these metals; the chosen shape and size stay when they are among them. */
    void showStocks(const QList<LibraryStock> &stocks);
    /** Looks for these words, in the shape that has a match when the chosen one has none. */
    void lookFor(const QString &words);
    /** The chosen size in the chosen alloy, as use_stock names it; empty for none. */
    QString chosen() const;

    /** The button of a shape: `bar`, `plate`, `round`, `square`, `tube` or `angle`; null for another. */
    QAbstractButton *shapeButton(const QString &shape) const;
    QListWidget &sizes() const { return *m_sizes; }
    QComboBox &alloys() const { return *m_alloys; }
    QLineEdit &search() const { return *m_search; }

signals:
    /** A size was chosen: it is to be shown. */
    void shownWanted(const QString &id);
    /** Use this stock (I2). */
    void useWanted(const QString &id);
    /** A part of this size is to be made (I1). */
    void barWanted(const QString &id);
    /** No size matches (S1): one like `id` is to be added, with this name to start from. */
    void ownWanted(const QString &id, const QString &name);
    /** It came into sight or went out of it. */
    void sightChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QString shape() const;
    const LibraryStock *current() const;
    QList<const LibraryStock *> matches(const QString &shape) const;
    void showSizes();
    void showAlloys();
    void mark();
    void makeBar();

    Project &m_project;
    QList<LibraryStock> m_stocks;
    QButtonGroup *m_shapes;
    QLineEdit *m_search;
    QListWidget *m_sizes;
    SentenceButton *m_none;
    QComboBox *m_alloys;
    QPushButton *m_use;
    QString m_size, m_alloy; ///< The chosen size, and the alloy chosen last, which stays from size to size.
};

/** A size of metal as people say it: "Flat bar, one quarter by two inches" (A1). */
QString spokenSize(const LibraryStock &stock);
