/**
 * @file
 * The panel of a pair of gears (DLG-MOTION-01).
 */
#pragma once

#include "choice_button.h"
#include "operation_panel_parts.h"
#include "panel_status.h"
#include "tool_panel.h"
#include "widget_forwards.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <array>
#include <optional>

class GearPreview;
class LengthField;
class Project;
class QScrollArea;
class WrappedLabel;

/**
 * The ratio, how large the teeth are and where the gears stand; what whole teeth make of it is worked out by the core and shown here. It
 * keeps what somebody asked for, and nothing that follows from it: so another ratio finds its teeth again, and typed teeth their ratio.
 */
class GearPanel : public ToolPanel, public PanelStatus {
    Q_OBJECT
public:
    /** What is picked in the view: the face that both gears stand on, or the shafts of the small and of the large one. */
    enum Pick { Face, Pinion, Gear };
    struct Picked {
        QJsonObject pick; ///< As the core takes it.
        QJsonArray at;    ///< Where the face was clicked.
        QString words;
    };

    GearPanel(Project &project, QWidget *parent);

    /** Starts a new pair of 3 : 1 with teeth of medium size, for a face. */
    void begin();
    /** Starts to change a pair that is there, whose place is not picked again. */
    void change(bool isFixed);
    /** Whether the pair is a new one. */
    bool isNew() const { return m_isNew; }
    /** Whether something was asked for that the pair does not have yet. */
    bool isChanged() const { return !m_asked.isEmpty(); }
    /** Puts the focus where somebody starts. */
    void enter();
    /** Gives the parts their names of DLG-MOTION-01 while the panel is open. */
    void nameParts(bool isNamed);

    /** What the next click in the view is for. */
    Pick wanted() const { return m_wanted; }
    /** Takes what was clicked for wanted(), and goes on to the next that is missing. */
    void take(Picked picked);
    const std::optional<Picked> &picked(Pick pick) const { return m_picked[pick]; }
    /** Whether everything is picked that the gears stand on. */
    bool isPlaced() const;
    /** What add_gear_pair or edit_gear_pair takes, without the link and the sub-assembly. */
    QJsonObject arguments() const;
    /** Takes what is typed in a field that still has the focus. */
    void read();

    /** Shows what the core made of arguments(): the view `gear_plan`. */
    void show(const QJsonObject &plan);

    QDoubleSpinBox &ratio() const { return *m_ratio; }
    /** The button of a tooth size: `fine`, `medium` or `coarse`. */
    ChoiceButton &size(const QString &name) const;
    QSpinBox &teeth(Pick gear) const { return gear == Pinion ? *m_pinion : *m_gear; }
    ChoiceButton &onFace() const { return *m_onFace; }
    ChoiceButton &onShafts() const { return *m_onShafts; }
    QToolButton &more() const { return *m_more; }
    LengthField &module() const { return *m_module; }
    LengthField &backlash() const { return *m_backlash; }
    /** The offers that show, as buttons. */
    const QList<QPushButton *> &offers() const { return m_offers; }
    QString distance() const;
    /** What is said of a ratio that whole teeth do not give. */
    QString real() const;
    const GearPreview &preview() const { return *m_preview; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void ask(const QString &name, const QJsonValue &value);
    void askTeeth();
    void askModule(double module);
    void keepRatio();
    void stand(bool onShafts);
    void showPlace();
    void showSize(double module);
    void showOffers(const QJsonArray &offers);

    bool m_isNew = true, m_isFilling = false, m_isOnShafts = false;
    QJsonObject m_asked;
    std::array<int, 2> m_teeth{0, 0}; ///< Those shown last, for the one that is not typed.
    Pick m_wanted = Face;
    std::array<std::optional<Picked>, 3> m_picked;
    QDoubleSpinBox *m_ratio, *m_angle;
    QSpinBox *m_pinion, *m_gear;
    std::array<ChoiceButton *, 3> m_sizes{};
    std::array<QPushButton *, 3> m_places{};
    ChoiceButton *m_onFace, *m_onShafts;
    QLabel *m_moduleSaid, *m_least, *m_distance, *m_lock, *m_fromPrinter, *m_problem, *m_warning;
    WrappedLabel *m_real;
    LengthField *m_module, *m_backlash, *m_width;
    QToolButton *m_more, *m_follow;
    QWidget *m_place, *m_details, *m_offerRow;
    QList<QPushButton *> m_offers;
    GearPreview *m_preview;
    QFormLayout *m_form = nullptr, *m_foot = nullptr;
    QScrollArea *m_area = nullptr;
    operation_panel::NamedParts m_parts;
};
