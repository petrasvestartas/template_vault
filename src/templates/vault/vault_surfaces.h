#pragma once
#include "src/templates/vault/vault_guide.h"

using namespace laika_cpp;
using namespace wood_session;

namespace wood_vault {

// ═══════════════════════════════════════════════════════════════════════════
// VaultSurfaces
// ═══════════════════════════════════════════════════════════════════════════

/// Six vaults over one square bay as their plain exact surfaces, side by side: barrel, groin, cross, cloister, dome
/// and fan. Every arc is a rational quadratic NURBS, so every surface is the vault itself, not an approximation.
class VaultSurfaces : public WoodSession {
public:
    const VaultSurfacesGuide guide;

    /// The six vault surfaces of the guide, each in its group, as the session named name.
    explicit VaultSurfaces(const VaultSurfacesGuide& guide = VaultSurfacesGuide(), const std::string& name = "vault_surfaces");

    /// The semicircular barrel along y, over the bay centred at the origin.
    const NurbsSurface& barrel() const;

    /// The four webs of the groin vault, two semicircular barrels crossing, one web per side from +x anticlockwise.
    const std::array<NurbsSurface, 4>& groin() const;

    /// The four webs of the cross vault, two pointed barrels crossing, one web per side from +x anticlockwise.
    const std::array<NurbsSurface, 4>& cross() const;

    /// The four webs of the cloister vault, each rising from its wall to the crown, from +x anticlockwise.
    const std::array<NurbsSurface, 4>& cloister() const;

    /// The four quarters of the hemispherical dome on the circle inscribed in the bay, from +x anticlockwise.
    const std::array<NurbsSurface, 4>& dome() const;

    /// The four conoids of the fan vault, one revolved about each corner, from (-x, -y) anticlockwise.
    const std::array<NurbsSurface, 4>& fan() const;

    /// The flat central spandrel of the fan vault between the tops of its four conoids.
    const BRep& spandrel() const;

private:
    NurbsSurface _barrel;
    std::array<NurbsSurface, 4> _groin;
    std::array<NurbsSurface, 4> _cross;
    std::array<NurbsSurface, 4> _cloister;
    std::array<NurbsSurface, 4> _dome;
    std::array<NurbsSurface, 4> _fan;
    BRep _spandrel;

    /// The semicircle across x swept along y from wall to wall.
    NurbsSurface compute_barrel() const;

    /// The semicircular section across each side, ruled from its wall to the diagonals.
    std::array<NurbsSurface, 4> compute_groin() const;

    /// The pointed section of guide.pointed_radius across each side, ruled from its wall to the diagonals.
    std::array<NurbsSurface, 4> compute_cross() const;

    /// The quarter circle from each wall to the crown, ruled between the diagonals.
    std::array<NurbsSurface, 4> compute_cloister() const;

    /// The quarter circle from the springing to the crown revolved a quarter turn per quadrant.
    std::array<NurbsSurface, 4> compute_dome() const;

    /// The quarter circle rising from each corner to the crown height revolved a quarter turn towards the bay.
    std::array<NurbsSurface, 4> compute_fan() const;

    /// The planar face at the crown height bounded by the four conoid tops.
    BRep compute_spandrel() const;

    /// The move from the bay at the origin to its cell in the grid of three columns, index row by row.
    Xform cell(int index) const;

    /// Puts the surfaces into the group named group, moved to the grid cell of the bay index.
    void add_surfaces(const std::vector<NurbsSurface>& surfaces, const std::string& group, int index);
};

}
