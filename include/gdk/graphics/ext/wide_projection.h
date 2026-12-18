// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_EXT_WIDE_PROJECTION_H
#define GDK_GRAPHICS_EXT_WIDE_PROJECTION_H

#include <gdk/graphics/data_types.h>

#include <optional>

namespace gdk::graphics::ext {
    /// \brief where a direction from the eye lands on a picture, and back, for wide views a camera's matrix cannot
    /// draw well or at all
    ///
    /// Directions are in the view's space: -Z ahead, +Y up, +X right. Picture points are -1 to 1 across the
    /// picture's width and height, +Y up, as a screen_camera's viewport is.
    class wide_projection final {
    public:
        enum class kind {
            rectilinear,   //!< straight lines stay straight; under 180°
            panini,        //!< vertical lines, and lines through the centre, stay straight
            stereographic, //!< small shapes keep their shape; lines bend into arcs; under 360°
            equidistant    //!< angle from the centre is distance from the centre; to 360°
        };

        struct config final {
            /// \brief panini only: 0 is rectilinear, 1 the usual. Above 1, the sides are squeezed further and the
            /// widest view narrows
            floating_point_type panini_distance = 1;
        };

        /// \param aHorizontalFieldOfView radians across the picture's width, through its middle. Unlike camera's,
        /// which is up and down: the height follows from the kind and the aspect ratio
        /// \param aAspectRatio the picture's width divided by its height
        /// \throws gdk::graphics::exception for a field of view the kind cannot show, an aspect ratio that is not
        /// positive, or a negative Panini distance
        wide_projection(kind aKind, floating_point_type aHorizontalFieldOfView, floating_point_type aAspectRatio,
            const config &aConfig);

        /// \brief where a direction is shown: outside -1 to 1 for one beside the picture; nothing for one the kind
        /// has no place for, such as one behind a rectilinear view
        /// \param aDirection need not be unit length; nothing for zero
        [[nodiscard]] std::optional<vector2_type> picture_point_of(const vector3_type &aDirection) const;

        /// \brief the unit direction a picture point shows; nothing where the kind shows nothing, such as past a
        /// fisheye's circle. Points outside -1 to 1 carry on past the picture's edge
        [[nodiscard]] std::optional<vector3_type> direction_at(const vector2_type &aPicturePoint) const;

        //! the largest angle from straight ahead, in radians, that the picture shows
        [[nodiscard]] floating_point_type reach() const;

        [[nodiscard]] floating_point_type horizontal_field_of_view() const;

        [[nodiscard]] floating_point_type aspect_ratio() const;

        /// \brief the same projection across another field of view: a zoom
        /// \throws gdk::graphics::exception for a field of view the kind cannot show
        [[nodiscard]] wide_projection with_horizontal_field_of_view(floating_point_type aHorizontalFieldOfView) const;

    private:
        [[nodiscard]] std::optional<vector2_type> plane_point_of(const vector3_type &aUnitDirection) const;

        [[nodiscard]] std::optional<vector3_type> direction_at_plane_point(const vector2_type &aPlanePoint) const;

        kind m_Kind;

        floating_point_type m_HorizontalFieldOfView;

        floating_point_type m_AspectRatio;

        floating_point_type m_PaniniDistance;

        floating_point_type m_PlaneHalfWidth;
    };
}

#endif
