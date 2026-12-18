// © Joseph Cameron - MIT License

#include <jfc/catch.hpp>

#include <gdk/graphics/exception.h>
#include <gdk/graphics/ext/wide_projection.h>

#include <array>
#include <cmath>
#include <limits>
#include <vector>

using namespace gdk::graphics;
using namespace gdk::graphics::ext;

namespace {
    using kind = wide_projection::kind;

    constexpr float PI = 3.14159265358979f;
    constexpr float DEGREE = PI / 180;
    constexpr float CLOSE = 1e-4f;

    [[nodiscard]] float degrees(const float aDegrees) { return aDegrees * DEGREE; }

    [[nodiscard]] float angle_from_ahead(const vector3_type &aDirection) {
        return std::atan2(std::hypot(aDirection.x, aDirection.y), -aDirection.z);
    }

    [[nodiscard]] vector3_type at_angles(const float aAzimuth, const float aElevation) {
        return {std::sin(aAzimuth) * std::cos(aElevation), std::sin(aElevation),
            -std::cos(aAzimuth) * std::cos(aElevation)};
    }

    struct sample final {
        kind of;
        float field_of_view;
        float panini_distance;
    };

    [[nodiscard]] std::vector<sample> samples() {
        return {
            {kind::rectilinear, degrees(30), 1},
            {kind::rectilinear, degrees(90), 1},
            {kind::rectilinear, degrees(170), 1},
            {kind::panini, degrees(30), 1},
            {kind::panini, degrees(150), 1},
            {kind::panini, degrees(260), 1},
            {kind::panini, degrees(120), 0},
            {kind::panini, degrees(120), 0.5f},
            {kind::panini, degrees(200), 2},
            {kind::stereographic, degrees(30), 1},
            {kind::stereographic, degrees(170), 1},
            {kind::stereographic, degrees(300), 1},
            {kind::equidistant, degrees(30), 1},
            {kind::equidistant, degrees(180), 1},
            {kind::equidistant, 2 * PI, 1},
        };
    }

    [[nodiscard]] wide_projection made(const sample &aSample, const float aAspectRatio) {
        return wide_projection(aSample.of, aSample.field_of_view, aAspectRatio,
            {.panini_distance = aSample.panini_distance});
    }

    [[nodiscard]] vector2_type point_of(const wide_projection &aProjection, const vector3_type &aDirection) {
        const auto point = aProjection.picture_point_of(aDirection);

        REQUIRE(point);

        return *point;
    }

    [[nodiscard]] vector3_type direction_at(const wide_projection &aProjection, const vector2_type &aPoint) {
        const auto direction = aProjection.direction_at(aPoint);

        REQUIRE(direction);

        return *direction;
    }
}

TEST_CASE("a wide_projection's picture points and directions are each other's inverse",
    "[gdk::graphics::ext::wide_projection]") {
    for (const auto &s : samples()) {
        for (const auto aspectRatio : {0.5f, 1.f, 16.f / 9, 32.f / 9}) {
            const auto subject = made(s, aspectRatio);

            for (int column = -4; column <= 4; ++column) for (int row = -4; row <= 4; ++row) {
                const vector2_type point(column / 4.f, row / 4.f);

                const auto direction = subject.direction_at(point);

                if (!direction || angle_from_ahead(*direction) > PI - 1e-3f) continue;

                CHECK(direction->length() == Approx(1).margin(CLOSE));

                const auto back = point_of(subject, *direction);

                CHECK(back.x == Approx(point.x).margin(CLOSE));
                CHECK(back.y == Approx(point.y).margin(CLOSE));
            }
        }
    }
}

TEST_CASE("a wide_projection's field of view is across the picture through its middle",
    "[gdk::graphics::ext::wide_projection]") {
    for (const auto &s : samples()) {
        const auto subject = made(s, 16.f / 9);

        REQUIRE(subject.horizontal_field_of_view() == s.field_of_view);

        const auto ahead = direction_at(subject, {0, 0});

        CHECK(ahead.x == Approx(0).margin(CLOSE));
        CHECK(ahead.y == Approx(0).margin(CLOSE));
        CHECK(ahead.z == Approx(-1).margin(CLOSE));

        for (const auto side : {-1.f, 1.f}) {
            const auto edge = direction_at(subject, {side, 0});

            CHECK(angle_from_ahead(edge) == Approx(s.field_of_view / 2).margin(CLOSE));
            CHECK(edge.y == Approx(0).margin(CLOSE));
            CHECK(std::signbit(edge.x) == std::signbit(side * std::sin(s.field_of_view / 2)));
        }
    }
}

