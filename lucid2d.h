#pragma once
#include <cstdint>

namespace lucid {
    struct vector2 { float x = 0.f, y = 0.f; };
    struct vector3 { float x = 0.f, y = 0.f, z = 0.f; };
    struct vector4 { float x = 0.f, y = 0.f, z = 0.f, w = 0.f; };

    struct color32 { uint8_t r = 0, g = 0, b = 0, a = 255; };
    
    struct instance_context {};

    namespace utilities {
        //0xAARRGGBB (for backend performance-acceleration)
        constexpr inline uint32_t normalize_color_format(color32 color) noexcept {
            return (static_cast<uint32_t>(color.a) << 24) | (static_cast<uint32_t>(color.r) << 16) | (static_cast<uint32_t>(color.g) << 8) | (static_cast<uint32_t>(color.b));
        }
    }

    namespace backend {
        inline bool internal_init() {}
    }

    class engine {
    public:
        static instance_context create_instance(/*arg*/) {}
        static bool destroy_instance(/*arg*/) {}
        static bool shutdown() {}

        static bool resize_buffer(/*arg*/) {}
    };
}
