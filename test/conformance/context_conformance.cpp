// © Joseph Cameron - MIT License

#include <jfc/catch.hpp>

#include "conformance.h"

#include <gdk/graphics/camera.h>
#include <gdk/graphics/exception.h>
#include <gdk/graphics/entity.h>
#include <gdk/graphics/material.h>
#include <gdk/graphics/model.h>
#include <gdk/graphics/model_data.h>
#include <gdk/graphics/scene.h>
#include <gdk/graphics/screen_camera.h>
#include <gdk/graphics/texture.h>
#include <gdk/graphics/texture_camera.h>
#include <gdk/graphics/texture_data.h>
#include <gdk/graphics/volume_texture.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <vector>

using namespace gdk::graphics;
using gdk::graphics::conformance::implementation;
using gdk::graphics::conformance::make_context;
using gdk::graphics::conformance::read_texel;
using gdk::graphics::conformance::read_texels;
using gdk::graphics::conformance::read_volume_texels;

namespace {
    //! four texels by four, opaque white, for a texture 
    const std::vector<texture_data::channel_type> WHITE(4 * 4 * 4, 0xFF);

    [[nodiscard]] texture_data::view white_view() {
        return {.width = 4, .height = 4, .format = texture::format::rgba, .data = WHITE.data()};
    }

    const std::vector<texture_data::channel_type> WHITE_VOLUME(4 * 4 * 4 * 4, 0xFF);

    [[nodiscard]] texture_data::volume_view white_volume() {
        return {.width = 4, .height = 4, .depth = 4, .format = volume_texture::format::rgba,
            .data = WHITE_VOLUME.data()};
    }

    constexpr std::array FORMATS{texture::format::r, texture::format::rg, texture::format::rgb, texture::format::rgba};

    //! aCount channels, none 0 or full, so that a channel a format has reads apart from one it has not
    [[nodiscard]] texture_data::channel_data channels_from(const std::size_t aFirst, const std::size_t aCount) {
        texture_data::channel_data out(aCount);

        for (std::size_t i = 0; i < aCount; ++i)
            out[i] = static_cast<texture_data::channel_type>(3 + (aFirst + 37 * i) % 250);

        return out;
    }

    [[nodiscard]] std::vector<read_texel> as_read(const texture_data::channel_data &aChannels,
        const texture_data::format aFormat) {
        const auto channels = texture_data::channels_of(aFormat);

        std::vector<read_texel> out;

        for (std::size_t at = 0; at < aChannels.size(); at += channels) {
            const auto rgba = texture_data::rgba_of(aFormat, std::span(aChannels).subspan(at, channels));

            out.push_back({rgba[0], rgba[1], rgba[2], rgba[3]});
        }

        return out;
    }

    //! aTexels with the run from aAt replaced by aPatch's
    [[nodiscard]] std::vector<read_texel> patched(std::vector<read_texel> aTexels, const std::size_t aAt,
        const std::vector<read_texel> &aPatch) {
        std::copy(aPatch.begin(), aPatch.end(), aTexels.begin() + static_cast<std::ptrdiff_t>(aAt));

        return aTexels;
    }
}

