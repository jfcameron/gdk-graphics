// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_WIDE_VIEW_SOURCES_H
#define GDK_GRAPHICS_WIDE_VIEW_SOURCES_H

#include <gdk/graphics/data_types.h>
#include <gdk/graphics/ext/wide_projection.h>

#include <array>
#include <cstddef>
#include <vector>

namespace gdk::graphics {
    enum class wide_view_layout {
        one_source,
        cube_faces
    };

    //! the texels of the texture cameras for each layout, the same whatever the field of view
    struct wide_view_sizes final {
        intvector2_type one_source;
        intvector2_type cube_face;

        [[nodiscard]] bool operator==(const wide_view_sizes &) const = default;
    };

    //! a texture camera a wide view draws from, and the triangles that bend its picture into the projection's
    struct wide_view_source final {
        //! from the view's space to the texture camera's
        quaternion_type rotation;

        //! the tangents of the texture camera's half angles, across and up
        vector2_type plane_half_extents;

        //! a picture point then a texture coordinate a vertex, three vertices a triangle
        std::vector<std::array<floating_point_type, 4>> vertices;
    };

    inline constexpr std::size_t WIDE_VIEW_CUBE_FACES = 6;

    //! the most texels of one source drawn matched at the picture's middle that a picture pixel covers
    [[nodiscard]] floating_point_type one_source_texels_per_pixel(const ext::wide_projection &aProjection);

    [[nodiscard]] wide_view_layout layout_for(const ext::wide_projection &aProjection);

    [[nodiscard]] wide_view_sizes sizes_for(const ext::wide_projection &aProjection,
        const intvector2_type &aPictureSize, floating_point_type aTexelScale, std::size_t aLargestTexture);

    //! one source, or the cube's six faces in a fixed order with no vertices for a face the picture does not show
    [[nodiscard]] std::vector<wide_view_source> sources_for(const ext::wide_projection &aProjection,
        wide_view_layout aLayout, std::size_t aMeshColumns);
}

#endif
