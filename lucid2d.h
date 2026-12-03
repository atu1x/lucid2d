#pragma once
#include <cstdint>

namespace lucid2d {
    //basic math structures (vec)
    struct vector2 { float x = 0.f, y = 0.f; };
    struct vector3 { float x = 0.f, y = 0.f, z = 0.f; };
    struct vector4 { float x = 0.f, y = 0.f, z = 0.f, w = 0.f; };

    // color structure def (the reason why i used uint8t here is because of amount of byte (its much better in case of cpu rendering.))
    struct color { uint8_t r = 0, g = 0, b = 0, a = 255; };
}
