// © Joseph Cameron - MIT License

#include <gdk/graphics/exception.h>
#include <gdk/graphics/wide_view_sources.h>
#include <gdk/math/constants.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

using namespace gdk::graphics;
using namespace gdk::graphics::ext;

namespace {
    using real = floating_point_type;

    constexpr real PI = gdk::math::numbers::pi_v<real>;
    constexpr real MOST_TEXELS_PER_PIXEL = 3;
    constexpr real STEP = 1e-3f;
    constexpr real CENTRE_STEP = 1e-5f;
    constexpr real LEAST_AHEAD = 1e-3f;
    constexpr real NARROWEST = 1e-2f;
    constexpr real MOST_BEND_IN_A_CELL = 0.1f;
    constexpr int HALVINGS = 32;

    [[nodiscard]] real angle_from_ahead(const vector3_type &aDirection) {
        return std::atan2(std::hypot(aDirection.x, aDirection.y), -aDirection.z);
    }

    [[nodiscard]] real plane_half_width(const wide_projection &aProjection) {
        return angle_from_ahead(*aProjection.direction_at({CENTRE_STEP, 0})) / CENTRE_STEP;
    }

    [[nodiscard]] std::optional<vector2_type> one_source_point(const wide_projection &aProjection,
        const vector2_type &aPicturePoint) {
        const auto direction = aProjection.direction_at(aPicturePoint);

        if (!direction || !(-direction->z > LEAST_AHEAD)) return std::nullopt;

        return vector2_type(direction->x / -direction->z, direction->y / -direction->z);
    }

    [[nodiscard]] real largest_stretch(const vector2_type &aAcross, const vector2_type &aUp) {
        const auto sum = aAcross.length_squared() + aUp.length_squared();
        const auto determinant = aAcross.cross_product(aUp);

        return std::sqrt((sum + std::sqrt(std::max(real(0), sum * sum - 4 * determinant * determinant))) / 2);
    }

    [[nodiscard]] bool one_source_shows(const wide_projection &aProjection, const real aHorizontalFieldOfView) {
        try {
            return layout_for(aProjection.with_horizontal_field_of_view(aHorizontalFieldOfView))
                == wide_view_layout::one_source;
        }
        catch (const exception &) {
            return false;
        }
    }

    [[nodiscard]] real widest_one_source(const wide_projection &aProjection) {
        auto shown = NARROWEST, past = 2 * PI;

        for (int i = 0; i < HALVINGS; ++i) {
            const auto middle = (shown + past) / 2;

            if (one_source_shows(aProjection, middle)) shown = middle;
            else past = middle;
        }

        return shown;
    }

    [[nodiscard]] int texels(const real aCount, const std::size_t aLargestTexture) {
        const auto largest = static_cast<real>(std::min<std::size_t>(aLargestTexture,
            static_cast<std::size_t>(std::numeric_limits<int>::max() / 2)));

        return static_cast<int>(std::clamp(std::ceil(aCount), real(1), largest));
    }

    [[nodiscard]] std::array<quaternion_type, WIDE_VIEW_CUBE_FACES> cube_face_rotations() {
        const vector3_type up(0, 1, 0), right(1, 0, 0);

        return {
            quaternion_type(),
            quaternion_type::from_angle_axis(-PI / 2, up),
            quaternion_type::from_angle_axis(PI, up),
            quaternion_type::from_angle_axis(PI / 2, up),
            quaternion_type::from_angle_axis(PI / 2, right),
            quaternion_type::from_angle_axis(-PI / 2, right),
        };
    }

    [[nodiscard]] bool beside_the_picture(const std::array<vector2_type, 3> &aTriangle) {
        const auto all = [&aTriangle](const auto &aBeyond) {
            return std::all_of(aTriangle.begin(), aTriangle.end(), aBeyond);
        };

        return all([](const vector2_type &aPoint) { return aPoint.x > 1; })
            || all([](const vector2_type &aPoint) { return aPoint.x < -1; })
            || all([](const vector2_type &aPoint) { return aPoint.y > 1; })
            || all([](const vector2_type &aPoint) { return aPoint.y < -1; });
    }

