// © Joseph Cameron - MIT License

#include <jfc/catch.hpp>

#include <gdk/graphics/exception.h>
#include <gdk/graphics/texture_data.h>

#include <array>
#include <vector>

using namespace gdk::graphics;
using namespace gdk::graphics::texture_data;

TEST_CASE("a format has as many channels as its name has letters", "[texture_data]") {
    REQUIRE(channels_of(format::r) == 1);
    REQUIRE(channels_of(format::rg) == 2);
    REQUIRE(channels_of(format::rgb) == 3);
    REQUIRE(channels_of(format::rgba) == 4);
}

TEST_CASE("a shader reads a missing colour channel as 0 and a missing alpha as full", "[texture_data]") {
    const std::array<channel_type, 4> texel{10, 20, 30, 40};

    REQUIRE(rgba_of(format::r, texel) == std::array<channel_type, 4>{10, 0, 0, 255});
    REQUIRE(rgba_of(format::rg, texel) == std::array<channel_type, 4>{10, 20, 0, 255});
    REQUIRE(rgba_of(format::rgb, texel) == std::array<channel_type, 4>{10, 20, 30, 255});
    REQUIRE(rgba_of(format::rgba, texel) == std::array<channel_type, 4>{10, 20, 30, 40});

    SECTION("a texel short of its format's channels is refused") {
        REQUIRE_THROWS_AS(rgba_of(format::rgb, std::span(texel).first(2)), exception);
    }
}

TEST_CASE("texels expanded to a format of more channels are read the same", "[texture_data]") {
    const std::vector<channel_type> rg{10, 20, 30, 40};

    REQUIRE(expanded(rg, format::rg, format::rg) == rg);
    REQUIRE(expanded(rg, format::rg, format::rgb) == channel_data{10, 20, 0, 30, 40, 0});
    REQUIRE(expanded(rg, format::rg, format::rgba) == channel_data{10, 20, 0, 255, 30, 40, 0, 255});
    REQUIRE(expanded(rg, format::r, format::rgb) == channel_data{10, 0, 0, 20, 0, 0, 30, 0, 0, 40, 0, 0});
    REQUIRE(expanded({}, format::r, format::rgba).empty());

    SECTION("to fewer channels is refused") {
        REQUIRE_THROWS_AS(expanded(rg, format::rg, format::r), exception);
    }

    SECTION("channels that are not whole texels are refused") {
        REQUIRE_THROWS_AS(expanded(rg, format::rgb, format::rgba), exception);
    }
}