TEST_CASE("a wide_projection's pixels are square at the picture's middle whatever its aspect ratio",
    "[gdk::graphics::ext::wide_projection]") {
    for (const auto &s : samples()) {
        for (const auto aspectRatio : {0.5f, 1.f, 16.f / 9, 32.f / 9}) {
            const auto subject = made(s, aspectRatio);

            const auto step = 1e-3f;

            const auto across = angle_from_ahead(direction_at(subject, {step, 0}));
            const auto up = angle_from_ahead(direction_at(subject, {0, step * aspectRatio}));

            CHECK(up == Approx(across).epsilon(1e-2));
        }
    }
}

TEST_CASE("a rectilinear wide_projection is a camera's perspective", "[gdk::graphics::ext::wide_projection]") {
    const auto fieldOfView = degrees(100);
    const auto aspectRatio = 16.f / 9;
    const wide_projection subject(kind::rectilinear, fieldOfView, aspectRatio, {});

    const auto halfWidth = std::tan(fieldOfView / 2);

    for (const auto &direction : {vector3_type(0.3f, -0.2f, -1), vector3_type(-2, 1, -1), vector3_type(5, 4, -0.5f)}) {
        const auto point = point_of(subject, direction);

        CHECK(point.x == Approx(direction.x / -direction.z / halfWidth).margin(CLOSE));
        CHECK(point.y == Approx(direction.y / -direction.z / halfWidth * aspectRatio).margin(CLOSE));
    }

    SECTION("a straight line stays straight") {
        const vector3_type start(-3, 1, -1), end(2, -0.5f, -4);

        const auto first = point_of(subject, start), last = point_of(subject, end);

        for (const auto along : {0.25f, 0.5f, 0.75f}) {
            const auto between = point_of(subject, start + (end - start) * along);

            CHECK((between - first).cross_product(last - first) == Approx(0).margin(CLOSE));
        }
    }
}

TEST_CASE("a panini wide_projection keeps upright lines and lines through the middle straight",
    "[gdk::graphics::ext::wide_projection]") {
    const auto each_distance = [](const auto &aCheck) {
        for (const auto distance : {0.5f, 1.f, 2.f})
            aCheck(wide_projection(kind::panini, degrees(160), 16.f / 9, {.panini_distance = distance}));
    };

    SECTION("an upright line is one column") {
        each_distance([](const wide_projection &aSubject) {
            const auto foot = point_of(aSubject, {2, 0, -1});

            for (const auto height : {-3.f, -0.5f, 0.7f, 4.f})
                CHECK(point_of(aSubject, {2, height, -1}).x == Approx(foot.x).margin(CLOSE));
        });
    }

    SECTION("a line through the middle stays a line through the middle") {
        each_distance([](const wide_projection &aSubject) {
            for (const auto azimuth : {degrees(10), degrees(45), degrees(70)}) {
                const auto direction = at_angles(azimuth, degrees(20));
                const auto first = point_of(aSubject, direction);

                for (const auto scale : {0.3f, 0.8f, 1.6f}) {
                    const auto point = point_of(aSubject, {direction.x * scale, direction.y * scale, direction.z});

                    CHECK(point.cross_product(first) == Approx(0).margin(CLOSE));
                }
            }
        });
    }

    SECTION("at distance 0 it is rectilinear") {
        const wide_projection panini(kind::panini, degrees(120), 16.f / 9, {.panini_distance = 0});
        const wide_projection rectilinear(kind::rectilinear, degrees(120), 16.f / 9, {});

        for (const auto &direction : {vector3_type(0.3f, -0.2f, -1), vector3_type(-1, 0.6f, -1)}) {
            const auto a = point_of(panini, direction), b = point_of(rectilinear, direction);

            CHECK(a.x == Approx(b.x).margin(CLOSE));
            CHECK(a.y == Approx(b.y).margin(CLOSE));
        }
    }

    SECTION("at distance 1 it is stereographic along the horizon") {
        const wide_projection panini(kind::panini, degrees(200), 16.f / 9, {});
        const wide_projection stereographic(kind::stereographic, degrees(200), 16.f / 9, {});

        for (const auto azimuth : {degrees(-80), degrees(30), degrees(95)}) {
            const auto a = point_of(panini, at_angles(azimuth, 0)), b = point_of(stereographic, at_angles(azimuth, 0));

            CHECK(a.x == Approx(b.x).margin(CLOSE));
            CHECK(a.y == Approx(0).margin(CLOSE));
        }
    }
}

