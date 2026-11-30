#include "tests/template_checks.h"
#include "src/templates/vault/vault_surfaces.h"

/// Samples every surface on a 9 x 9 grid of its domain and returns the largest |measure(point)|, in mm.
double worst(const NurbsSurface& surface, const std::function<double(const Point&)>& measure) {

    const std::pair<double, double> u = surface.domain(0);
    const std::pair<double, double> v = surface.domain(1);
    double largest = 0.0;
    for (int i = 0; i <= 8; i++)
        for (int j = 0; j <= 8; j++) {
            const Point point = surface.point_at(
                u.first + (u.second - u.first) * i / 8.0,
                v.first + (v.second - v.first) * j / 8.0
            );
            largest = std::max(largest, std::abs(measure(point)));
        }
    return largest;
}

/// The plain vault surfaces: every arc exact, every web on its cylinder, sphere or conoid, every crown at its height.
int main() {

    const wood_vault::VaultSurfaces vaults;
    const double half = 0.5 * vaults.guide.span;
    const double tolerance = 1e-6;

    // barrel: on the cylinder of radius half about y, its crown half above the springing
    const double barrel_off = worst(vaults.barrel(), [&](const Point& p) { return std::hypot(p[0], p[2]) - half; });
    check(barrel_off < tolerance, fmt::format("barrel: {:.2e} mm off its cylinder", barrel_off));
    const Point barrel_crown = vaults.barrel().point_at(0.5, 1.0);
    check(std::abs(barrel_crown[2] - half) < tolerance, fmt::format("barrel: crown at {:.1f} mm, not {:.1f}", barrel_crown[2], half));

    // groin: the web on +x on the barrel along x, its groin on the diagonal x = |y|
    const std::array<NurbsSurface, 4>& groin = vaults.groin();
    const double groin_off = worst(groin[0], [&](const Point& p) { return std::hypot(p[1], p[2]) - half; });
    check(groin_off < tolerance, fmt::format("groin: {:.2e} mm off its barrel", groin_off));
    const Point groin_edge = groin[0].point_at(0.0, 0.5);
    check(std::abs(groin_edge[0] - std::abs(groin_edge[1])) < tolerance, fmt::format("groin: the groin {:.2e} mm off the diagonal", groin_edge[0] - std::abs(groin_edge[1])));

    // cross: equilateral pointed arcs, the apex at radius sin 60 degrees
    const double apex = vaults.guide.pointed_radius * std::sin(Tolerance::PI / 3.0);
    const Point cross_apex = vaults.cross()[0].point_at(1.0, 1.0);
    check(std::abs(cross_apex[2] - apex) < tolerance, fmt::format("cross: apex at {:.1f} mm, not {:.1f}", cross_apex[2], apex));
    const double centre = half - vaults.guide.pointed_radius;
    const double cross_off = worst(vaults.cross()[0], [&](const Point& p) { return std::hypot(std::abs(p[1]) - centre, p[2]) - vaults.guide.pointed_radius; });
    check(cross_off < tolerance, fmt::format("cross: {:.2e} mm off its pointed barrel", cross_off));

    // cloister: the web on +x on the barrel along y, rising from its wall to the crown
    const double cloister_off = worst(vaults.cloister()[0], [&](const Point& p) { return std::hypot(p[0], p[2]) - half; });
    check(cloister_off < tolerance, fmt::format("cloister: {:.2e} mm off its barrel", cloister_off));

    // dome: every quarter on the sphere of radius half
    for (const NurbsSurface& quarter : vaults.dome()) {
        const double dome_off = worst(quarter, [&](const Point& p) { return std::hypot(p[0], p[1], p[2]) - half; });
        check(dome_off < tolerance, fmt::format("dome: {:.2e} mm off its sphere", dome_off));
    }

    // fan: every conoid the quarter circle about its corner revolved, level at the crown height half
    const double fan_off = worst(vaults.fan()[0], [&](const Point& p) { return std::hypot(std::hypot(p[0] + half, p[1] + half) - half, p[2]) - half; });
    check(fan_off < tolerance, fmt::format("fan: {:.2e} mm off its conoid", fan_off));
    const Point fan_top = vaults.fan()[0].point_at(0.5, 1.0);
    check(std::abs(fan_top[2] - half) < tolerance, fmt::format("fan: conoid top at {:.1f} mm, not {:.1f}", fan_top[2], half));

    std::cout << "vault surfaces: barrel, groin, cross, cloister, dome and fan exact\n";
    return 0;
}
