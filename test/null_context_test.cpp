// © Joseph Cameron - MIT License

#include <jfc/catch.hpp>

#include <gdk/graphics/null_context.h>

#include <gdk/graphics/model_data.h>
#include <gdk/graphics/texture_data.h>

using namespace gdk;
using namespace gdk::graphics;

TEST_CASE("the null context needs no window", "[null_context]")
{
    const auto pContext = null_context::make();

    REQUIRE(pContext != nullptr);
    REQUIRE(pContext->resources_made() == 0);

    SECTION("and it hands out every resource the interface promises")
    {
        REQUIRE(pContext->make_scene() != nullptr);
        REQUIRE(pContext->make_camera() != nullptr);
        REQUIRE(pContext->make_texture_camera() != nullptr);
        REQUIRE(pContext->make_model() != nullptr);
        REQUIRE(pContext->make_texture() != nullptr);
        REQUIRE(pContext->make_material(pContext->make_alpha_cutoff_shader(),
            material::render_mode::opaque, material::face_culling_mode::none) != nullptr);

        REQUIRE(pContext->resources_made() == 6);
    }

    SECTION("each call hands back a distinct object, as the interface requires")
    {
        REQUIRE(pContext->make_camera() != pContext->make_camera());
        REQUIRE(pContext->make_scene() != pContext->make_scene());
        REQUIRE(pContext->make_cube_model() != pContext->make_cube_model());
    }
}

TEST_CASE("a null scene remembers what is in it", "[null_context][scene]")
{
    const auto pContext = null_context::make();

    const auto pScene = std::static_pointer_cast<null_scene>(pContext->make_scene());
    const auto pCamera = pContext->make_camera();

    const auto pEntity = pContext->make_entity(pContext->make_model(),
        pContext->make_material(pContext->make_alpha_cutoff_shader(),
            material::render_mode::opaque, material::face_culling_mode::none));

    REQUIRE(pScene->entity_count() == 0);
    REQUIRE(pScene->camera_count() == 0);

    SECTION("adding and removing an entity")
    {
        pScene->add(pEntity);

        REQUIRE(pScene->entity_count() == 1);
        REQUIRE(pScene->contains(pEntity));
        REQUIRE(pScene->entities() == std::vector<std::shared_ptr<const entity>>{pEntity});

        pScene->remove(pEntity);

        REQUIRE(pScene->entity_count() == 0);
        REQUIRE_FALSE(pScene->contains(pEntity));
        REQUIRE(pScene->entities().empty());
    }

    SECTION("adding the same entity twice does not double count it")
    {
        pScene->add(pEntity);
        pScene->add(pEntity);

        REQUIRE(pScene->entity_count() == 1);
    }

    SECTION("cameras are counted apart from entities")
    {
        const auto pTarget = pContext->make_texture_camera();

        pScene->add(pCamera);
        pScene->add(pTarget);

        REQUIRE(pScene->camera_count() == 2);
        REQUIRE(pScene->entity_count() == 0);
    }

    SECTION("**drawing is counted, since it is the only sign a frame happened**")
    {
        REQUIRE(pScene->draw_count() == 0);

        pScene->draw({640, 480});

        REQUIRE(pScene->draw_count() == 1);
        REQUIRE(pScene->last_frame_buffer_size().x == 640);
        REQUIRE(pScene->last_frame_buffer_size().y == 480);

        pScene->draw({800, 600});

        REQUIRE(pScene->draw_count() == 2);
        REQUIRE(pScene->last_frame_buffer_size().x == 800);
    }

    SECTION("a vec4 array comes back as a copy of what was given, the latest whole")
    {
        std::vector<vector4_type> shadows{{1, 2, 3, 4}, {5, 6, 7, 8}};

        pScene->set_vector4_array("_Shadow", shadows);
        shadows[0].x = 9;

        const auto stored = pScene->vector4_array_at("_Shadow");

        REQUIRE(stored.has_value());
        REQUIRE(stored->size() == 2);
        REQUIRE(stored->at(0).x == 1);
        REQUIRE(stored->at(1).w == 8);

        pScene->set_vector4_array("_Shadow", std::span<const vector4_type>(shadows).first(1));

        REQUIRE(pScene->vector4_array_at("_Shadow")->size() == 1);
        REQUIRE(pScene->vector4_array_at("_Shadow")->at(0).x == 9);
        REQUIRE_FALSE(pScene->vector4_array_at("_NotSet").has_value());
    }
}

