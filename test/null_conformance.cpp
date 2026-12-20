// © Joseph Cameron - MIT License

#include "conformance.h"

#include <gdk/graphics/null_context.h>

#include <utility>

namespace gdk::graphics::conformance {
    context_ptr_type make_context(std::optional<profile> aProfile) {
        return null_context::make(std::move(aProfile));
    }

    std::string_view implementation() { return "null"; }

    profile minimum_profile() { return {"null", {}}; }

    bool checks_shaders() { return false; }

    std::optional<std::vector<read_texel>> read_texels(context &, const texture_ptr_type &, std::size_t, std::size_t) {
        return std::nullopt;
    }

    std::optional<std::vector<read_texel>> read_volume_texels(context &, const volume_texture_ptr_type &, std::size_t,
        std::size_t, std::size_t) {
        return std::nullopt;
    }
}