TEST_CASE("a stereographic wide_projection keeps the angles of small shapes",
    "[gdk::graphics::ext::wide_projection]") {
    const auto aspectRatio = 16.f / 9;
    const wide_projection subject(kind::stereographic, degrees(220), aspectRatio, {});

    for (const auto &centre : {at_angles(degrees(60), degrees(30)), at_angles(degrees(-100), degrees(-15))}) {
        const auto east = vector3_type(0, 1, 0).cross_product(centre).normal();
        const auto north = centre.cross_product(east).normal();
        const auto small = 1e-3f;

        const auto middle = point_of(subject, centre);
        auto toEast = point_of(subject, centre + east * small) - middle;
        auto toNorth = point_of(subject, centre + north * small) - middle;

        toEast.y /= aspectRatio;
        toNorth.y /= aspectRatio;

        CHECK(toEast.length() == Approx(toNorth.length()).epsilon(1e-2));
        CHECK(toEast.dot_product(toNorth) == Approx(0).margin(toEast.length() * toNorth.length() * 1e-2f));
    }
}

TEST_CASE("an equidistant wide_projection's distance from the middle is the angle from ahead",
    "[gdk::graphics::ext::wide_projection]") {
    const auto fieldOfView = degrees(240);
    const auto aspectRatio = 16.f / 9;
    const wide_projection subject(kind::equidistant, fieldOfView, aspectRatio, {});

    for (const auto &point : {vector2_type(0.25f, 0), vector2_type(-0.5f, 0.5f), vector2_type(0.9f, -0.8f)}) {
        const auto planeDistance = std::hypot(point.x, point.y / aspectRatio);

        CHECK(angle_from_ahead(direction_at(subject, point)) == Approx(planeDistance * fieldOfView / 2).margin(CLOSE));
    }

    SECTION("past straight behind it shows nothing") {
        const wide_projection square(kind::equidistant, degrees(300), 1, {});

        REQUIRE(square.direction_at({1, 1}) == std::nullopt);
        REQUIRE(square.reach() == Approx(PI));
    }

    SECTION("at 360° its sides are straight behind") {
        const wide_projection whole(kind::equidistant, 2 * PI, aspectRatio, {});

        const auto behind = direction_at(whole, {1, 0});

        CHECK(behind.z == Approx(1).margin(CLOSE));
    }
}

TEST_CASE("a wide_projection places a direction beside the picture outside it",
    "[gdk::graphics::ext::wide_projection]") {
    for (const auto &s : samples()) {
        const auto subject = made(s, 16.f / 9);

        const auto beyond = std::min(s.field_of_view / 2 + degrees(5), degrees(179));

        if (beyond <= s.field_of_view / 2) continue;

        const auto point = subject.picture_point_of(at_angles(beyond, 0));

        if (!point) continue;

        CHECK(point->x > 1);
    }
}

TEST_CASE("a wide_projection has no picture point for what its kind cannot show",
    "[gdk::graphics::ext::wide_projection]") {
    SECTION("nothing has no direction") {
        for (const auto &s : samples()) CHECK(made(s, 1).picture_point_of({0, 0, 0}) == std::nullopt);
    }

    SECTION("a rectilinear view has nothing beside or behind the eye") {
        const wide_projection subject(kind::rectilinear, degrees(90), 1, {});

        CHECK(subject.picture_point_of({1, 0, 0}) == std::nullopt);
        CHECK(subject.picture_point_of({0, 0, 1}) == std::nullopt);
    }

    SECTION("a panini view has nothing straight up or down, or behind") {
        const wide_projection subject(kind::panini, degrees(90), 1, {});

        CHECK(subject.picture_point_of({0, 1, 0}) == std::nullopt);
        CHECK(subject.picture_point_of({0, -1, 0}) == std::nullopt);
        CHECK(subject.picture_point_of({0, 0, 1}) == std::nullopt);
    }

    SECTION("a stereographic view has nothing straight behind") {
        const wide_projection subject(kind::stereographic, degrees(90), 1, {});

        CHECK(subject.picture_point_of({0, 0, 1}) == std::nullopt);
        CHECK(subject.picture_point_of({0.1f, 0, 1}).has_value());
    }

    SECTION("an equidistant view has nothing straight behind, but everything else") {
        const wide_projection subject(kind::equidistant, degrees(90), 1, {});

        CHECK(subject.picture_point_of({0, 0, 1}) == std::nullopt);
        CHECK(subject.picture_point_of({0.1f, 0, 1}).has_value());
    }
}