TEST_CASE("a null camera remembers its projection and where it was put", "[null_context][camera]")
{
    const auto pContext = null_context::make();

    const auto pCamera = std::static_pointer_cast<null_camera>(pContext->make_camera());

    SECTION("a perspective projection is kept as it was given")
    {
        pCamera->set_perspective_projection(1.5f, 0.1f, 500.0f, 1.75f);

        REQUIRE(pCamera->field_of_view() == Approx(1.5f));
        REQUIRE(pCamera->near_clip() == Approx(0.1f));
        REQUIRE(pCamera->far_clip() == Approx(500.0f));
        REQUIRE(pCamera->aspect_ratio() == Approx(1.75f));
    }

    SECTION("position and rotation come back exactly")
    {
        const auto rotation = quaternion_type::from_euler({0.25f, 0.5f, 0});

        pCamera->set_transform({1, 2, 3}, rotation);

        REQUIRE(pCamera->position().x == Approx(1));
        REQUIRE(pCamera->position().y == Approx(2));
        REQUIRE(pCamera->position().z == Approx(3));

        REQUIRE(pCamera->rotation().x == Approx(rotation.x));
        REQUIRE(pCamera->rotation().w == Approx(rotation.w));
    }

    SECTION("the clear colour is kept")
    {
        pCamera->set_clear_color(color::cornflower_blue);

        REQUIRE(pCamera->clear_color().r == Approx(color::cornflower_blue.r));

        pCamera->set_clear_mode(camera::clear_mode::depth_only);

        REQUIRE(pCamera->mode() == camera::clear_mode::depth_only);
    }
}

TEST_CASE("a null model remembers the shape of what was uploaded", "[null_context][model]")
{
    const auto pContext = null_context::make();

    model_data data = model_data::make_quad();

    const auto pModel = std::static_pointer_cast<null_model>(
        pContext->make_model(model::usage_hint::upload_once, data));

    REQUIRE(pModel->vertex_count() == data.vertex_count());
    REQUIRE(pModel->upload_count() == 1);

    SECTION("an indexed upload reports its indices, an unindexed one reports none")
    {
        REQUIRE(pModel->index_count() == 0);

        model_data indexed = model_data::make_quad();
        indexed.set_indexes({0, 1, 2});

        pModel->upload(model::usage_hint::upload_once, indexed);

        REQUIRE(pModel->index_count() == 3);
        REQUIRE(pModel->upload_count() == 2);
    }

    SECTION("the built in shapes are empty here, deliberately")
    {
        const auto pCube = std::static_pointer_cast<null_model>(pContext->make_cube_model());

        REQUIRE(pCube->vertex_count() == 0);
    }
}

