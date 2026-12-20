// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_CONFORMANCE_H
#define GDK_GRAPHICS_CONFORMANCE_H

#include <gdk/graphics/context.h>
#include <gdk/graphics/profile.h>

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

/// \file
/// \brief the interface's conformance suite: should be used in the test suites of all implementation libraries
namespace gdk::graphics::conformance {
    /// \brief a context of the implementation under test, held to aProfile where one is given
    [[nodiscard]] context_ptr_type make_context(std::optional<profile> aProfile = {});

    //! its name, in the report. eg: `null`, `webgles`
    [[nodiscard]] std::string_view implementation();

    /// \brief the least any target it runs on has: its built-in shaders must fit this. An implementation with no
    /// target of its own, as the null context has none, says nothing is limited.
    [[nodiscard]] profile minimum_profile();

    //! whether the implementation's shaders are checked against its profile: false where it has no shader language
    [[nodiscard]] bool checks_shaders();

    //! a texel as a shader read it: red, green, blue and alpha, 0 to 255
    using read_texel = std::array<int, 4>;

    /// \brief what a shader reads at the middle of each texel of aTexture, which aContext made aWidth by aHeight, row
    /// by row from the first. None where the implementation draws nothing, as the null context draws nothing.
    [[nodiscard]] std::optional<std::vector<read_texel>> read_texels(context &aContext,
        const texture_ptr_type &aTexture, std::size_t aWidth, std::size_t aHeight);

    //! as read_texels, for a volume aWidth by aHeight by aDepth, slice by slice from the first
    [[nodiscard]] std::optional<std::vector<read_texel>> read_volume_texels(context &aContext,
        const volume_texture_ptr_type &aVolume, std::size_t aWidth, std::size_t aHeight, std::size_t aDepth);
}

#endif
