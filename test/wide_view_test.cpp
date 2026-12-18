// © Joseph Cameron - MIT License

#include <jfc/catch.hpp>

#include <gdk/graphics/exception.h>
#include <gdk/graphics/ext/wide_view.h>
#include <gdk/graphics/null_context.h>
#include <gdk/graphics/wide_view_sources.h>

#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace gdk::graphics;
using namespace gdk::graphics::ext;

namespace {
    using kind = wide_projection::kind;

    constexpr float PI = 3.14159265358979f;

    [[nodiscard]] float degrees(const float aDegrees) { return aDegrees * PI / 180; }

    [[nodiscard]] float angle_from_ahead(const vector3_type &aDirection) {
        return std::atan2(std::hypot(aDirection.x, aDirection.y), -aDirection.z);
    }

    struct example final {
        std::string name;
        wide_projection projection;
        wide_view_layout layout;
        float most_pixels_off = 1;
    };

    [[nodiscard]] std::vector<example> examples() {
        const auto wide = 16.f / 9;

        return {
            {"rectilinear 100°", wide_projection(kind::rectilinear, degrees(100), wide, {}),
                wide_view_layout::one_source},
            {"rectilinear 170°", wide_projection(kind::rectilinear, degrees(170), wide, {}),
                wide_view_layout::one_source},
            {"panini 90°", wide_projection(kind::panini, degrees(90), wide, {}), wide_view_layout::one_source},
            {"panini 110°", wide_projection(kind::panini, degrees(110), wide, {}), wide_view_layout::one_source},
            {"panini 150°", wide_projection(kind::panini, degrees(150), wide, {}), wide_view_layout::cube_faces},
            {"panini 170° tall", wide_projection(kind::panini, degrees(170), 0.75f, {}), wide_view_layout::cube_faces,
                2},
            {"stereographic 200°", wide_projection(kind::stereographic, degrees(200), wide, {}),
                wide_view_layout::cube_faces},
            {"equidistant 60°", wide_projection(kind::equidistant, degrees(60), wide, {}),
                wide_view_layout::one_source},
            {"equidistant 300°", wide_projection(kind::equidistant, degrees(300), wide, {}),
                wide_view_layout::cube_faces, 2.5f},
        };
    }

    struct reading final {
        std::size_t covering = 0;
        std::optional<vector3_type> direction;
    };

    [[nodiscard]] reading read(const std::vector<wide_view_source> &aSources, const vector2_type &aPoint) {
        reading result;

        for (const auto &source : aSources) {
            for (std::size_t i = 0; i + 2 < source.vertices.size(); i += 3) {
                const auto corner = [&](const std::size_t aCorner) {
                    return vector2_type(source.vertices[i + aCorner][0], source.vertices[i + aCorner][1]);
                };

                const auto a = corner(0), b = corner(1), c = corner(2);
                const auto area = (b - a).cross_product(c - a);
                const auto u = (c - b).cross_product(aPoint - b) / area;
                const auto v = (a - c).cross_product(aPoint - c) / area;
                const auto w = 1 - u - v;

                if (u < 0 || v < 0 || w < 0) continue;

                ++result.covering;

                const auto blend = [&](const std::size_t aComponent) {
                    return source.vertices[i][aComponent] * u + source.vertices[i + 1][aComponent] * v
                        + source.vertices[i + 2][aComponent] * w;
                };

                const auto s = blend(2), t = blend(3);

                const vector3_type onPlane((s * 2 - 1) * source.plane_half_extents.x,
                    (t * 2 - 1) * source.plane_half_extents.y, -1);

                result.direction = (source.rotation * onPlane).normal();
            }
        }

        return result;
    }

    [[nodiscard]] std::vector<vector2_type> picture_samples() {
        std::vector<vector2_type> samples;

        for (int column = 0; column < 37; ++column) for (int row = 0; row < 29; ++row)
            samples.emplace_back(-0.9931f + column * 0.05497f, -0.9883f + row * 0.07051f);

        return samples;
    }

    [[nodiscard]] std::size_t faces_shown(const std::vector<wide_view_source> &aSources) {
        std::size_t shown = 0;

        for (const auto &source : aSources) if (!source.vertices.empty()) ++shown;

        return shown;
    }
}

TEST_CASE("a wide view draws from one texture camera while one shows its projection well",
    "[gdk::graphics::ext::wide_view]") {
    for (const auto &e : examples()) {
        INFO(e.name);

        CHECK(layout_for(e.projection) == e.layout);
    }

    const wide_projection rectilinear(kind::rectilinear, degrees(170), 16.f / 9, {});

    CHECK(one_source_texels_per_pixel(rectilinear) == Approx(1).epsilon(1e-2));
}

TEST_CASE("a wide view's mesh covers each point of the picture once and reads there what its projection shows",
    "[gdk::graphics::ext::wide_view]") {
    for (const auto &e : examples()) {
        INFO(e.name);

        const auto sources = sources_for(e.projection, layout_for(e.projection), 64);

        REQUIRE(sources.size() == (e.layout == wide_view_layout::one_source ? 1 : WIDE_VIEW_CUBE_FACES));

        for (const auto &point : picture_samples()) {
            INFO(point.x << ", " << point.y);

            const auto shown = e.projection.direction_at(point);

            if (!shown || angle_from_ahead(*shown) > degrees(160)) continue;

            const auto read_there = read(sources, point);

            REQUIRE(read_there.covering == 1);

            const auto back = e.projection.picture_point_of(*read_there.direction);

            REQUIRE(back);

            const auto off = e.most_pixels_off / 960;

            CHECK(back->x == Approx(point.x).margin(off));
            CHECK(back->y == Approx(point.y).margin(off));
        }
    }
}

