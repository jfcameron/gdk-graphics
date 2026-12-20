// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_TEXTURE_DATA_H
#define GDK_GRAPHICS_TEXTURE_DATA_H

#include <array>
#include <cstddef>
#include <span>
#include <vector>

/// \file
/// \brief what the core takes: decoded channel data and the metadata describing it
namespace gdk::graphics::texture_data {
    /// \brief the channels of each texel, a byte each, in this order. A shader reads a channel a format has not as 0,
    /// and an alpha it has not as full: every implementation samples so (\see rgba_of)
    enum class format {
        r,    //!< red. A shader reads (r, 0, 0, 1)
        rg,   //!< red, green. A shader reads (r, g, 0, 1)
        rgb,  //!< red, green, blue. A shader reads (r, g, b, 1)
        rgba, //!< red, green, blue, alpha
    };

    using channel_type = unsigned char;
    using channel_data = std::vector<channel_type>;
    using encoded_byte = unsigned char;

    //! channels a texel has in aFormat: 1 for r to 4 for rgba
    [[nodiscard]] std::size_t channels_of(format aFormat);

    /// \brief what a shader reads from aTexel, a texel in aFormat: red, green, blue and alpha
    /// \throws gdk::graphics::exception aTexel has fewer channels than aFormat
    [[nodiscard]] std::array<channel_type, 4> rgba_of(format aFormat, std::span<const channel_type> aTexel);

    /// \brief aTexels, in aFrom, with each texel given aTo's channels as rgba_of reads them: rg's (10, 20) as rgb is
    /// (10, 20, 0) and as rgba (10, 20, 0, 255). For an implementation that keeps a format in one with more channels.
    /// \throws gdk::graphics::exception aTo has fewer channels than aFrom, or aTexels is not whole texels
    [[nodiscard]] channel_data expanded(std::span<const channel_type> aTexels, format aFrom, format aTo);

    /// \brief provides a pointer a contiguous list of channel data representing 2D texture
    /// metadata that contains its size, format and usage info
    /// \warning a view does not own its data.
    struct view {
        std::size_t width;               //!< number of texels wide
        std::size_t height;              //!< number of texels tall
        texture_data::format format;     //!< format of the data
        const channel_type *data;   //!< ptr to the start of decoded texture data
    };

    /// \brief a view of a volume's channel data: rows of texels along x, rows stacked along y into slices, slices
    /// stacked along z
    /// \warning a view does not own its data.
    struct volume_view {
        std::size_t width;               //!< number of texels along x
        std::size_t height;              //!< number of texels along y
        std::size_t depth;               //!< number of texels along z
        texture_data::format format;     //!< format of the data
        const channel_type *data;        //!< ptr to the start of decoded volume data
    };
}

#endif

