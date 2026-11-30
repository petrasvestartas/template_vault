#include "wood_session.h"
#include "src/templates/vault/vault_surfaces.h"

using namespace laika_cpp;
using namespace wood_session;

/// Six vaults over one 6 x 6 m bay as their plain surfaces: barrel, groin, cross, cloister, dome and fan.
int main() {

    wood_vault::VaultSurfaces vaults;
    std::cout << fmt::format("vault surfaces: {} bays of {} mm\n", 6, vaults.guide.span);
    vaults.pb_dump(pb_path("live"));
    return 0;
}

/*
|||||||| DESCRIPTION ||||||||
The plain surfaces of six vault types over the same 6 x 6 m square bay, every arc an exact rational quadratic NURBS: a semicircular barrel along y; a groin vault of two semicircular barrels crossing, four webs ruled from the walls to the diagonal groins; a Gothic cross vault of two equilateral pointed barrels crossing (arcs of radius 6 m, apex 5.2 m); a cloister vault of four webs rising from the walls to the crown and meeting on the diagonals; a hemispherical dome on the inscribed circle, four revolved quarters; and a fan vault of four conoids revolved about the corners, each rib vertical at the springing and level at 3 m, around a flat central spandrel. Each vault is its own group, side by side in three columns.

|||||||| DIRECTORY ||||||||
cd wood_research/wood

|||||||| CMAKE CONFIGURE ||||||||
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

|||||||| CMAKE BUILD && RUN && CLOUDFLARE ||||||||
cmake --build build --target templates_vault_14_vault_surfaces --parallel 6 && ./build/templates_vault_14_vault_surfaces && ../bash/publish-scene.sh --target templates_vault_14_vault_surfaces

|||||||| WORKFLOW ||||||||
examples/templates_vault_14_vault_surfaces.cpp
 |
 |-- wood_vault::VaultSurfaces(VaultSurfacesGuide())     src/templates/vault/vault_surfaces.cpp
 |    |-- barrel, groin, cross, cloister, dome, fan        each in its group, a cell of the grid
 |    '-- the fan's flat spandrel                          a planar BRep face
 '-- pb_dump(pb_path("live"))                    data/output/pb/live.pb, the file the viewer watches

|||||||| VIEW ||||||||
https://petrasvestartas.github.io/laika/
*/
