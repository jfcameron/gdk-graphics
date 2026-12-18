// © Joseph Cameron - MIT License

#include <gdk/graphics/entity.h>
#include <gdk/graphics/exception.h>
#include <gdk/graphics/ext/wide_view.h>
#include <gdk/graphics/material.h>
#include <gdk/graphics/model.h>
#include <gdk/graphics/model_data.h>
#include <gdk/graphics/scene.h>
#include <gdk/graphics/screen_camera.h>
#include <gdk/graphics/texture_camera.h>
#include <gdk/graphics/wide_view_sources.h>

#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace gdk::graphics;
using namespace gdk::graphics::ext;

namespace {
    constexpr floating_point_type BEND_DEPTH = 1;

    [[nodiscard]] model_data mesh_of(const wide_view_source &aSource) {
        std::vector<floating_point_type> positions, coordinates;

        positions.reserve(aSource.vertices.size() * 3);
        coordinates.reserve(aSource.vertices.size() * 2);

        for (const auto &vertex : aSource.vertices) {
            positions.insert(positions.end(), {vertex[0], vertex[1], -BEND_DEPTH});
            coordinates.insert(coordinates.end(), {vertex[2], vertex[3]});
        }

        return model_data({
            {"a_Position", attribute_data(positions, 3)},
            {"a_UV", attribute_data(coordinates, 2)}
        });
    }

    template<typename pointer_type>
    [[nodiscard]] pointer_type held(pointer_type pPointer, const char *const aWhat) {
        if (!pPointer) throw exception(std::string("wide_view: no ") + aWhat);

        return pPointer;
    }
}

wide_view::wide_view(context_ptr_type aContext, scene_ptr_type aScene, const wide_projection &aProjection,
    const floating_point_type aNearClippingPlane, const floating_point_type aFarClippingPlane,
    const intvector2_type &aPictureSize, const config &aConfig)
: m_pContext(held(std::move(aContext), "context"))
, m_pScene(held(std::move(aScene), "scene"))
, m_Projection(aProjection)
, m_NearClippingPlane(aNearClippingPlane)
, m_FarClippingPlane(aFarClippingPlane)
, m_PictureSize(aPictureSize)
, m_Config(aConfig)
, m_pBendScene(m_pContext->make_scene())
, m_pBendCamera(m_pContext->make_camera()) {
    m_pBendCamera->set_orthographic_projection({2, 2}, BEND_DEPTH / 2, BEND_DEPTH * 2, 1);
    m_pBendScene->add(m_pBendCamera);

    const auto sizes = sizes_for(m_Projection, m_PictureSize, m_Config.texel_scale, m_pContext->limits().texture_size);

    m_OneSourceSize = sizes.one_source;
    m_CubeFaceSize = sizes.cube_face;

    bend();
}

wide_view::~wide_view() { forget_sources(); }

void wide_view::set_projection(const wide_projection &aProjection, const floating_point_type aNearClippingPlane,
    const floating_point_type aFarClippingPlane) {
    m_Projection = aProjection;
    m_NearClippingPlane = aNearClippingPlane;
    m_FarClippingPlane = aFarClippingPlane;

    set_picture_size(m_PictureSize);
}

void wide_view::set_picture_size(const intvector2_type &aPictureSize) {
    m_PictureSize = aPictureSize;

    const auto sizes = sizes_for(m_Projection, m_PictureSize, m_Config.texel_scale, m_pContext->limits().texture_size);

    if (sizes.one_source != m_OneSourceSize || sizes.cube_face != m_CubeFaceSize) {
        forget_sources();

        m_OneSourceSize = sizes.one_source;
        m_CubeFaceSize = sizes.cube_face;
    }

    bend();
}

void wide_view::set_transform(const vector3_type &aWorldPos, const quaternion_type &aRotation) {
    m_Position = aWorldPos;
    m_Rotation = aRotation;

    for (const auto &source : m_Sources)
        if (source.pCamera) source.pCamera->set_transform(m_Position, m_Rotation * source.rotation);
}

void wide_view::set_clear_color(const color &aColor) {
    m_ClearColor = aColor;

    m_pBendCamera->set_clear_color(aColor);

    for (const auto &source : m_Sources) if (source.pCamera) source.pCamera->set_clear_color(aColor);
}

void wide_view::set_viewport(const float aX, const float aY, const float aWidth, const float aHeight) {
    m_pBendCamera->set_viewport(aX, aY, aWidth, aHeight);
}

const wide_projection &wide_view::projection() const { return m_Projection; }

void wide_view::draw(const intvector2_type &aFrameBufferSize) const { m_pBendScene->draw(aFrameBufferSize); }

void wide_view::bend() {
    const auto layout = layout_for(m_Projection);
    const auto sources = sources_for(m_Projection, layout, m_Config.mesh_columns);

    for (std::size_t i = 0; i < m_Sources.size(); ++i) {
        auto &slot = m_Sources[i];

        const auto *const pShown = layout == wide_view_layout::one_source
            ? (i == 0 ? &sources.front() : nullptr)
            : (i > 0 ? &sources[i - 1] : nullptr);

        if (!pShown || pShown->vertices.empty()) {
            if (slot.drawn) {
                m_pScene->remove(slot.pCamera);
                slot.pEntity->hide();
                slot.drawn = false;
            }

            continue;
        }

        if (!slot.pCamera) {
            slot.pCamera = m_pContext->make_texture_camera(i == 0 ? m_OneSourceSize : m_CubeFaceSize,
                {.color_filter_mode = m_Config.filter_mode});
            slot.pCamera->set_clear_color(m_ClearColor);

            const auto pMaterial = m_pContext->make_material(m_pContext->make_alpha_blend_shader());
            pMaterial->set_texture("_Texture", slot.pCamera->color_texture());
            pMaterial->set_vector2("_UVScale", {1, 1});
            pMaterial->set_vector2("_UVOffset", {0, 0});

            slot.pModel = m_pContext->make_model();
            slot.pEntity = m_pContext->make_entity(slot.pModel, pMaterial);
            slot.pEntity->set_bounds({0, 0, -BEND_DEPTH}, 2);
            slot.pEntity->hide();

            m_pBendScene->add(slot.pEntity);
        }

        slot.rotation = pShown->rotation;

        const auto halfExtents = pShown->plane_half_extents;

        slot.pCamera->set_perspective_projection(2 * std::atan(halfExtents.y), m_NearClippingPlane,
            m_FarClippingPlane, halfExtents.x / halfExtents.y);
        slot.pCamera->set_transform(m_Position, m_Rotation * slot.rotation);

        slot.pModel->upload(model::usage_hint::streaming, mesh_of(*pShown));

        if (!slot.drawn) {
            m_pScene->add(slot.pCamera);
            slot.pEntity->show();
            slot.drawn = true;
        }
    }
}

void wide_view::forget_sources() {
    for (auto &slot : m_Sources) {
        if (slot.drawn) m_pScene->remove(slot.pCamera);

        if (slot.pEntity) m_pBendScene->remove(slot.pEntity);

        slot = {};
    }
}
