// © Joseph Cameron - MIT License

#ifndef GDK_GRAPHICS_MATERIAL_H
#define GDK_GRAPHICS_MATERIAL_H

#include <gdk/graphics/types.h>

#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace gdk::graphics {
    class texture;
    class volume_texture;

    /// \brief decides how models using the material should be drawn.
    ///
    /// This includes expected effects, such as texture colors, lightning, 
    /// but can also include unexpected effects, like vertex displacements, transformations.
    /// Material is really pipeline state and persistent uniform values
    class material {
    public:
        //! specify whether front- or back-facing polygons can be culled
        enum class face_culling_mode {
            front,          //!< cull front facing polygons
            back,           //!< cull back facing polygons
            front_and_back, //!< cull front and back facing polygons
            none            //!< do not cull any polygons
        };

        //! render mode decides transparency etc
        enum class render_mode {
            opaque,      //!< no transparency
            transparent, //!< transparency
            additive,    //!< added to what is behind it, scaled by its alpha: light, a glow, a beam
            behind       //!< drawn last, and only where something already drawn is nearer
        };

        /// \brief textures can be shared among many materials.
        using texture_ptr_type = std::shared_ptr<gdk::graphics::texture>;

        /// \brief volume textures can be shared among many materials.
        using volume_texture_ptr_type = std::shared_ptr<gdk::graphics::volume_texture>;

        /// \brief assigns a texture to the material, which shares it; a null texture unsets the name
        ///
        /// A name holds one texture of either kind: a texture replaces a volume texture of the same name.
        virtual void set_texture(const std::string_view aName, texture_ptr_type aTexturePointer) = 0;

        /// \brief assigns a volume texture to the material, which shares it; a null volume unsets the name
        ///
        /// A name holds one texture of either kind: a volume texture replaces a texture of the same name.
        virtual void set_volume_texture(const std::string_view aName, volume_texture_ptr_type aVolumePointer) = 0;

        /// \brief assigns a float to the material.
        virtual void set_float(const std::string_view aName, float aValue) = 0;

        /// \brief assigns a 2 component vector
        virtual void set_vector2(const std::string_view aName, vector2_type aValue) = 0;

        /// \brief assigns a 3 component vector
        virtual void set_vector3(const std::string_view aName, vector3_type aValue) = 0;
        
        /// \brief assigns a 4 component vector
        virtual void set_vector4(const std::string_view aName, vector4_type aValue) = 0;

        //! \brief assign an RGBA colour to a vec4 uniform
        virtual void set_vector4(const std::string_view aName, const color &aValue) = 0;
        
        /// \brief assigns an integer to the material.
        virtual void set_integer(const std::string_view aName, int aValue) = 0;
        
        /// \brief assigns a 2 integer array to the material.
        virtual void set_integer2(const std::string_view aName, int aValue1, int aValue2) = 0;
        
        /// \brief assigns a 3 integer array to the material.
        virtual void set_integer3(const std::string_view aName, int aValue1, int aValue2, int aValue3) = 0;
        
        /// \brief assigns a 4 integer array to the material.
        virtual void set_integer4(const std::string_view aName, int aValue1, int aValue2, int aValue3, int aValue4) = 0;

        /// \brief assigns an array of integer vector2s to the material
        virtual void set_int_vector2_array(const std::string_view aName, const std::vector<intvector2_type> &aValue) = 0;

        /// \brief assigns a uniform declared as an array of vec4, from its first element; values past the array's
        /// end are ignored, and the material keeps its own copy
        virtual void set_vector4_array(const std::string_view aName, std::span<const vector4_type> aValue) = 0;

        virtual ~material() = default;
    };
}

#endif

