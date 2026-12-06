#pragma once
#include <cstdint>
#include <vector>

namespace lucid2d {
    //constant variants (user can change the value optionally.)
    constexpr size_t MAX_COMMAND_QUEUE = 1024;
    constexpr uint8_t MAX_INSTANCES = 4;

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

    struct instance_slot {
        instance_context instance;
        bool active = false;

        instance_slot() : instance(nullptr, 0, 0, 0), active(false) {}
    };

    namespace database {
        static instance_slot instances[MAX_INSTANCES];
    }

    namespace utilities {
        
    }

    namespace backend {
        
    }

    class engine {
    public:
        static void drawrect(/*args*/) {/*send request 2 database or the instance*/ }

        static instance_context* createinstance(uint32_t* buffer, int width, int height, int stride = 0) {
            if (buffer == nullptr || width <= 0 || height <= 0) return nullptr; //exception

            for (size_t i = 0; i < MAX_INSTANCES; ++i) {
                if (!lucid2d::database::instances[i].active) {
                    lucid2d::database::instances[i].active = true;
                    lucid2d::database::instances[i].instance.pixels = buffer;
                    lucid2d::database::instances[i].instance.width = width;
                    lucid2d::database::instances[i].instance.height = height;
                    lucid2d::database::instances[i].instance.stride = (stride > 0) ? stride : width;
                    lucid2d::database::instances[i].instance.command_count = 0;

                    return &lucid2d::database::instances[i].instance;
                }
            }
            return nullptr; //if exceeds limit of max amount of instance (MAX_INSTANCES). Big L.
        }

        static void destroyinstance(instance_context* instance) {
            if (instance == nullptr) return; //base guard

            //i have no clue how to destroy da instance i used to use std::vector but following to MISRA CPP/AUTOSAR,
            //dynamic obtainment of memory is officially prohibited ngl im cooked. i have to learn:joy:

            for (size_t i = 0; i < MAX_INSTANCES; ++i) {
                if (&lucid2d::database::instances[i].instance == instance && lucid2d::database::instances[i].active) {
                    lucid2d::database::instances[i].instance.pixels = nullptr;
                    lucid2d::database::instances[i].instance.command_count = 0;
                    lucid2d::database::instances[i].active = false;
                    return;
                }
            }

            //alr i asked ai for it. 
            //so basically its simple. u just need to initialize the status and nullify the "um am i activated?" bool.
        }

        static void shutdown() {
            //and like previous func, loop them out and initialize to finish em! (w/out any checks)

            for (size_t i = 0; i < MAX_INSTANCES; ++i) {
                lucid2d::database::instances[i].instance.pixels = nullptr;
                lucid2d::database::instances[i].instance.command_count = 0;
                lucid2d::database::instances[i].active = false;
            }
        }
    };
}