TEST_CASE("a null material remembers the uniforms it was set", "[null_context][material]")
{
    const auto pContext = null_context::make();

    const auto pMaterial = std::static_pointer_cast<null_material>(
        pContext->make_material(pContext->make_alpha_cutoff_shader(),
            material::render_mode::transparent, material::face_culling_mode::back));

    REQUIRE(pMaterial->uniforms().empty());
    REQUIRE(pMaterial->mode() == material::render_mode::transparent);

    SECTION("and its render mode, added included")
    {
        const auto pAdded = std::static_pointer_cast<null_material>(
            pContext->make_material(pContext->make_alpha_cutoff_shader(),
                material::render_mode::additive, material::face_culling_mode::none));

        REQUIRE(pAdded->mode() == material::render_mode::additive);
    }

    SECTION("a float comes back as a float")
    {
        pMaterial->set_float("_Cutoff", 0.5f);

        REQUIRE(pMaterial->float_at("_Cutoff").has_value());
        REQUIRE(pMaterial->float_at("_Cutoff").value() == Approx(0.5f));
        REQUIRE_FALSE(pMaterial->float_at("_NotSet").has_value());
    }

    SECTION("**a colour is stored in rgba order, matching the real backend**")
    {
        pMaterial->set_vector4("_Tint", color(0.125f, 0.25f, 0.5f, 0.75f));

        const auto stored = pMaterial->vector4_at("_Tint");

        REQUIRE(stored.has_value());
        REQUIRE(stored.value().x == Approx(0.125f));
        REQUIRE(stored.value().y == Approx(0.25f));
        REQUIRE(stored.value().z == Approx(0.5f));
        REQUIRE(stored.value().w == Approx(0.75f));
    }

    SECTION("a vec4 array comes back as a copy of what was given, the latest whole")
    {
        std::vector<vector4_type> rows{{1, 2, 3, 4}, {5, 6, 7, 8}};

        pMaterial->set_vector4_array("_Bones", rows);
        rows[0].x = 9;

        const auto stored = pMaterial->vector4_array_at("_Bones");

        REQUIRE(stored.has_value());
        REQUIRE(stored->size() == 2);
        REQUIRE(stored->at(0).x == 1);
        REQUIRE(stored->at(1).w == 8);

        pMaterial->set_vector4_array("_Bones", std::span<const vector4_type>(rows).first(1));

        REQUIRE(pMaterial->vector4_array_at("_Bones")->size() == 1);
        REQUIRE(pMaterial->vector4_array_at("_Bones")->at(0).x == 9);
        REQUIRE_FALSE(pMaterial->vector4_array_at("_NotSet").has_value());
        REQUIRE(pMaterial->uniforms() == std::vector<std::string>{"_Bones"});
    }

    SECTION("a texture comes back as the same object")
    {
        const auto pTexture = pContext->make_texture();

        pMaterial->set_texture("_Texture", pTexture);

        REQUIRE(pMaterial->texture_at("_Texture") == pTexture);
        REQUIRE(pMaterial->texture_at("_Absent") == nullptr);
    }

    SECTION("every name that was set is listed, once each")
    {
        pMaterial->set_float("_A", 1);
        pMaterial->set_vector2("_B", {1, 2});
        pMaterial->set_float("_A", 2);

        const auto names = pMaterial->uniforms();

        REQUIRE(names.size() == 2);
        REQUIRE(names.at(0) == "_A");
        REQUIRE(names.at(1) == "_B");
    }
}

TEST_CASE("a null entity remembers its transform and visibility", "[null_context][entity]")
{
    const auto pContext = null_context::make();

    const auto pEntity = std::static_pointer_cast<null_entity>(
        pContext->make_entity(pContext->make_model(),
            pContext->make_material(pContext->make_alpha_cutoff_shader(),
                material::render_mode::opaque, material::face_culling_mode::none)));

    REQUIRE_FALSE(pEntity->is_hidden());

    pEntity->hide();

    REQUIRE(pEntity->is_hidden());

    pEntity->show();

    REQUIRE_FALSE(pEntity->is_hidden());

    SECTION("a transform set as a matrix comes back as that matrix")
    {
        matrix4x4_type expected;
        expected.set_translation({4, 5, 6});

        pEntity->set_transform(expected);

        REQUIRE(pEntity->transform() == expected);
    }

    SECTION("and one set as position, rotation and scale is composed in that order")
    {
        pEntity->set_transform({1, 0, 0}, quaternion_type::identity, vector3_type::one);

        matrix4x4_type expected;
        expected.set_translation({1, 0, 0});

        REQUIRE(pEntity->transform() == expected);
    }

    SECTION("bounds said outright are remembered, and none until they are")
    {
        REQUIRE_FALSE(pEntity->bounds());

        pEntity->set_bounds({1, 2, 3}, 4);

        REQUIRE(pEntity->bounds()->first == vector3_type(1, 2, 3));
        REQUIRE(pEntity->bounds()->second == 4);
    }
}

