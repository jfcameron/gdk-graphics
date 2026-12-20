// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_LIMITS_H
#define GDK_GRAPHICS_LIMITS_H

#include <cstddef>
#include <limits>

namespace gdk::graphics {
    /// \brief the most of each thing a device takes, or a target a profile describes. Every graphics API has a
    /// meaning for each; one an implementation does not restrict is UNRESTRICTED.
    struct limits final {
        //! no limit at all
        static constexpr std::size_t UNRESTRICTED = std::numeric_limits<std::size_t>::max();

        //! the widest and tallest a texture may be, in texels
        std::size_t texture_size = UNRESTRICTED;

        //! the longest edge a volume texture may have, in texels
        std::size_t volume_size = UNRESTRICTED;

        /// \brief whether a texture that repeats or reads mipmaps may be any size, rather than a power of two wide
        /// and tall. One clamped on both axes and never mipmapped may always be any size.
        bool non_power_of_two_textures = true;

        //! the uniforms a vertex shader may declare, in vectors of 16 bytes
        std::size_t vertex_uniform_vectors = UNRESTRICTED;

        //! the uniforms a fragment shader may declare, in vectors of 16 bytes
        std::size_t fragment_uniform_vectors = UNRESTRICTED;

        //! the textures a vertex shader may read
        std::size_t vertex_textures = UNRESTRICTED;

        //! the textures a fragment shader may read
        std::size_t fragment_textures = UNRESTRICTED;

        //! the attributes a vertex shader, or a model, may have
        std::size_t vertex_attributes = UNRESTRICTED;

        //! the vectors a vertex shader may pass to a fragment shader
        std::size_t varying_vectors = UNRESTRICTED;

        [[nodiscard]] bool operator==(const limits &) const = default;
    };

    //! **the least of two limits each**: what fits both
    [[nodiscard]] constexpr limits narrowest(const limits &aLeft, const limits &aRight) {
        const auto least = [](const std::size_t aX, const std::size_t aY) { return aX < aY ? aX : aY; };

        limits out;
        out.texture_size = least(aLeft.texture_size, aRight.texture_size);
        out.volume_size = least(aLeft.volume_size, aRight.volume_size);
        out.non_power_of_two_textures = aLeft.non_power_of_two_textures && aRight.non_power_of_two_textures;
        out.vertex_uniform_vectors = least(aLeft.vertex_uniform_vectors, aRight.vertex_uniform_vectors);
        out.fragment_uniform_vectors = least(aLeft.fragment_uniform_vectors, aRight.fragment_uniform_vectors);
        out.vertex_textures = least(aLeft.vertex_textures, aRight.vertex_textures);
        out.fragment_textures = least(aLeft.fragment_textures, aRight.fragment_textures);
        out.vertex_attributes = least(aLeft.vertex_attributes, aRight.vertex_attributes);
        out.varying_vectors = least(aLeft.varying_vectors, aRight.varying_vectors);

        return out;
    }
}

#endif
