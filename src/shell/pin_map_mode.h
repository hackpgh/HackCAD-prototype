/**
 * @file
 * The tool Pin map: which pin of the controller does what (SCR-ELEC-07, R-ELEC-032, R-ELEC-033).
 */
#pragma once

#include "apart_reader.h"
#include "circuit_tool.h"

#include <functional>
#include <utility>

class PinMapPanel;

/** Shows the pins of a controller under the view, changes what they are wired to, and saves them as an Arduino header. */
class PinMapMode : public CircuitTool {
    Q_OBJECT
public:
    explicit PinMapMode(const ModeHost &host);

    PinMapPanel &panel() const { return *m_panel; }
    bool isReading() const { return awaits() || m_reader.isRunning(); }

    std::optional<QString> hint() const override;
    void projectStarted() override;

    /** What asks where to save the header, from now on; for tests. It is given the name of the file; an empty path is Cancel. */
    void setAsk(std::function<QString(const QString &file)> ask) { m_ask = std::move(ask); }

protected:
    void read() override;
    void turned(bool isOpen) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    PinMapMode(const ModeHost &host, PinMapPanel *panel);
    void take(const QJsonObject &map);
    void showRow();
    void wire(const QString &part);
    void connectPart(const QString &pin);
    void saveHeader();
    QJsonObject chosen() const;
    /** The header of the controller that is shown. */
    QJsonObject header() const;

    PinMapPanel *m_panel;
    std::function<QString(const QString &file)> m_ask;
    QJsonObject m_map;
    QString m_controller, m_chosen; ///< Its designator, and the ID of the chosen pin, which keeps its place when the map is read again.
    ApartReader m_reader;           ///< Last, as it delivers to what is above.
};