TEST_CASE("a null texture remembers its size", "[null_context][texture]")
{
    const auto pContext = null_context::make();

    const std::vector<texture_data::channel_type> pixels(4 * 4 * 4, 0);

    const texture_data::view view{
        .width = 4, .height = 4, .format = texture::format::rgba, .data = pixels.data()};

    const auto pTexture = std::static_pointer_cast<null_texture>(
        pContext->make_texture(view, texture::wrap_mode::repeat, texture::wrap_mode::repeat));

    REQUIRE(pTexture->width() == 4);
    REQUIRE(pTexture->height() == 4);
    REQUIRE(pTexture->upload_count() == 1);

    SECTION("a full update changes the size")
    {
        const std::vector<texture_data::channel_type> bigger(8 * 8 * 4, 0);

        pTexture->update_data({
            .width = 8, .height = 8, .format = texture::format::rgba, .data = bigger.data()});

        REQUIRE(pTexture->width() == 8);
        REQUIRE(pTexture->upload_count() == 2);
    }

    SECTION("a partial update does not")
    {
        const std::vector<texture_data::channel_type> corner(2 * 2 * 4, 0);

        pTexture->update_data({.width = 2, .height = 2, .format = texture::format::rgba, .data = corner.data()}, 1, 1);

        REQUIRE(pTexture->width() == 4);
        REQUIRE(pTexture->upload_count() == 2);
    }

    SECTION("**its data is every upload applied**: whole, then a rectangle written into place")
    {
        REQUIRE(pTexture->data() == pixels);

        std::vector<texture_data::channel_type> counting(2 * 2 * 4);

        for (std::size_t i = 0; i < counting.size(); ++i)
            counting[i] = static_cast<texture_data::channel_type>(i + 1);

        pTexture->update_data({
            .width = 2, .height = 2, .format = texture::format::rgba, .data = counting.data()},
            1, 2);

        const auto &data = pTexture->data();

        REQUIRE(data[(2 * 4 + 1) * 4] == 1);
        REQUIRE(data[(2 * 4 + 2) * 4 + 3] == 8);
        REQUIRE(data[(3 * 4 + 1) * 4] == 9);
        REQUIRE(data[(3 * 4 + 2) * 4 + 3] == 16);
        REQUIRE(data[(2 * 4 + 0) * 4] == 0);
        REQUIRE(data[(1 * 4 + 1) * 4] == 0);

        pTexture->update_data(view);

        REQUIRE(pTexture->data() == pixels);
    }
}

TEST_CASE("a camera clips to its viewport until it is told to clip to something else",
    "[null][scissor]") {
    auto pContext = gdk::graphics::null_context::make();

    auto pCamera = std::static_pointer_cast<gdk::graphics::null_camera>(pContext->make_camera());

    REQUIRE(pCamera != nullptr);

    SECTION("by default it is the whole window, which is the whole viewport")
    {
        REQUIRE(pCamera->scissor() == std::array<float, 4>{0, 0, 1, 1});
    }

    SECTION("a viewport is what it clips to, without anything being asked for")
    {
        pCamera->set_viewport(0.5f, 0.0f, 0.5f, 1.0f);

        REQUIRE(pCamera->scissor() == std::array<float, 4>{0.5f, 0, 0.5f, 1});
    }

    SECTION("and a scissor overrides that without moving the viewport")
    {
        pCamera->set_viewport(0.0f, 0.0f, 1.0f, 1.0f);
        pCamera->set_scissor(0.25f, 0.25f, 0.5f, 0.5f);

        REQUIRE(pCamera->scissor() == std::array<float, 4>{0.25f, 0.25f, 0.5f, 0.5f});
    }

    SECTION("clearing it goes back to the viewport rather than to the whole window")
    {
        pCamera->set_viewport(0.0f, 0.5f, 1.0f, 0.5f);
        pCamera->set_scissor(0.0f, 0.0f, 0.1f, 0.1f);

        pCamera->clear_scissor();

        REQUIRE(pCamera->scissor() == std::array<float, 4>{0, 0.5f, 1, 0.5f});
    }
}

