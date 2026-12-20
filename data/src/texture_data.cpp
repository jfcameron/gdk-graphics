// © Joseph Cameron - MIT License

#include <gdk/graphics/exception.h>
#include <gdk/graphics/texture_data.h>

#include <algorithm>
#include <string>

using namespace gdk::graphics;

std::size_t texture_data::channels_of(const format aFormat) {
    switch (aFormat) {
        case format::r: return 1;
        case format::rg: return 2;
        case format::rgb: return 3;
        case format::rgba: return 4;
    }

    throw exception("texture_data: an unknown format");
}

std::array<texture_data::channel_type, 4> texture_data::rgba_of(const format aFormat,
    const std::span<const channel_type> aTexel) {
    const auto channels = channels_of(aFormat);

    if (aTexel.size() < channels)
        throw exception("texture_data::rgba_of: a texel in a format of " + std::to_string(channels)
            + " channels was given " + std::to_string(aTexel.size()));

    std::array<channel_type, 4> out{0, 0, 0, 0xFF};

    std::copy_n(aTexel.begin(), channels, out.begin());

    return out;
}

texture_data::channel_data texture_data::expanded(const std::span<const channel_type> aTexels, const format aFrom,
    const format aTo) {
    const auto from = channels_of(aFrom), to = channels_of(aTo);

    if (to < from)
        throw exception("texture_data::expanded: " + std::to_string(from) + " channels a texel do not fit in "
            + std::to_string(to));

    if (aTexels.size() % from)
        throw exception("texture_data::expanded: " + std::to_string(aTexels.size()) + " channels are not whole texels"
            " of " + std::to_string(from));

    const auto count = aTexels.size() / from;

    channel_data out(count * to);

    for (std::size_t i = 0; i < count; ++i) {
        const auto rgba = rgba_of(aFrom, aTexels.subspan(i * from, from));

        std::copy_n(rgba.begin(), to, out.begin() + static_cast<std::ptrdiff_t>(i * to));
    }

    return out;
}
