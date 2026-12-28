/**
 * @file
 * The panel of a stock in the properties (SCR-WOOD-01 E3, E4, E6).
 */
#pragma once

#include "stock_facts.h"
#include "stock_library.h"

#include <QString>
#include <QWidget>

#include <functional>
#include <optional>

class LengthField;
class Project;
class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class ValueField;

/**
 * Shows one stock, of the library or of the project: its true size and where that comes from, how a rough board is milled (E4), and
 * fields for other sizes (E6), which count in this project only, in the member's library or for everyone in the space.
 */
class StockPanel : public QWidget {
    Q_OBJECT
public:
    /** An empty panel. The project and the library must live longer. */
    StockPanel(Project &project, StockLibrary &library, QWidget *parent = nullptr);

    /** Shows this stock; none when the ID is empty. */
    void showStock(const QString &id);
    /** The stock that is shown; empty for none, also when neither the project nor the library has it any longer. */
    const QString &stock() const { return m_id; }
    /** Reads the stock again. */
    void refresh();
    /** Gets ready to add another stock like the one that is shown: its name is filled in and the sizes wait to be typed. */
    void startNew(const QString &name);

signals:
    /** Use this stock. */
    void useWanted(const QString &id);
    /** Set as project stock. */
    void projectWanted(const QString &id);
    /** The stock that was shown is nowhere any longer. */
    void gone();

private:
    QWidget *makeMill();
    QWidget *makeSizes();
    QWidget *makeNew();
    void showFacts(const StockFacts &stock, const StockTexts &texts, const QString &link);
    void showMill();
    void showSizes(bool again);
    void mill(const QString &kind);
    void save();
    void reset();
    void add();
    void refuse(const QString &reason);
    /** Executes change_stock; false with the reason under the fields. */
    bool change(const QJsonObject &what);
    StockSize typed();
    /** The stock as the library knows it, else as the project does. */
    const StockFacts &shown() const;
    QString keepIn() const;
    StockLibrary::Whose whose() const;

    Project &m_project;
    StockLibrary &m_library;
    QString m_id;
    std::optional<LibraryStock> m_inLibrary;
    std::optional<ProjectStock> m_inProject;
    StockSize m_shown;                  ///< The sizes that the fields showed last; what was typed stays until these change.
    std::function<void()> m_afterwards; ///< What the project does when the library took a change.

    QLabel *m_name, *m_actual, *m_sold, *m_grain, *m_source, *m_note;
    QPushButton *m_use, *m_projectStock;
    QWidget *m_mill;
    QLabel *m_millNote;
    QRadioButton *m_millNone, *m_millThickness, *m_millSquare;
    ValueField *m_milled;
    QLabel *m_sizesHeading;
    QFormLayout *m_sizes; ///< The rows of the sizes: those that the form of the stock has are seen.
    LengthField *m_thickness, *m_width, *m_length, *m_wall;
    QComboBox *m_keepIn;
    QLabel *m_edited, *m_refusal;
    QPushButton *m_save, *m_reset, *m_add;
    QLineEdit *m_newName;
};