TEST_CASE("a wide_projection's reach is the widest angle from ahead it shows",
    "[gdk::graphics::ext::wide_projection]") {
    for (const auto &s : samples()) {
        for (const auto aspectRatio : {0.5f, 1.f, 16.f / 9, 32.f / 9}) {
            const auto subject = made(s, aspectRatio);

            auto widest = 0.f;

            for (int step = 0; step <= 64; ++step) {
                const auto along = -1 + step / 32.f;

                for (const auto &point : std::array<vector2_type, 2>{{{along, 1}, {1, along}}}) {
                    if (const auto direction = subject.direction_at(point))
                        widest = std::max(widest, angle_from_ahead(*direction));
                    else
                        widest = PI;
                }
            }

            CHECK(subject.reach() == Approx(widest).margin(CLOSE));
        }
    }
}

TEST_CASE("a wide_projection refuses a view its kind cannot show", "[gdk::graphics::ext::wide_projection]") {
    const auto refused = [](const kind aKind, const float aFieldOfView, const float aAspectRatio,
        const float aPaniniDistance) {
        REQUIRE_THROWS_AS(wide_projection(aKind, aFieldOfView, aAspectRatio, {.panini_distance = aPaniniDistance}),
            exception);
    };

    const auto shown = [](const kind aKind, const float aFieldOfView, const float aPaniniDistance) {
        REQUIRE_NOTHROW(wide_projection(aKind, aFieldOfView, 1, {.panini_distance = aPaniniDistance}));
    };

    const auto nan = std::numeric_limits<float>::quiet_NaN();

    for (const auto &s : samples()) {
        refused(s.of, 0, 1, 1);
        refused(s.of, -1, 1, 1);
        refused(s.of, nan, 1, 1);
        refused(s.of, s.field_of_view, 0, 1);
        refused(s.of, s.field_of_view, nan, 1);
    }

    shown(kind::rectilinear, degrees(179), 1);
    refused(kind::rectilinear, PI, 1, 1);

    shown(kind::stereographic, degrees(359), 1);
    refused(kind::stereographic, 2 * PI, 1, 1);

    shown(kind::equidistant, 2 * PI, 1);
    refused(kind::equidistant, degrees(361), 1, 1);

    shown(kind::panini, degrees(359), 1);
    refused(kind::panini, 2 * PI, 1, 1);
    shown(kind::panini, degrees(179), 0);
    refused(kind::panini, PI, 1, 0);
    shown(kind::panini, degrees(239), 2);
    refused(kind::panini, degrees(241), 1, 2);
    shown(kind::panini, degrees(239), 0.5f);
    refused(kind::panini, degrees(241), 1, 0.5f);
    refused(kind::panini, degrees(90), 1, -0.1f);
}

TEST_CASE("a wide_projection across another field of view keeps its kind and aspect ratio",
    "[gdk::graphics::ext::wide_projection]") {
    const wide_projection wide(kind::panini, degrees(150), 16.f / 9, {.panini_distance = 0.5f});

    const auto narrower = wide.with_horizontal_field_of_view(degrees(40));
    const wide_projection made(kind::panini, degrees(40), 16.f / 9, {.panini_distance = 0.5f});

    CHECK(narrower.horizontal_field_of_view() == made.horizontal_field_of_view());
    CHECK(narrower.aspect_ratio() == made.aspect_ratio());

    for (const auto &point : {vector2_type(0.5f, 0.5f), vector2_type(-1, 0.2f), vector2_type(1, -1)}) {
        const auto a = direction_at(narrower, point), b = direction_at(made, point);

        CHECK(a.x == Approx(b.x).margin(CLOSE));
        CHECK(a.y == Approx(b.y).margin(CLOSE));
        CHECK(a.z == Approx(b.z).margin(CLOSE));
    }

    REQUIRE_THROWS_AS(wide.with_horizontal_field_of_view(2 * PI), exception);
}