TEST_CASE("a context reports the largest texture its device can make", "[null_context]") {
    const auto pContext = null_context::make();

    REQUIRE(pContext->limits().texture_size > 0);

    REQUIRE(pContext->limits().texture_size >= 2048);
}

TEST_CASE("a null volume texture remembers its size and every upload", "[null_context][texture]")
{
    const auto pContext = null_context::make();

    const std::vector<texture_data::channel_type> texels(4 * 4 * 4 * 2, 0);

    const texture_data::volume_view view{
        .width = 4, .height = 4, .depth = 4, .format = volume_texture::format::rg, .data = texels.data()};

    const auto pVolume = std::static_pointer_cast<null_volume_texture>(pContext->make_volume_texture(view));

    REQUIRE(pContext->volume_texture_count() == 1);
    REQUIRE(pVolume->width() == 4);
    REQUIRE(pVolume->height() == 4);
    REQUIRE(pVolume->depth() == 4);
    REQUIRE(pVolume->upload_count() == 1);
    REQUIRE(pVolume->data() == texels);

    SECTION("a full update changes the size")
    {
        const std::vector<texture_data::channel_type> deeper(4 * 4 * 16 * 2, 0);

        pVolume->update_data({
            .width = 4, .height = 4, .depth = 16, .format = volume_texture::format::rg, .data = deeper.data()});

        REQUIRE(pVolume->depth() == 16);
        REQUIRE(pVolume->upload_count() == 2);
    }

    SECTION("**a box lands where the view's layout puts it**: x fastest, then y, then z")
    {
        std::vector<texture_data::channel_type> counting(2 * 2 * 2 * 2);

        for (std::size_t i = 0; i < counting.size(); ++i)
            counting[i] = static_cast<texture_data::channel_type>(i + 1);

        pVolume->update_data({
            .width = 2, .height = 2, .depth = 2, .format = volume_texture::format::rg, .data = counting.data()},
            1, 2, 2);

        const auto &data = pVolume->data();
        const auto at = [&data](const std::size_t aX, const std::size_t aY, const std::size_t aZ, const std::size_t aChannel) {
            return data[((aZ * 4 + aY) * 4 + aX) * 2 + aChannel];
        };

        REQUIRE(at(1, 2, 2, 0) == 1);
        REQUIRE(at(2, 2, 2, 1) == 4);
        REQUIRE(at(1, 3, 2, 0) == 5);
        REQUIRE(at(2, 3, 2, 1) == 8);
        REQUIRE(at(1, 2, 3, 0) == 9);
        REQUIRE(at(2, 3, 3, 1) == 16);
        REQUIRE(at(0, 2, 2, 0) == 0);
        REQUIRE(at(1, 2, 1, 0) == 0);
        REQUIRE(pVolume->upload_count() == 2);
    }
}

TEST_CASE("a null material holds one texture of either kind under a name", "[null_context][material]")
{
    const auto pContext = null_context::make();

    const std::vector<texture_data::channel_type> texels(4 * 4 * 4 * 4, 0);

    const auto pTexture = pContext->make_texture({.width = 4, .height = 4, .format = texture::format::rgba,
        .data = texels.data()});
    const auto pVolume = pContext->make_volume_texture({.width = 4, .height = 4, .depth = 4,
        .format = volume_texture::format::rgba, .data = texels.data()});

    null_material material;

    material.set_texture("_Field", pTexture);
    material.set_volume_texture("_Field", pVolume);

    REQUIRE(material.volume_texture_at("_Field") == pVolume);
    REQUIRE(material.texture_at("_Field") == nullptr);

    SECTION("a texture replaces the volume")
    {
        material.set_texture("_Field", pTexture);

        REQUIRE(material.texture_at("_Field") == pTexture);
        REQUIRE(material.volume_texture_at("_Field") == nullptr);
    }

    SECTION("a null volume unsets the name")
    {
        material.set_volume_texture("_Field", nullptr);

        REQUIRE(material.volume_texture_at("_Field") == nullptr);
        REQUIRE(material.uniforms().empty());
    }
}
