/**
 * @file
 * Every variant side by side in the 3D view, SCR-PARAM-03.E4 (R-PRM-015 C6).
 */
#pragma once

#include "renderer.h"
#include "view_layer.h"
#include "viewport.h"

#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>

#include <map>
#include <memory>
#include <optional>
#include <string>

class VariantPictures;

/**
 * Shows the variants that VariantPictures built in place of the model, in the order of the table, along the X axis a tenth of the
 * widest apart, each with its name under it; one that does not build in red, as far as its last good steps go. The model can be
 * changed meanwhile: the variants follow once they are built again. Switching it off brings the view back to where it was.
 */
class VariantsShow : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** How far apart the variants stand, as a part of the widest one (C6). */
    static constexpr double GAP = 0.1;

    VariantsShow(Viewport &viewport, VariantPictures &pictures, QObject *parent = nullptr);
    ~VariantsShow() override;

    void setShowing(bool shows);
    bool isShowing() const { return m_showing; }
    /** The names under the variants, from the left. */
    const QStringList &names() const { return m_names; }

    void draw(render::View &view, const ViewColours &colours) override;

private:
    /** A name under a variant, where it stands. */
    struct Name {
        QString text;
        render::Vec3 at;
    };
    void build();

    Viewport &m_viewport;
    VariantPictures &m_pictures;
    bool m_showing = false;
    std::optional<Viewport::Place> m_before;
    QStringList m_names;
    std::vector<Name> m_places;
    QSet<QString> m_failed; ///< The bodies of the scene that are red.
    std::map<QString, std::shared_ptr<render::Image>> m_labels;
    double m_ratio = 0;
};