TEST_CASE("conformance, every factory makes what it promises", "[conformance]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();

    REQUIRE(pContext);

    REQUIRE(pContext->make_scene());
    REQUIRE(pContext->make_camera());
    REQUIRE(pContext->make_model());
    REQUIRE(pContext->make_model(model::usage_hint::upload_once, model_data::make_quad()));
    REQUIRE(pContext->make_texture());
    REQUIRE(pContext->make_texture(white_view()));
    REQUIRE(pContext->make_volume_texture(white_volume()));
    REQUIRE(pContext->make_volume_texture(white_volume(), volume_texture::wrap_mode::clamped,
        volume_texture::wrap_mode::repeat, volume_texture::wrap_mode::mirrored, volume_texture::filter_mode::smooth));

    const auto pShader = pContext->make_alpha_cutoff_shader();

    REQUIRE(pShader);
    REQUIRE(pContext->make_alpha_blend_shader());

    const auto pMaterial = pContext->make_material(pShader, material::render_mode::transparent,
        material::face_culling_mode::back);

    REQUIRE(pMaterial);
    REQUIRE(pContext->make_material(pMaterial));

    REQUIRE(pContext->make_cube_model());
    REQUIRE(pContext->make_sphere_model());

    REQUIRE(pContext->make_entity(pContext->make_cube_model(), pMaterial));

    SECTION("a texture camera has a colour texture to be drawn from, at its default size and at one given") {
        const auto pDefault = pContext->make_texture_camera();

        REQUIRE(pDefault);
        REQUIRE(pDefault->color_texture());

        const auto pSized = pContext->make_texture_camera({64, 32});

        REQUIRE(pSized);
        REQUIRE(pSized->color_texture());

        for (const auto filter : {texture::filter_mode::sharp, texture::filter_mode::smooth}) {
            const auto pConfigured = pContext->make_texture_camera({64, 32}, {.color_filter_mode = filter});

            REQUIRE(pConfigured);
            REQUIRE(pConfigured->color_texture());
        }
    }
}

TEST_CASE("conformance, an entity is hidden and shown again", "[conformance][entity]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();

    const auto pEntity = pContext->make_entity(pContext->make_cube_model(),
        pContext->make_material(pContext->make_alpha_cutoff_shader()));

    REQUIRE_FALSE(pEntity->is_hidden());

    pEntity->hide();

    REQUIRE(pEntity->is_hidden());

    pEntity->show();

    REQUIRE_FALSE(pEntity->is_hidden());

    SECTION("and placed, and given bounds, whether shown or not") {
        pEntity->set_transform({1, 2, 3}, quaternion_type::identity, {1, 1, 1});
        pEntity->set_bounds({0, 0, 0}, 2);
        pEntity->hide();
        pEntity->set_transform({4, 5, 6}, quaternion_type::identity, {2, 2, 2});

        REQUIRE(pEntity->is_hidden());
    }
}

