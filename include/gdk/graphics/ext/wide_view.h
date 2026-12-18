// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_EXT_WIDE_VIEW_H
#define GDK_GRAPHICS_EXT_WIDE_VIEW_H

#include <gdk/graphics/color.h>
#include <gdk/graphics/context.h>
#include <gdk/graphics/ext/wide_projection.h>
#include <gdk/graphics/texture.h>
#include <gdk/graphics/types.h>

#include <array>
#include <cstddef>

namespace gdk::graphics::ext {
    /// \brief draws a scene through a wide_projection: texture cameras it adds to the scene draw it, then a mesh
    /// bends their pictures into the projection's
    ///
    /// While one texture camera can show the projection well it draws from one, otherwise from the faces of a cube
    /// around the eye that the picture shows. Each is made the first time it is needed and kept, at a size that
    /// does not follow the field of view, so a zoom makes nothing.
    class wide_view final {
    public:
        struct config final {
            //! texels for each picture pixel at the picture's middle: below 1 is cheaper and blurrier
            floating_point_type texel_scale = 1;

            //! cells across each texture camera's share of the bending mesh: more bend more smoothly
            std::size_t mesh_columns = 64;

            //! smooth, unlike most defaults: a bent picture is read between texels everywhere
            texture::filter_mode filter_mode = texture::filter_mode::smooth;
        };

        /// \param aScene what is drawn: the view adds its texture cameras to it, and takes them out when destroyed
        /// \param aPictureSize the picture's pixels, which size the texture cameras
        wide_view(context_ptr_type aContext, scene_ptr_type aScene, const wide_projection &aProjection,
            floating_point_type aNearClippingPlane, floating_point_type aFarClippingPlane,
            const intvector2_type &aPictureSize, const config &aConfig);

        ~wide_view();

        wide_view(const wide_view &) = delete;
        wide_view &operator=(const wide_view &) = delete;

        //! the texture cameras are made again only for another kind or aspect ratio
        void set_projection(const wide_projection &aProjection, floating_point_type aNearClippingPlane,
            floating_point_type aFarClippingPlane);

        //! makes the texture cameras again, sized for the picture
        void set_picture_size(const intvector2_type &aPictureSize);

        void set_transform(const vector3_type &aWorldPos, const quaternion_type &aRotation);

        void set_clear_color(const color &aColor);

        //! as a screen_camera's: where on the frame buffer the picture goes, a share of it each way
        void set_viewport(float aX, float aY, float aWidth, float aHeight);

        [[nodiscard]] const wide_projection &projection() const;

        //! bends onto the frame buffer what the scene's last draw put in the texture cameras: draw the scene first
        void draw(const intvector2_type &aFrameBufferSize) const;

    private:
        struct source final {
            texture_camera_ptr_type pCamera;
            model_ptr_type pModel;
            entity_ptr_type pEntity;
            quaternion_type rotation;
            bool drawn = false;
        };

        void bend();

        void forget_sources();

        context_ptr_type m_pContext;

        scene_ptr_type m_pScene;

        wide_projection m_Projection;

        floating_point_type m_NearClippingPlane;

        floating_point_type m_FarClippingPlane;

        intvector2_type m_PictureSize;

        config m_Config;

        scene_ptr_type m_pBendScene;

        screen_camera_ptr_type m_pBendCamera;

        intvector2_type m_OneSourceSize;

        intvector2_type m_CubeFaceSize;

        std::array<source, 7> m_Sources;

        vector3_type m_Position;

        quaternion_type m_Rotation;

        color m_ClearColor;
    };
}

#endif