TEST_CASE("a wide view draws only the cube faces its picture shows", "[gdk::graphics::ext::wide_view]") {
    const auto faces = [](const wide_projection &aProjection) {
        return sources_for(aProjection, wide_view_layout::cube_faces, 64);
    };

    const auto panini = faces(wide_projection(kind::panini, degrees(150), 16.f / 9, {}));

    CHECK(faces_shown(panini) == 5);
    CHECK(panini[2].vertices.empty());

    const auto narrow = faces(wide_projection(kind::panini, degrees(150), 4, {}));

    CHECK(faces_shown(narrow) == 3);
    CHECK(narrow[4].vertices.empty());
    CHECK(narrow[5].vertices.empty());

    const auto fisheye = faces(wide_projection(kind::equidistant, degrees(300), 1, {}));

    CHECK(faces_shown(fisheye) == WIDE_VIEW_CUBE_FACES);
}

TEST_CASE("a wide view's texture cameras are sized for the picture whatever the field of view",
    "[gdk::graphics::ext::wide_view]") {
    const wide_projection panini(kind::panini, degrees(60), 16.f / 9, {});

    const auto narrow = sizes_for(panini, {1920, 1080}, 1, limits::UNRESTRICTED);

    for (const auto fieldOfView : {degrees(10), degrees(110), degrees(150), degrees(300)})
        CHECK(sizes_for(panini.with_horizontal_field_of_view(fieldOfView), {1920, 1080}, 1, limits::UNRESTRICTED)
            == narrow);

    CHECK(narrow.one_source.x > 1920);
    CHECK(narrow.one_source.y > 1080);

    SECTION("a rectilinear view's one texture camera is the picture") {
        const auto rectilinear = sizes_for(wide_projection(kind::rectilinear, degrees(90), 16.f / 9, {}),
            {1920, 1080}, 1, limits::UNRESTRICTED);

        CHECK(rectilinear.one_source.x == Approx(1920).margin(2));
        CHECK(rectilinear.one_source.y == Approx(1080).margin(2));
    }

    SECTION("the scale sizes them") {
        const auto half = sizes_for(panini, {1920, 1080}, 0.5f, limits::UNRESTRICTED);

        CHECK(half.one_source.x == Approx(narrow.one_source.x / 2).margin(1));
        CHECK(half.cube_face.x == Approx(narrow.cube_face.x / 2).margin(1));
    }

    SECTION("none is larger than the device's largest texture") {
        const auto held = sizes_for(panini, {1920, 1080}, 1, 1024);

        CHECK(held.one_source.x == 1024);
        CHECK(held.one_source.y <= 1024);
        CHECK(held.cube_face.x <= 1024);
    }
}

TEST_CASE("a wide view keeps its texture cameras in the scene it draws while it lives",
    "[gdk::graphics::ext::wide_view]") {
    const auto pContext = null_context::make();
    const auto pScene = std::static_pointer_cast<null_scene>(pContext->make_scene());

    const wide_projection narrow(kind::panini, degrees(100), 16.f / 9, {});

    {
        wide_view view(pContext, pScene, narrow, 0.1f, 100, {640, 360}, {});

        CHECK(pScene->camera_count() == 1);

        SECTION("a wide view draws from the faces it shows") {
            view.set_projection(narrow.with_horizontal_field_of_view(degrees(150)), 0.1f, 100);

            CHECK(pScene->camera_count() == 5);

            view.set_projection(narrow, 0.1f, 100);

            CHECK(pScene->camera_count() == 1);
        }

        SECTION("a zoom makes nothing once the widest has been shown") {
            view.set_projection(narrow.with_horizontal_field_of_view(degrees(170)), 0.1f, 100);

            const auto made = pContext->resources_made();

            for (const auto fieldOfView : {degrees(100), degrees(20), degrees(170), degrees(90), degrees(150)}) {
                view.set_projection(narrow.with_horizontal_field_of_view(fieldOfView), 0.1f, 100);

                CHECK(pContext->resources_made() == made);
            }
        }

        SECTION("another picture size makes them again") {
            const auto made = pContext->resources_made();

            view.set_picture_size({640, 360});

            CHECK(pContext->resources_made() == made);

            view.set_picture_size({1280, 720});

            CHECK(pContext->resources_made() > made);
            CHECK(pScene->camera_count() == 1);
        }
    }

    CHECK(pScene->camera_count() == 0);
}

TEST_CASE("a wide view needs a context and a scene", "[gdk::graphics::ext::wide_view]") {
    const wide_projection projection(kind::panini, degrees(100), 1, {});

    REQUIRE_THROWS_AS(wide_view(nullptr, null_context::make()->make_scene(), projection, 0.1f, 100, {64, 64}, {}),
        exception);
    REQUIRE_THROWS_AS(wide_view(null_context::make(), nullptr, projection, 0.1f, 100, {64, 64}, {}), exception);
}



