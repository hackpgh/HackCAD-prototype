/**
 * @file
 * The tab "Sheet layout" of the panel below the view (SCR-WOOD-08 E5, E6, E7, S2, R-WOOD-018).
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QWidget>

class LengthField;
class Project;
class QCheckBox;
class QLabel;
class QListWidget;
class QPushButton;
class QToolButton;
struct PaperPage;

/** One sheet with its parts, to scale and as large as there is room. */
class SheetCanvas : public QWidget {
    Q_OBJECT
public:
    explicit SheetCanvas(QWidget *parent = nullptr);

    /** Shows a sheet of a stock of the view `sheet_layout`; nothing for an empty stock. Dimmed when it is out of date. */
    void showSheet(const QJsonObject &stock, qsizetype sheet, bool isDimmed);
    bool isDimmed() const { return m_isDimmed; }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QJsonObject m_stock;
    qsizetype m_sheet = 0;
    bool m_isDimmed = false;
};

/** The layout as it was worked out last, one sheet at a time with a list of its parts; the settings, and Optimise. */
class SheetLayoutPage : public QWidget {
    Q_OBJECT
public:
    explicit SheetLayoutPage(Project &project, QWidget *parent = nullptr);

    /** Shows the core's view `sheet_layout`; empty while there is none. */
    void showLayout(const QJsonObject &layout);
    /** Shows the kerf and the grain of the settings that the views give. */
    void showSettings(const QJsonObject &settings);
    /** What the page says of the layout: being worked out, out of date as the parts changed, or that it could not be made. */
    enum class State { none, running, current, outOfDate, failed };
    void setState(State state);
    State state() const { return m_state; }

    const QJsonObject &layout() const { return m_layout; }
    SheetCanvas &canvas() const { return *m_canvas; }
    /** The sheets of all stocks, counted from 0. */
    int chosen() const { return m_chosen; }
    void choose(int sheet);
    QList<PaperPage> pages(const QString &project, bool onLetter) const;

signals:
    void optimiseWanted();
    void cancelWanted();
    void kerfWanted(double kerf);
    void keepGrainWanted(bool keep);

private:
    /** A sheet: of which stock of the layout, and which of its sheets. */
    struct Place {
        QJsonObject stock;
        qsizetype sheet = 0;
    };
    QWidget *makeSettings();
    QWidget *makeSheets();
    void showChosen();
    void showState();

    Project &m_project;
    QJsonObject m_layout;
    QList<Place> m_places;
    int m_chosen = 0;
    State m_state = State::none;
    LengthField *m_kerf;
    QCheckBox *m_keepGrain;
    QPushButton *m_optimise;
    QLabel *m_said, *m_heading, *m_tooLarge;
    QToolButton *m_before, *m_next;
    QWidget *m_sheets;
    SheetCanvas *m_canvas;
    QListWidget *m_parts;
};
