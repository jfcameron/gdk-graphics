// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_VOLUME_TEXTURE_H
#define GDK_GRAPHICS_VOLUME_TEXTURE_H

#include <gdk/graphics/texture.h>
#include <gdk/graphics/texture_data.h>

#include <cstddef>

namespace gdk::graphics {
    /// \brief a texture three indices deep: a volume of light, of density, of what fills a space
    ///
    /// How an implementation keeps a volume, the largest it can make and how its shaders read one are its own, as its
    /// shading language is: a 3D texture where its graphics API has them, packed into a 2D texture where it has not.
    class volume_texture {
    public:
        /// \brief format of the data. \see texture_data::format
        using format = texture_data::format;

        /// \brief behavior when sampling outside the volume, along each axis. \see texture::wrap_mode
        using wrap_mode = texture::wrap_mode;

        /// \brief how a texel is chosen between texels. \see texture::filter_mode
        using filter_mode = texture::filter_mode;

        /// \brief replace the volume's data with new data, of any size and format
        /// \throws gdk::graphics::exception for a volume the implementation cannot make
        virtual void update_data(const texture_data::volume_view &aView) = 0;

        /// \brief replace a box of the volume's data, aView's size, at aOffsetX, aOffsetY, aOffsetZ
        /// \throws gdk::graphics::exception the box is in another format than the volume, or not wholly within it
        virtual void update_data(const texture_data::volume_view &aView, std::size_t aOffsetX, std::size_t aOffsetY,
            std::size_t aOffsetZ) = 0;

        virtual ~volume_texture() = default;

    protected:
        volume_texture() = default;
    };
}

#endif
