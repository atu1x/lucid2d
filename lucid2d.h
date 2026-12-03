#pragma once
#include <cstdint>

namespace lucid2d {
    //basic math structures (vec)
    struct vector2 { float x = 0.f, y = 0.f; };
    struct vector3 { float x = 0.f, y = 0.f, z = 0.f; };
    struct vector4 { float x = 0.f, y = 0.f, z = 0.f, w = 0.f; };

    // color structure def (the reason why i used uint8t here is because of amount of byte (its much better in case of cpu rendering.))
    struct color { uint8_t r = 0, g = 0, b = 0, a = 0; };

    //context of requests & commands
    struct drawrect_context { vector4 field; color color; float roundness; };

    //instead of variant because i had to support C++14
    enum class command_variants : uint8_t {
        rect
        //text, gradient rect, gradient text, etc
    };

    struct command_context {
        command_variants variant;

        union {
            drawrect_context rect;
            //drawtext_context text; //typeshit
        };

        command_context(const drawrect_context& r) : variant(command_variants::rect), rect(r) {}
    };

    class engine {
    public:
        static void drawrect(/*args*/) {/*send request 2 database or the instance*/ }

        static void createinstance(/*args*/) {}
        static void destroyinstance(/*args*/) {}
        static void shutdown() {} //optional. internally checks and destroys each instance all at once.
    };
}
