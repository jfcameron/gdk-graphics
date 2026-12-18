// © Joseph Cameron - MIT License

#include <gdk/graphics/exception.h>
#include <gdk/graphics/ext/wide_projection.h>
#include <gdk/math/constants.h>

#include <algorithm>
#include <cmath>
#include <string>

using namespace gdk::graphics;
using namespace gdk::graphics::ext;

namespace {
    using real = floating_point_type;

    constexpr real PI = gdk::math::numbers::pi_v<real>;

    [[nodiscard]] std::string name_of(const wide_projection::kind aKind) {
        switch (aKind) {
            case wide_projection::kind::rectilinear: return "rectilinear";
            case wide_projection::kind::panini: return "panini";
            case wide_projection::kind::stereographic: return "stereographic";
            case wide_projection::kind::equidistant: return "equidistant";
        }

        return "?";
    }

    [[nodiscard]] real panini_widest_cosine(const real aDistance) {
        return -(aDistance > 1 ? 1 / aDistance : aDistance);
    }

    [[nodiscard]] bool half_angle_shown(const wide_projection::kind aKind, const real aHalfAngle,
        const real aPaniniDistance) {
        if (!(aHalfAngle > 0)) return false;

        switch (aKind) {
            case wide_projection::kind::rectilinear: return aHalfAngle < PI / 2;
            case wide_projection::kind::panini: return std::cos(aHalfAngle) > panini_widest_cosine(aPaniniDistance);
            case wide_projection::kind::stereographic: return aHalfAngle < PI;
            case wide_projection::kind::equidistant: return aHalfAngle <= PI;
        }

        return false;
    }

    [[nodiscard]] real plane_x_at(const wide_projection::kind aKind, const real aHalfAngle,
        const real aPaniniDistance) {
        switch (aKind) {
            case wide_projection::kind::rectilinear: return std::tan(aHalfAngle);
            case wide_projection::kind::panini:
                return (aPaniniDistance + 1) * std::sin(aHalfAngle) / (aPaniniDistance + std::cos(aHalfAngle));
            case wide_projection::kind::stereographic: return 2 * std::tan(aHalfAngle / 2);
            case wide_projection::kind::equidistant: return aHalfAngle;
        }

        return 0;
    }

    [[nodiscard]] real angle_from_ahead(const vector3_type &aUnitDirection) {
        return std::atan2(std::hypot(aUnitDirection.x, aUnitDirection.y), -aUnitDirection.z);
    }
}

wide_projection::wide_projection(const kind aKind, const floating_point_type aHorizontalFieldOfView,
    const floating_point_type aAspectRatio, const config &aConfig)
: m_Kind(aKind)
, m_HorizontalFieldOfView(aHorizontalFieldOfView)
, m_AspectRatio(aAspectRatio)
, m_PaniniDistance(aConfig.panini_distance)
, m_PlaneHalfWidth(0) {
    if (!(aAspectRatio > 0))
        throw exception("wide_projection: an aspect ratio of " + std::to_string(aAspectRatio) + " is not positive");

    if (!(m_PaniniDistance >= 0))
        throw exception("wide_projection: a panini distance of " + std::to_string(m_PaniniDistance)
            + " is negative");

    if (!half_angle_shown(aKind, aHorizontalFieldOfView / 2, m_PaniniDistance))
        throw exception("wide_projection: " + name_of(aKind) + " cannot show a horizontal field of view of "
            + std::to_string(aHorizontalFieldOfView) + " radians");

    m_PlaneHalfWidth = plane_x_at(aKind, aHorizontalFieldOfView / 2, m_PaniniDistance);
}

floating_point_type wide_projection::horizontal_field_of_view() const { return m_HorizontalFieldOfView; }

floating_point_type wide_projection::aspect_ratio() const { return m_AspectRatio; }

wide_projection wide_projection::with_horizontal_field_of_view(const floating_point_type aHorizontalFieldOfView) const {
    return wide_projection(m_Kind, aHorizontalFieldOfView, m_AspectRatio, {.panini_distance = m_PaniniDistance});
}

std::optional<vector2_type> wide_projection::picture_point_of(const vector3_type &aDirection) const {
    const auto length = aDirection.length();

    if (!(length > 0)) return std::nullopt;

    const auto plane = plane_point_of(aDirection / length);

    if (!plane) return std::nullopt;

    return vector2_type(plane->x / m_PlaneHalfWidth, plane->y * m_AspectRatio / m_PlaneHalfWidth);
}

std::optional<vector3_type> wide_projection::direction_at(const vector2_type &aPicturePoint) const {
    return direction_at_plane_point({aPicturePoint.x * m_PlaneHalfWidth,
        aPicturePoint.y * m_PlaneHalfWidth / m_AspectRatio});
}

floating_point_type wide_projection::reach() const {
    const auto corner = direction_at({1, 1});

    if (!corner) return PI;

    return std::max(angle_from_ahead(*corner), m_HorizontalFieldOfView / 2);
}

std::optional<vector2_type> wide_projection::plane_point_of(const vector3_type &aUnitDirection) const {
    const auto x = aUnitDirection.x, y = aUnitDirection.y, ahead = -aUnitDirection.z;

    switch (m_Kind) {
        case kind::rectilinear: {
            if (!(ahead > 0)) return std::nullopt;

            return vector2_type(x / ahead, y / ahead);
        }

        // Sharpless, Postle and German, "Pannini: a new projection for rendering wide angle perspective images", 2010
        case kind::panini: {
            const auto across = std::hypot(x, ahead);

            if (!(across > 0) || !(ahead / across > panini_widest_cosine(m_PaniniDistance))) return std::nullopt;

            const auto scale = (m_PaniniDistance + 1) / (m_PaniniDistance * across + ahead);

            return vector2_type(x * scale, y * scale);
        }

        case kind::stereographic: {
            if (!(1 + ahead > 0)) return std::nullopt;

            return vector2_type(2 * x / (1 + ahead), 2 * y / (1 + ahead));
        }

        case kind::equidistant: {
            const auto aside = std::hypot(x, y);

            if (!(aside > 0)) return ahead > 0 ? std::optional(vector2_type(0, 0)) : std::nullopt;

            const auto angle = std::atan2(aside, ahead);

            return vector2_type(x * angle / aside, y * angle / aside);
        }
    }

    return std::nullopt;
}

std::optional<vector3_type> wide_projection::direction_at_plane_point(const vector2_type &aPlanePoint) const {
    const auto u = aPlanePoint.x, v = aPlanePoint.y;

    switch (m_Kind) {
        case kind::rectilinear: return vector3_type(u, v, -1).normal();

        case kind::panini: {
            const auto d = m_PaniniDistance;
            const auto k = u / (d + 1);
            const auto turn = k * d / std::sqrt(1 + k * k);

            if (!(std::abs(turn) <= 1)) return std::nullopt;

            const auto azimuth = std::atan(k) + std::asin(turn);
            const auto height = v * (d + std::cos(azimuth)) / (d + 1);

            return vector3_type(std::sin(azimuth), height, -std::cos(azimuth)).normal();
        }

        case kind::stereographic: {
            const auto squared = u * u + v * v;

            return vector3_type(4 * u, 4 * v, squared - 4) / (4 + squared);
        }

        case kind::equidistant: {
            const auto angle = std::hypot(u, v);

            if (!(angle <= PI)) return std::nullopt;

            if (!(angle > 0)) return vector3_type(0, 0, -1);

            const auto aside = std::sin(angle) / angle;

            return vector3_type(u * aside, v * aside, -std::cos(angle));
        }
    }

    return std::nullopt;
}
