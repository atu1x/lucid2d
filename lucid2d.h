#pragma once
#include <cstdint>
#include <vector>

namespace lucid2d {
    //constant variants (user can change the value optionally.)
    constexpr size_t MAX_COMMAND_QUEUE = 1024;

    //basic math structures (vec)
    struct vector2 { float x = 0.f, y = 0.f; };
    struct vector3 { float x = 0.f, y = 0.f, z = 0.f; };
    struct vector4 { float x = 0.f, y = 0.f, z = 0.f, w = 0.f; };

    // color structure def (the reason why i used uint8t here is because of amount of byte (its much better in case of cpu rendering.))
    struct color32 { uint8_t r = 0, g = 0, b = 0, a = 255; }; //i wanted to name "color" but some parts of code will overlaps so i named color32 instead.

    //context of requests & commands
    struct drawrect_context { vector4 field; color32 color; float roundness = 0.f; };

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

        command_context() : variant(command_variants::rect), rect{} {}
        command_context(const drawrect_context& r) : variant(command_variants::rect), rect(r) {}
    };

    struct instance_context {
        uint32_t* pixels = nullptr;
        int width = 0;
        int height = 0;
        int stride = 0; //the number of pixels in a line

        command_context command_queue[MAX_COMMAND_QUEUE]; //static vector. (instead of std::vector) (following MISRA cpp/Autosar)
        size_t command_count = 0;

        instance_context(uint32_t* buffer, int w, int h, int s = 0) : pixels(buffer), width(w), height(h), stride(s > 0 ? s : w) {}
    };

    namespace database {
        
    }

    namespace utilities {
        
    }

    namespace backend {
        
    }

    class engine {
    public:
        static void drawrect(/*args*/) {/*send request 2 database or the instance*/ }

        static void createinstance(/*args*/) {}
        static void destroyinstance(/*args*/) {}
        static void shutdown() {} //optional. internally checks and destroys each instance all at once.
    };
}