    void bend(const wide_projection &aProjection, wide_view_source &aSource, const std::size_t aColumns,
        const std::size_t aRows) {
        const auto columns = std::max<std::size_t>(aColumns, 1), rows = std::max<std::size_t>(aRows, 1);

        const auto picture_point_at = [&](const vector2_type &aCoordinate) {
            const vector3_type onPlane((aCoordinate.x * 2 - 1) * aSource.plane_half_extents.x,
                (aCoordinate.y * 2 - 1) * aSource.plane_half_extents.y, -1);

            return aProjection.picture_point_of(aSource.rotation * onPlane);
        };

        std::vector<std::optional<vector2_type>> points;
        std::vector<vector2_type> coordinates;

        for (std::size_t row = 0; row <= rows; ++row) for (std::size_t column = 0; column <= columns; ++column) {
            const vector2_type coordinate(static_cast<real>(column) / columns, static_cast<real>(row) / rows);

            points.push_back(picture_point_at(coordinate));
            coordinates.push_back(coordinate);
        }

        const auto at = [columns](const std::size_t aColumn, const std::size_t aRow) {
            return aRow * (columns + 1) + aColumn;
        };

        const auto add = [&](const std::array<std::size_t, 3> &aCorners) {
            if (!std::all_of(aCorners.begin(), aCorners.end(), [&points](const auto aIndex) {
                return points[aIndex].has_value();
            })) return;

            const std::array<vector2_type, 3> triangle{*points[aCorners[0]], *points[aCorners[1]],
                *points[aCorners[2]]};

            if (!((triangle[1] - triangle[0]).cross_product(triangle[2] - triangle[0]) > 0)) return;

            if (beside_the_picture(triangle)) return;

            for (std::size_t i = 0; i < 3; ++i)
                aSource.vertices.push_back({triangle[i].x, triangle[i].y, coordinates[aCorners[i]].x,
                    coordinates[aCorners[i]].y});
        };

        const auto bends_too_much = [&](const std::array<std::size_t, 4> &aCorners) {
            if (!std::all_of(aCorners.begin(), aCorners.end(), [&points](const auto aIndex) {
                return points[aIndex].has_value();
            })) return true;

            const auto middle = picture_point_at((coordinates[aCorners[0]] + coordinates[aCorners[2]]) * real(0.5));

            if (!middle) return true;

            const auto &a = *points[aCorners[0]], &b = *points[aCorners[1]], &c = *points[aCorners[2]],
                &d = *points[aCorners[3]];

            const auto size = std::max((c - a).length(), (d - b).length());

            return (*middle - (a + b + c + d) * real(0.25)).length() > size * MOST_BEND_IN_A_CELL;
        };

        for (std::size_t row = 0; row < rows; ++row) for (std::size_t column = 0; column < columns; ++column) {
            const std::array<std::size_t, 4> cell{at(column, row), at(column + 1, row), at(column + 1, row + 1),
                at(column, row + 1)};

            if (bends_too_much(cell)) continue;

            add({cell[0], cell[1], cell[2]});
            add({cell[0], cell[2], cell[3]});
        }
    }
}

floating_point_type gdk::graphics::one_source_texels_per_pixel(const wide_projection &aProjection) {
    const auto halfWidth = plane_half_width(aProjection);
    const auto aspectRatio = aProjection.aspect_ratio();

    real most = 0;

    for (const auto &sample : {vector2_type(1, 1), vector2_type(1, 0), vector2_type(0, 1)}) {
        const auto here = one_source_point(aProjection, sample);
        const auto left = one_source_point(aProjection, sample - vector2_type(STEP, 0));
        const auto below = one_source_point(aProjection, sample - vector2_type(0, STEP));

        if (!here || !left || !below) return std::numeric_limits<real>::infinity();

        const auto across = (*here - *left) / (STEP * halfWidth);
        const auto up = (*here - *below) * (aspectRatio / (STEP * halfWidth));

        most = std::max(most, largest_stretch(across, up));
    }

    return most;
}

wide_view_layout gdk::graphics::layout_for(const wide_projection &aProjection) {
    return one_source_texels_per_pixel(aProjection) <= MOST_TEXELS_PER_PIXEL
        ? wide_view_layout::one_source
        : wide_view_layout::cube_faces;
}

wide_view_sizes gdk::graphics::sizes_for(const wide_projection &aProjection, const intvector2_type &aPictureSize,
    const floating_point_type aTexelScale, const std::size_t aLargestTexture) {
    const auto widest = aProjection.with_horizontal_field_of_view(widest_one_source(aProjection));

    const auto texelsPerRadian = static_cast<real>(aPictureSize.x) * aTexelScale / (2 * plane_half_width(widest));

    const auto corner = *one_source_point(widest, {1, 1});

    return {
        .one_source = {texels(2 * corner.x * texelsPerRadian, aLargestTexture),
            texels(2 * corner.y * texelsPerRadian, aLargestTexture)},
        .cube_face = {texels(2 * texelsPerRadian, aLargestTexture), texels(2 * texelsPerRadian, aLargestTexture)},
    };
}

std::vector<wide_view_source> gdk::graphics::sources_for(const wide_projection &aProjection,
    const wide_view_layout aLayout, const std::size_t aMeshColumns) {
    std::vector<wide_view_source> sources;

    if (aLayout == wide_view_layout::one_source) {
        const auto corner = *one_source_point(aProjection, {1, 1});

        auto &source = sources.emplace_back(wide_view_source{.rotation = {}, .plane_half_extents = corner,
            .vertices = {}});

        const auto rows = static_cast<std::size_t>(std::lround(static_cast<real>(aMeshColumns) * corner.y / corner.x));

        bend(aProjection, source, aMeshColumns, rows);

        return sources;
    }

    for (const auto &rotation : cube_face_rotations()) {
        auto &face = sources.emplace_back(wide_view_source{.rotation = rotation, .plane_half_extents = {1, 1},
            .vertices = {}});

        bend(aProjection, face, aMeshColumns, aMeshColumns);
    }

    return sources;
}
