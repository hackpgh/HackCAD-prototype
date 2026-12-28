/**
 * @file
 * What the window knows about lumber, sheet goods and metal: a stock of the library and one that the project uses, read from the core.
 */
#pragma once

#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

class Project;

/** The sizes of a stock in mm; 0 for one that is not known. */
struct StockSize {
    double thickness = 0, width = 0, length = 0;
    double wall = 0; ///< Of a tube.

    /** Reads the sizes of the core. */
    static StockSize from(const QJsonObject &sizes);

    bool operator==(const StockSize &) const = default;
};

/** The sizes of a stock as people read them (`stock_texts` in the schema). */
struct StockTexts {
    QString cross; ///< The thickness; of a board with the width; of a metal its section as a shop writes it.
    QString rest;  ///< The other sizes; empty for a rough board and for metal.
    QString exact; ///< `cross` with decimals, when that says more.
    QString thickness, width, length, wall;

    static StockTexts from(const QJsonObject &texts);
};

/** What the library and the project both say about a stock. */
struct StockFacts {
    QString id, name, form, material;
    QString sold; ///< What the shop calls its size, such as `3/4 in` or `4/4`.
    QString source, note;
    bool grain = false;
    StockSize actual;
    QJsonObject stock; ///< What the command use_stock takes for it.

    /** Whether it is a rough board, which is milled before it is used. */
    bool isRough() const { return form == QLatin1StringView("rough"); }
    /** Whether it is a bar, plate, tube or angle of metal (R-MACH-001): without grain and without a length of its own. */
    bool isMetal() const;
    /** Whether it is a tube, which has a wall. */
    bool isTube() const { return form.endsWith(QLatin1StringView("_tube")); }
    /** Whether it has a width of its own; a plate is cut to any. */
    bool hasWidth() const { return form != QLatin1StringView("plate"); }
    /** Other sizes for it as a command takes them: those that its form has. */
    QJsonObject wish(const StockSize &sizes) const;

protected:
    void take(const QJsonObject &read);
};

/** What a metal of the library can be had in: a project keeps the same size in two alloys as two stocks. */
struct Alloy {
    QString id;       ///< That of the stock in this alloy.
    QString name;     ///< That of the stock in this alloy, such as `Flat bar 1/4 × 2 in, Steel 1018`.
    QString material; ///< The alloy.
};

/** A stock of the library (R-WOOD-001, R-MACH-001). */
struct LibraryStock : StockFacts {
    QString link;  ///< A page with the source; empty for none.
    QString owner; ///< Whose word counts for the sizes: `builtIn`, `space` or `mine`.
    StockTexts mm, in;
    /** What counts again when the owner's word is taken away. */
    struct Below {
        StockSize actual;
        StockTexts mm, in;
    };
    std::optional<Below> below;
    bool isInches = false; ///< Whether it is sold by inches.
    QList<Alloy> alloys;   ///< Empty for wood.

    /** Whether this ID is that of the stock, or of the stock in one of its alloys. */
    bool isKnownAs(const QString &id) const;
    /** What the command use_stock takes for the stock with this ID, in the alloy that the ID names. */
    QJsonObject wanted(const QString &id) const;
    /** The sizes in the units of the project. */
    const StockTexts &texts(const Project &project) const;
    /** The shelf that its card is on (SCR-WOOD-01 E1). */
    QString shelf() const;
    /** Whether its name, size, material or alloys, or `more`, have every word of a search; "1/4 x 2" is one word, however it is typed. */
    bool hasWords(const QString &search, const QString &more = {}) const;

    static LibraryStock from(const QJsonObject &read);
};

/** A stock that the project uses, with its own copy of the sizes (R-WOOD-002). */
struct ProjectStock : StockFacts {
    StockTexts rough;              ///< As it is bought.
    StockSize original;            ///< The sizes of the library when the project took it.
    std::optional<StockTexts> was; ///< The sizes before they were changed in this project.
    QString milledKind;            ///< `thickness` or `square`; empty when it is not milled.
    QString milledFormula, milledText, milledProblem;
    QStringList parts; ///< The IDs of the parts that are of it.

    static ProjectStock from(const QJsonObject &read);
};

/** The stocks of a project: that of the project first. */
struct ProjectStocks {
    QString project; ///< The ID of the project stock; empty for none.
    QString next;    ///< The ID of the stock for the parts drawn next.
    QString laid;    ///< The ID of the board that lies at the origin and is no part.
    QList<ProjectStock> all;

    /** The stock with this ID; null when the project does not use it. */
    const ProjectStock *find(const QString &id) const;
};

/** Reads the stocks of a project. */
ProjectStocks readStocks(const Project &project);

/** The stock that a new part is made of: the one for the parts drawn next, else that of the project, if it is a sheet or a board as asked. */
const ProjectStock *stockFor(const ProjectStocks &stocks, bool sheet);

/** Whether the project shows its lengths in millimetres. */
bool usesMillimetres(const Project &project);
/** A length as the project shows it, with its unit. */
QString lengthWords(const Project &project, double millimetres);

/** The true size, which stands under every name: "actual 23/32 in · 48 × 96" (R-WOOD-001 C7, UXR-WOOD-001 C2). */
QString actualLine(const StockFacts &stock, const StockTexts &texts);
/** What the pointer on a stock says: "Sold as 3/4 in, really 23/32 in", and with decimals when that is more exact. */
QString soldAs(const StockFacts &stock, const StockTexts &texts);
