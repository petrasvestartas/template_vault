#include "src/templates/vault/vault_surfaces.h"

namespace wood_vault {

namespace {

// ═══════════════════════════════════════════════════════════════════════════
// Arcs
// ═══════════════════════════════════════════════════════════════════════════

/// A section of rational quadratic circle arcs, its control points in x (across or radius) and z (up).
struct ArcSection {
    std::vector<Point> points; // Two per arc and one more, the arcs meeting on the shared ones.
    std::vector<double> weights; // 1 on the arc ends, the cosine of half the arc angle between them.
};

/// The arc from the springing (half, 0) up to the apex over x = 0, on the circle of radius centred at (half - radius, 0).
ArcSection to_rise(double half, double radius) {

    const double apex_angle = std::acos((radius - half) / radius);
    const double apex = radius * std::sin(apex_angle);
    const double corner = apex - (radius - half) * half / apex;

    ArcSection rise;
    rise.points = {Point(half, 0.0, 0.0), Point(half, 0.0, corner), Point(0.0, 0.0, apex)};
    rise.weights = {1.0, std::cos(0.5 * apex_angle), 1.0};
    return rise;
}

/// The arch of two rises meeting at the apex, from x = half to x = -half: a semicircle when radius is half.
ArcSection to_pointed(double half, double radius) {

    const ArcSection rise = to_rise(half, radius);

    ArcSection arch = rise;
    for (int i = 1; i >= 0; i--) {
        arch.points.push_back(Point(-rise.points[i][0], 0.0, rise.points[i][2]));
        arch.weights.push_back(rise.weights[i]);
    }
    return arch;
}

/// The distinct knots 0, 1, ... and their multiplicities, 3 at the ends and 2 between, of count control points of arcs.
std::pair<std::vector<double>, std::vector<int>> arc_knots(size_t count) {

    const int arcs = static_cast<int>(count - 1) / 2;
    std::vector<double> knots;
    std::vector<int> mults;
    for (int k = 0; k <= arcs; k++) {
        knots.push_back(static_cast<double>(k));
        mults.push_back(k == 0 || k == arcs ? 3 : 2);
    }
    return {knots, mults};
}

// ═══════════════════════════════════════════════════════════════════════════
// Surfaces
// ═══════════════════════════════════════════════════════════════════════════

/// The ruled surface between two copies of one arc section: straight along u from first to second, arcs along v, so
/// a section that ends in one point (the cloister crown) is a singular v side the viewer meshes as a pole.
NurbsSurface to_ruled(const std::vector<Point>& first, const std::vector<Point>& second, const std::vector<double>& weights) {

    std::vector<std::vector<Point>> points;
    std::vector<std::vector<double>> rows;
    for (size_t i = 0; i < weights.size(); i++) {
        points.push_back({first[i], second[i]});
        rows.push_back({weights[i], weights[i]});
    }

    const std::pair<std::vector<double>, std::vector<int>> knots = arc_knots(weights.size());
    return NurbsSurface::create_from_parameters(points, rows, {0.0, 1.0}, knots.first, {2, 2}, knots.second, 1, 2);
}

/// The profile (x the distance from the vertical axis through axis, z up) revolved a quarter turn from +x to +y: around
/// along u, the profile along v, so its ends on the axis (the dome pole, the conoid foot) are singular v sides.
NurbsSurface to_revolved(const ArcSection& profile, const Point& axis) {

    const double diagonal = std::sqrt(0.5);
    const std::array<double, 3> turn_x = {1.0, 1.0, 0.0};
    const std::array<double, 3> turn_y = {0.0, 1.0, 1.0};
    const std::array<double, 3> turn_weights = {1.0, diagonal, 1.0};

    std::vector<std::vector<Point>> points(profile.points.size());
    std::vector<std::vector<double>> weights(profile.points.size());
    for (size_t i = 0; i < profile.points.size(); i++) {
        for (size_t j = 0; j < 3; j++) {
            const double radius = profile.points[i][0];
            points[i].push_back(Point(axis[0] + radius * turn_x[j], axis[1] + radius * turn_y[j], profile.points[i][2]));
            weights[i].push_back(profile.weights[i] * turn_weights[j]);
        }
    }

    const std::pair<std::vector<double>, std::vector<int>> knots = arc_knots(profile.points.size());
    return NurbsSurface::create_from_parameters(points, weights, {0.0, 1.0}, knots.first, {3, 3}, knots.second, 2, 2);
}

/// The surface and its copies turned a quarter, a half and three quarters of a turn about z, one per side or corner.
std::array<NurbsSurface, 4> to_quarters(const NurbsSurface& surface) {

    std::array<NurbsSurface, 4> quarters;
    for (int k = 0; k < 4; k++)
        quarters[k] = surface.transformed(Xform::rotation_z(90.0 * k, true));
    return quarters;
}

/// The eight half webs of two crossing barrels of the section across y: the web on +x ruled from the diagonals x = |y| to its
/// wall x = half, split at the crown into the half from the right springing and the half from the left, so no patch bends
/// over the crease a pointed crown makes; then the next side's two, turned a quarter turn about z.
std::array<NurbsSurface, 8> to_groined(const ArcSection& section, double half) {

    std::array<NurbsSurface, 8> webs;
    for (size_t h = 0; h < 2; h++) {
        std::vector<Point> diagonal;
        std::vector<Point> wall;
        std::vector<double> weights;
        for (size_t i = 2 * h; i <= 2 * h + 2; i++) {
            const Point& point = section.points[i];
            diagonal.push_back(Point(std::abs(point[0]), point[0], point[2]));
            wall.push_back(Point(half, point[0], point[2]));
            weights.push_back(section.weights[i]);
        }
        const std::array<NurbsSurface, 4> sides = to_quarters(to_ruled(diagonal, wall, weights));
        for (size_t k = 0; k < 4; k++)
            webs[2 * k + h] = sides[k];
    }
    return webs;
}

}

// ═══════════════════════════════════════════════════════════════════════════
// Constructor
// ═══════════════════════════════════════════════════════════════════════════
VaultSurfaces::VaultSurfaces(const VaultSurfacesGuide& guide, const std::string& name)
    : WoodSession(name), guide(guide) {

    // barrel: the semicircle across x swept along y
    const NurbsSurface barrel = compute_barrel();
    _barrel = barrel;
    add_surfaces({barrel}, "barrel", 0);

    // groin: two semicircular barrels crossing, a web per side between the diagonals
    const std::array<NurbsSurface, 8> groin = compute_groin();
    _groin = groin;
    add_surfaces({groin.begin(), groin.end()}, "groin", 1);

    // cross: two pointed barrels crossing, a web per side between the diagonals
    const std::array<NurbsSurface, 8> cross = compute_cross();
    _cross = cross;
    add_surfaces({cross.begin(), cross.end()}, "cross", 2);

    // cloister: a web per wall rising to the crown, meeting its neighbours on the diagonals
    const std::array<NurbsSurface, 4> cloister = compute_cloister();
    _cloister = cloister;
    add_surfaces({cloister.begin(), cloister.end()}, "cloister", 3);

    // dome: the hemisphere on the circle inscribed in the bay, a quarter per quadrant
    const std::array<NurbsSurface, 4> dome = compute_dome();
    _dome = dome;
    add_surfaces({dome.begin(), dome.end()}, "dome", 4);

    // fan: a conoid from every corner, touching its neighbours at the middle of the walls
    const std::array<NurbsSurface, 4> fan = compute_fan();
    _fan = fan;
    add_surfaces({fan.begin(), fan.end()}, "fan", 5);

    // spandrel: the flat centre of the fan vault between the tops of its conoids
    BRep spandrel = compute_spandrel();
    spandrel.name = "fan_spandrel";
    spandrel.surfacecolor = WoodElement::MEMBER_COLOR;
    _spandrel = spandrel;
    add_brep(spandrel.transformed(cell(5)), group_named("fan"));
}

// ═══════════════════════════════════════════════════════════════════════════
// Getters
// ═══════════════════════════════════════════════════════════════════════════
const NurbsSurface& VaultSurfaces::barrel() const {
    return _barrel;
}

const std::array<NurbsSurface, 8>& VaultSurfaces::groin() const {
    return _groin;
}

const std::array<NurbsSurface, 8>& VaultSurfaces::cross() const {
    return _cross;
}

const std::array<NurbsSurface, 4>& VaultSurfaces::cloister() const {
    return _cloister;
}

const std::array<NurbsSurface, 4>& VaultSurfaces::dome() const {
    return _dome;
}

const std::array<NurbsSurface, 4>& VaultSurfaces::fan() const {
    return _fan;
}

const BRep& VaultSurfaces::spandrel() const {
    return _spandrel;
}

// ═══════════════════════════════════════════════════════════════════════════
// Vaults
// ═══════════════════════════════════════════════════════════════════════════
NurbsSurface VaultSurfaces::compute_barrel() const {

    const double half = 0.5 * guide.span;
    const ArcSection section = to_pointed(half, half);

    std::vector<Point> front;
    std::vector<Point> back;
    for (const Point& point : section.points) {
        front.push_back(Point(point[0], -half, point[2]));
        back.push_back(Point(point[0], half, point[2]));
    }
    return to_ruled(front, back, section.weights);
}

std::array<NurbsSurface, 8> VaultSurfaces::compute_groin() const {

    const double half = 0.5 * guide.span;
    return to_groined(to_pointed(half, half), half);
}

std::array<NurbsSurface, 8> VaultSurfaces::compute_cross() const {

    const double half = 0.5 * guide.span;
    return to_groined(to_pointed(half, guide.pointed_radius), half);
}

std::array<NurbsSurface, 4> VaultSurfaces::compute_cloister() const {

    const double half = 0.5 * guide.span;
    const ArcSection rise = to_rise(half, half);

    std::vector<Point> right;
    std::vector<Point> left;
    for (const Point& point : rise.points) {
        right.push_back(Point(point[0], -point[0], point[2]));
        left.push_back(Point(point[0], point[0], point[2]));
    }

    return to_quarters(to_ruled(right, left, rise.weights));
}

std::array<NurbsSurface, 4> VaultSurfaces::compute_dome() const {

    // a leaf: the quarter circle revolved a quarter turn about the horizontal x axis, from +y up to +z, its pole on the
    // springing at x = half: the quarter about z turned a third of a turn about (1, 1, 1), x to y, y to z, z to x
    const double half = 0.5 * guide.span;
    const NurbsSurface leaf = to_revolved(to_rise(half, half), Point(0.0, 0.0, 0.0)).transformed(
        Xform::rotation(Vector(1.0, 1.0, 1.0), 120.0, true)
    );

    // the other three: the leaf turned on over the crown to -y, and both turned half a turn about z to -x
    const NurbsSurface over = leaf.transformed(Xform::rotation_x(90.0, true));
    return {leaf, over, leaf.transformed(Xform::rotation_z(180.0, true)), over.transformed(Xform::rotation_z(180.0, true))};
}

std::array<NurbsSurface, 4> VaultSurfaces::compute_fan() const {

    // the rib from the corner, vertical at the springing and level at the crown height half
    const double half = 0.5 * guide.span;
    ArcSection rib;
    rib.points = {Point(0.0, 0.0, 0.0), Point(0.0, 0.0, half), Point(half, 0.0, half)};
    rib.weights = {1.0, std::sqrt(0.5), 1.0};

    return to_quarters(to_revolved(rib, Point(-half, -half, 0.0)));
}

BRep VaultSurfaces::compute_spandrel() const {

    // the conoid tops are quarter circles of radius half about the corners, from the middle of one wall to the next;
    // the tangents at both ends of each meet at the centre, its control point
    const double half = 0.5 * guide.span;
    const Point centre(0.0, 0.0, half);
    const std::vector<Point> points = {
        Point(0.0, -half, half), centre, Point(half, 0.0, half), centre, Point(0.0, half, half),
        centre, Point(-half, 0.0, half), centre, Point(0.0, -half, half),
    };
    const double diagonal = std::sqrt(0.5);
    const std::vector<double> weights = {1.0, diagonal, 1.0, diagonal, 1.0, diagonal, 1.0, diagonal, 1.0};

    const std::pair<std::vector<double>, std::vector<int>> knots = arc_knots(points.size());
    const NurbsCurve boundary = NurbsCurve::create_from_parameters(points, weights, knots.first, knots.second, 2);
    return BRep::from_nurbscurves({boundary});
}

// ═══════════════════════════════════════════════════════════════════════════
// Grid
// ═══════════════════════════════════════════════════════════════════════════
Xform VaultSurfaces::cell(int index) const {

    const double pitch = guide.span + guide.gap;
    const double column = static_cast<double>(index % 3) - 1.0;
    const double row = 0.5 - static_cast<double>(index / 3);
    return Xform::translation(column * pitch, row * pitch, 0.0);
}

void VaultSurfaces::add_surfaces(const std::vector<NurbsSurface>& surfaces, const std::string& group, int index) {

    const std::shared_ptr<TreeNode> node = group_named(group);
    for (size_t i = 0; i < surfaces.size(); i++) {
        NurbsSurface placed = surfaces[i].transformed(cell(index));
        placed.name = fmt::format("{}_{}", group, i);
        placed.facecolors = {WoodElement::MEMBER_COLOR};
        add_nurbssurface(placed, node);
    }
}

}
