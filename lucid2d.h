#pragma once
#include <cstdint>
#include <cstddef>

namespace lucid2d {
    //constant variants (user can change the value optionally.)
    constexpr std::size_t MAX_COMMAND_QUEUE = 128;
    constexpr std::uint8_t MAX_INSTANCES = 4;

    //basic math structures (vec)
    struct vector2 { float x = 0.f, y = 0.f; };
    struct vector3 { float x = 0.f, y = 0.f, z = 0.f; };
    struct vector4 { float x = 0.f, y = 0.f, z = 0.f, w = 0.f; };

    // color structure def (the reason why i used uint8t here is because of amount of byte (its much better in case of cpu rendering.))
    struct color32 { std::uint8_t r = 0, g = 0, b = 0, a = 255; }; //i wanted to name "color" but some parts of code will overlaps so i named color32 instead.

    //context of requests & commands
    struct drawrect_context { vector4 field; color32 color; float roundness = 0.f; };

    //instead of variant because i had to support C++14
    enum class command_variants : std::uint8_t {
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
        std::size_t command_count = 0;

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
        static uint32_t normalize_color(color32 c) {
            return (static_cast<uint32_t>(c.a) << 24) | (static_cast<uint32_t>(c.r) << 16) | (static_cast<uint32_t>(c.g) << 8) | (static_cast<uint32_t>(c.b));
        }

        inline uint32_t blend_pixel(uint32_t src_rgb, uint32_t alpha, uint32_t dst) noexcept {
            if (alpha >= 255U) {
                return 0xFF000000U | (src_rgb & 0x00FFFFFFU);
            }
            
            if (alpha == 0U) {
                return dst;
            }

            uint32_t inv_alpha = 255U - alpha;
            uint32_t src_rb = src_rgb & 0x00FF00FFU;
            uint32_t src_g = src_rgb & 0x0000FF00U;
            uint32_t dst_rb = dst & 0x00FF00FFU;
            uint32_t dst_g = dst & 0x0000FF00U;

            uint32_t rb = ((src_rb * alpha + dst_rb * inv_alpha) >> 8U) & 0x00FF00FFU;
            uint32_t g = ((src_g * alpha + dst_g * inv_alpha) >> 8U) & 0x0000FF00U;

            return 0xFF000000U | rb | g;
        }
    }

    namespace backend {
        static void rasterize_rect(instance_context* instance, const drawrect_context& rect) {
            //clipping (to prevent rendering outside of screen accidentally)

            //according to the checker, these cast proccess need to squeeze clamp in. (later)
            int x0 = static_cast<int>(rect.field.x);
            int y0 = static_cast<int>(rect.field.y);
            int x1 = x0 + static_cast<int>(rect.field.z);
            int y1 = y0 + static_cast<int>(rect.field.w);

            if (x0 < 0) x0 = 0;
            if (y0 < 0) y0 = 0;
            if (x1 > instance->width)  x1 = instance->width;
            if (y1 > instance->height) y1 = instance->height;

            if (x0 >= x1 || y0 >= y1) {
                return; //base guard (clipping)
            }

            uint32_t color = utilities::normalize_color(rect.color); //calculate it outside of loop so its lightweight isnt it? wait its working right?

            for (int y = y0; y < y1; ++y) {
                uint32_t* line = &instance->pixels[y * instance->stride];
                for (int x = x0; x < x1; ++x) {
                    line[x] = color;
                }
            }
        }

        inline bool resize_buffer(instance_context& instance, uint32_t* new_pixels, int32_t new_width, int32_t new_height, int32_t new_stride = 0) {
            if (new_pixels == nullptr || new_width <= 0 || new_height <= 0) {
                return false;
            }

            int32_t real_stride = (new_stride > 0) ? new_stride : new_width;

            if (instance.pixels != new_pixels || instance.width != new_width || instance.height != new_height || instance.stride != real_stride) {
                instance.pixels = new_pixels;
                instance.width = new_width;
                instance.height = new_height;
                instance.stride = real_stride;
            }

            return true;
        }

        static void flush(instance_context* instance) {
            if (!instance || !instance->pixels) {
                return;
            }

            for (std::size_t i = 0; i < instance->command_count; ++i) {
                const auto& cmd = instance->command_queue[i];
                switch (cmd.variant) {
                case command_variants::rect:
                    backend::rasterize_rect(instance, cmd.rect);
                    break;
                }
            }
            instance->command_count = 0;
        }
    }

    class engine {
    public:
        static bool drawrect(instance_context* instance, vector4 field, color32 color, float roundness) {
            if (!instance || instance->command_count >= MAX_COMMAND_QUEUE) {
                return false; //base guard
            }

            drawrect_context argument;
            argument.field = field;
            argument.color = color;
            argument.roundness = roundness;

            instance->command_queue[instance->command_count] = command_context(argument);
            instance->command_count++;
            return true;
        }

        static instance_context* createinstance(uint32_t* buffer, int width, int height, int stride = 0) {
            if (buffer == nullptr || width <= 0 || height <= 0) {
                return nullptr; //exception
            }

            for (std::size_t i = 0; i < MAX_INSTANCES; ++i) {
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
            if (instance == nullptr) {
                return; //base guard
            }

            //i have no clue how to destroy da instance i used to use std::vector but following to MISRA CPP/AUTOSAR,
            //dynamic obtainment of memory is officially prohibited ngl im cooked. i have to learn:joy:

            for (std::size_t i = 0; i < MAX_INSTANCES; ++i) {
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

            for (std::size_t i = 0; i < MAX_INSTANCES; ++i) {
                lucid2d::database::instances[i].instance.pixels = nullptr;
                lucid2d::database::instances[i].instance.command_count = 0;
                lucid2d::database::instances[i].active = false;
            }
        }
    };
}