TEST_CASE("conformance, what is made is filled in again", "[conformance]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();

    SECTION("a model takes new vertices, indexed or not") {
        const auto pModel = pContext->make_model();

        pModel->upload(model::usage_hint::dynamic, model_data::make_quad());

        auto indexed = model_data::make_quad();

        indexed.set_indexes({0, 1, 2});

        pModel->upload(model::usage_hint::dynamic, indexed);
    }

    SECTION("a texture takes new texels, whole and a rectangle at a time") {
        const auto pTexture = pContext->make_texture(white_view(), texture::wrap_mode::clamped,
            texture::wrap_mode::clamped);

        pTexture->update_data(white_view());

        const std::vector<texture_data::channel_type> corner(2 * 2 * 4, 0x80);

        pTexture->update_data({.width = 2, .height = 2, .format = texture::format::rgba, .data = corner.data()}, 2, 2);
    }

    SECTION("a material takes every kind of uniform, and a texture") {
        const auto pMaterial = pContext->make_material(pContext->make_alpha_blend_shader());

        pMaterial->set_texture("_Texture", pContext->make_texture(white_view()));
        pMaterial->set_float("_Float", 1);
        pMaterial->set_vector2("_Vector2", {1, 2});
        pMaterial->set_vector3("_Vector3", {1, 2, 3});
        pMaterial->set_vector4("_Color", vector4_type{1, 1, 1, 0.5f});
        pMaterial->set_integer("_Integer", 1);
        pMaterial->set_integer2("_Integer2", 1, 2);
        pMaterial->set_integer3("_Integer3", 1, 2, 3);
        pMaterial->set_integer4("_Integer4", 1, 2, 3, 4);

        const std::array<vector4_type, 3> rows{vector4_type{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};
        pMaterial->set_vector4_array("_Vector4s", rows);
        pMaterial->set_vector4_array("_Vector4s", std::span<const vector4_type>(rows).first(1));
        pMaterial->set_vector4_array("_Empty", {});
    }
}

TEST_CASE("conformance, a scene draws what it holds, and stops when it is taken away", "[conformance][scene]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();
    const auto pScene = pContext->make_scene();

    const auto pCamera = pContext->make_camera();

    pCamera->set_perspective_projection(90, 0.01f, 100, 1);
    pCamera->set_transform({0, 0, 5}, quaternion_type::identity);

    const auto pMaterial = pContext->make_material(pContext->make_alpha_cutoff_shader());

    pMaterial->set_texture("_Texture", pContext->make_texture(white_view()));

    const auto pEntity = pContext->make_entity(pContext->make_cube_model(), pMaterial);

    pScene->add(pCamera);
    pScene->add(pEntity);

    pScene->set_float("_Time", 1);

    const std::array<vector4_type, 3> rows{vector4_type{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}};
    pScene->set_vector4_array("_Vector4s", rows);
    pScene->set_vector4_array("_Vector4s", std::span<const vector4_type>(rows).first(1));
    pScene->set_vector4_array("_Empty", {});

    pScene->draw({64, 64});

    SECTION("a hidden entity, and the scene again") {
        pEntity->hide();

        pScene->draw({64, 64});
    }

    SECTION("taken away, entity and camera, and the scene again") {
        pScene->remove(pEntity);
        pScene->remove(pCamera);

        pScene->draw({64, 64});
    }

    SECTION("a texture camera beside the screen's") {
        const auto pTarget = pContext->make_texture_camera({32, 32});

        pScene->add(pTarget);
        pScene->draw({64, 64});
        pScene->remove(pTarget);
    }
}

TEST_CASE("conformance, a scene holds what it is given weakly, and once", "[conformance][scene]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();
    const auto pScene = pContext->make_scene();

    SECTION("an entity its owner lets go of is let go of by the scene") {
        std::weak_ptr<const entity> held;

        {
            const auto pEntity = pContext->make_entity(pContext->make_cube_model(),
                pContext->make_material(pContext->make_alpha_cutoff_shader()));

            held = pEntity;

            pScene->add(pEntity);
        }

        REQUIRE(held.expired());

        pScene->draw({64, 64});
    }

    SECTION("so is a camera") {
        std::weak_ptr<const screen_camera> heldScreen;
        std::weak_ptr<const texture_camera> heldTarget;

        {
            const auto pCamera = pContext->make_camera();
            const auto pTarget = pContext->make_texture_camera({32, 32});

            heldScreen = pCamera;
            heldTarget = pTarget;

            pScene->add(pCamera);
            pScene->add(pTarget);
        }

        REQUIRE(heldScreen.expired());
        REQUIRE(heldTarget.expired());

        pScene->draw({64, 64});
    }

    SECTION("a camera added twice is held once, so one remove takes it away") {
        const auto pCamera = pContext->make_camera();

        pScene->add(pCamera);
        pScene->add(pCamera);
        pScene->remove(pCamera);

        pScene->draw({64, 64});
    }
}

TEST_CASE("conformance, a texture patch must fit the texture and share its format", "[conformance][texture]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();

    const auto pTexture = pContext->make_texture(white_view(), texture::wrap_mode::clamped,
        texture::wrap_mode::clamped);

    const std::vector<texture_data::channel_type> rgba(2 * 2 * 4, 0x80), red(2 * 2, 0x80);

    const texture_data::view corner{.width = 2, .height = 2, .format = texture::format::rgba, .data = rgba.data()};

    REQUIRE_NOTHROW(pTexture->update_data(corner, 2, 2));

    SECTION("a patch reaching past an edge is refused") {
        REQUIRE_THROWS_AS(pTexture->update_data(corner, 3, 2), exception);
        REQUIRE_THROWS_AS(pTexture->update_data(corner, 2, 3), exception);
    }

    SECTION("a patch in another format is refused") {
        REQUIRE_THROWS_AS(pTexture->update_data(
            {.width = 2, .height = 2, .format = texture::format::r, .data = red.data()}, 0, 0), exception);
    }

    SECTION("an empty texture has nothing to patch") {
        REQUIRE_THROWS_AS(pContext->make_texture()->update_data(corner, 0, 0), exception);
    }
}

TEST_CASE("conformance, a volume patch must fit the volume and share its format", "[conformance][texture]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();

    const auto pVolume = pContext->make_volume_texture(white_volume(), volume_texture::wrap_mode::clamped,
        volume_texture::wrap_mode::clamped, volume_texture::wrap_mode::clamped);

    const std::vector<texture_data::channel_type> rgba(2 * 2 * 2 * 4, 0x80), red(2 * 2 * 2, 0x80);

    const texture_data::volume_view corner{.width = 2, .height = 2, .depth = 2, .format = volume_texture::format::rgba,
        .data = rgba.data()};

    REQUIRE_NOTHROW(pVolume->update_data(corner, 2, 2, 2));

    SECTION("a patch reaching past an edge is refused") {
        REQUIRE_THROWS_AS(pVolume->update_data(corner, 3, 2, 2), exception);
        REQUIRE_THROWS_AS(pVolume->update_data(corner, 2, 3, 2), exception);
        REQUIRE_THROWS_AS(pVolume->update_data(corner, 2, 2, 3), exception);
    }

    SECTION("a patch in another format is refused") {
        REQUIRE_THROWS_AS(pVolume->update_data({.width = 2, .height = 2, .depth = 2,
            .format = volume_texture::format::r, .data = red.data()}, 0, 0, 0), exception);
    }

    SECTION("the whole volume is filled in again") {
        REQUIRE_NOTHROW(pVolume->update_data(white_volume()));
        REQUIRE_NOTHROW(pVolume->update_data(corner, 0, 0, 0));
    }
}

TEST_CASE("conformance, a shader reads a channel a texture's format has not as 0, and an alpha it has not as full",
    "[conformance][texture]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();

    constexpr std::size_t WIDTH = 3, HEIGHT = 2;

    for (const auto format : FORMATS) {
        const auto channels = texture_data::channels_of(format);

        INFO("a format of " << channels << " channels");

        const auto texels = channels_from(0, WIDTH * HEIGHT * channels);
        const texture_data::view view{.width = WIDTH, .height = HEIGHT, .format = format, .data = texels.data()};

        const auto pMade = pContext->make_texture(view, texture::wrap_mode::clamped, texture::wrap_mode::clamped);
        const auto made = read_texels(*pContext, pMade, WIDTH, HEIGHT);

        if (!made) {
            WARN(implementation() << " draws nothing, so has nothing to read");

            return;
        }

        REQUIRE(*made == as_read(texels, format));

        const auto pGiven = pContext->make_texture(white_view(), texture::wrap_mode::clamped,
            texture::wrap_mode::clamped);
        pGiven->update_data(view);

        REQUIRE(read_texels(*pContext, pGiven, WIDTH, HEIGHT).value() == as_read(texels, format));

        const auto patch = channels_from(100, 2 * channels);
        pMade->update_data({.width = 2, .height = 1, .format = format, .data = patch.data()}, 1, 1);

        REQUIRE(read_texels(*pContext, pMade, WIDTH, HEIGHT).value()
            == patched(as_read(texels, format), WIDTH + 1, as_read(patch, format)));
    }
}

TEST_CASE("conformance, a shader reads a volume's channels as it reads a texture's", "[conformance][texture]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();

    constexpr std::size_t EDGE = 4;

    constexpr auto clamped = volume_texture::wrap_mode::clamped;

    for (const auto format : FORMATS) {
        const auto channels = texture_data::channels_of(format);

        INFO("a format of " << channels << " channels");

        const auto texels = channels_from(0, EDGE * EDGE * EDGE * channels);
        const texture_data::volume_view view{.width = EDGE, .height = EDGE, .depth = EDGE, .format = format,
            .data = texels.data()};

        const auto pMade = pContext->make_volume_texture(view, clamped, clamped, clamped);
        const auto made = read_volume_texels(*pContext, pMade, EDGE, EDGE, EDGE);

        if (!made) {
            WARN(implementation() << " draws nothing, so has nothing to read");

            return;
        }

        REQUIRE(*made == as_read(texels, format));

        const auto pGiven = pContext->make_volume_texture(white_volume(), clamped, clamped, clamped);
        pGiven->update_data(view);

        REQUIRE(read_volume_texels(*pContext, pGiven, EDGE, EDGE, EDGE).value() == as_read(texels, format));

        const auto patch = channels_from(100, 2 * channels);
        pMade->update_data({.width = 2, .height = 1, .depth = 1, .format = format, .data = patch.data()}, 1, 2, 3);

        REQUIRE(read_volume_texels(*pContext, pMade, EDGE, EDGE, EDGE).value()
            == patched(as_read(texels, format), 1 + 2 * EDGE + 3 * EDGE * EDGE, as_read(patch, format)));
    }
}

TEST_CASE("conformance, a material holds a texture or a volume under a name, and draws", "[conformance][material]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();
    const auto pScene = pContext->make_scene();
    const auto pCamera = pContext->make_camera();
    const auto pMaterial = pContext->make_material(pContext->make_alpha_cutoff_shader());

    pMaterial->set_texture("_Texture", pContext->make_texture(white_view()));

    const auto pEntity = pContext->make_entity(pContext->make_cube_model(), pMaterial);

    pScene->add(pCamera);
    pScene->add(pEntity);

    pMaterial->set_volume_texture("_Volume", pContext->make_volume_texture(white_volume()));

    REQUIRE_NOTHROW(pScene->draw({64, 64}));

    SECTION("a texture of the name replaces the volume, and a volume the texture") {
        pMaterial->set_texture("_Volume", pContext->make_texture(white_view()));
        pMaterial->set_volume_texture("_Volume", pContext->make_volume_texture(white_volume()));

        REQUIRE_NOTHROW(pScene->draw({64, 64}));
    }

    SECTION("a null volume unsets the name") {
        pMaterial->set_volume_texture("_Volume", nullptr);

        REQUIRE_NOTHROW(pScene->draw({64, 64}));
    }
}

TEST_CASE("conformance, a material given a null texture unsets it, and draws", "[conformance][material]") {
    INFO("implementation " << implementation());

    const auto pContext = make_context();
    const auto pScene = pContext->make_scene();
    const auto pCamera = pContext->make_camera();
    const auto pMaterial = pContext->make_material(pContext->make_alpha_cutoff_shader());

    pMaterial->set_texture("_Texture", pContext->make_texture(white_view()));
    pMaterial->set_texture("_Texture", nullptr);

    const auto pEntity = pContext->make_entity(pContext->make_cube_model(), pMaterial);

    pScene->add(pCamera);
    pScene->add(pEntity);

    REQUIRE_NOTHROW(pScene->draw({64, 64}));
}

TEST_CASE("conformance, a material is copied only from one of the context's own", "[conformance][material]") {
    INFO("implementation " << implementation());

    struct foreign final : material {
        void set_texture(std::string_view, texture_ptr_type) override {}
        void set_volume_texture(std::string_view, volume_texture_ptr_type) override {}
        void set_float(std::string_view, float) override {}
        void set_vector2(std::string_view, vector2_type) override {}
        void set_vector3(std::string_view, vector3_type) override {}
        void set_vector4(std::string_view, vector4_type) override {}
        void set_vector4(std::string_view, const color &) override {}
        void set_integer(std::string_view, int) override {}
        void set_integer2(std::string_view, int, int) override {}
        void set_integer3(std::string_view, int, int, int) override {}
        void set_integer4(std::string_view, int, int, int, int) override {}
        void set_int_vector2_array(std::string_view, const std::vector<intvector2_type> &) override {}
        void set_vector4_array(std::string_view, std::span<const vector4_type>) override {}
    };

    const auto pContext = make_context();

    REQUIRE_THROWS_AS(pContext->make_material(const_material_ptr_type(std::make_shared<foreign>())), exception);
    REQUIRE_THROWS_AS(pContext->make_material(const_material_ptr_type{}), exception);
}
