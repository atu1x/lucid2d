#pragma once
#include <cstdint>
#include <atomic>
#include <vector>
#include <variant>
#include <memory>

namespace lucid {
    struct vector2 { float x = 0.f, y = 0.f; };
    struct vector3 { float x = 0.f, y = 0.f, z = 0.f; };
    struct vector4 { float x = 0.f, y = 0.f, z = 0.f, w = 0.f; };

    struct color32 { uint8_t r = 0, g = 0, b = 0, a = 255; };


    struct screen_initalization_context { color32 color; };
    struct drawrect_context { vector4 field; color32 color; float roundness = 0.f; };
    using command_context = std::variant<screen_initalization_context, drawrect_context>;

    struct frame_buffer_context {
        uint32_t* pixels = nullptr;
        int width = 0;
        int height = 0;
        int stride = 0; //the number of pixels in a line
    };

    struct instance_context {
        frame_buffer_context frame_buffer;

        std::vector<command_context> command_queue;

        bool in_frame = false;
    };

    namespace database {
        inline std::atomic<bool> initialized{ false };
        inline std::vector<std::shared_ptr<instance_context>> instances = {};
    }
    
    namespace utilities {
        //0xAARRGGBB (for backend performance-acceleration)
        constexpr inline uint32_t normalize_color_format(color32 color) noexcept {
            return (static_cast<uint32_t>(color.a) << 24) | (static_cast<uint32_t>(color.r) << 16) | (static_cast<uint32_t>(color.g) << 8) | (static_cast<uint32_t>(color.b));
        }

        constexpr inline bool is_frame_valid(const instance_context& instance) noexcept {
            return
                (instance.frame_buffer.pixels != nullptr) &&
                (instance.frame_buffer.width > 0) &&
                (instance.frame_buffer.height > 0) &&
                (instance.frame_buffer.stride >= instance.frame_buffer.width);
        }

        inline bool is_instance_valid(const std::shared_ptr<instance_context>& instance) noexcept {
            return instance != nullptr;
        }
    }

    namespace backend {
        inline bool internal_init() {
            lucid::database::initialized = true;

            return true;
        }
    }

    class engine {
    public:
        static std::shared_ptr<instance_context> create_instance() {
            if (!lucid::database::initialized) backend::internal_init();
            
            auto instance = std::make_shared<instance_context>();
            
            lucid::database::instances.push_back(instance);
            return instance;
        }

        static bool begin_frame(const std::shared_ptr<instance_context>& instance) {
            if (!utilities::is_instance_valid(instance) || instance->in_frame) return false;
            instance->in_frame = true;
            instance->command_queue.clear();
            return true;
        }

        static bool resize_buffer(const std::shared_ptr<instance_context>& instance, uint32_t* new_pixels, int new_width, int new_height, int new_stride) {
            if (!lucid::utilities::is_instance_valid(instance)) return false;
            if (new_pixels == nullptr || new_width <= 0 || new_height <= 0) return false; //new frame checks

            //TODO/CONSIDERING: (because of maintainability of the output obligation of the log feature.)
            //if (!lucid::userdata::allow_calling_resize_buffer_inframe) {
            //  return false;
            //}
            //else {
            //  lucid::history::log("called inframe.", lucid::history::levels::warning);
            //}

            int real_stride = (new_stride == 0) ? new_width : new_stride;
            if (real_stride < new_width) return false;

            instance->frame_buffer.pixels = new_pixels;
            instance->frame_buffer.width = new_width;
            instance->frame_buffer.height = new_height;
            instance->frame_buffer.stride = real_stride;
            
            return true;
        }

        static bool end_frame(const std::shared_ptr<instance_context>& instance) {
            if (!instance->in_frame) return false;
            return true;
        }

        static bool destroy_instance(const std::shared_ptr<instance_context>& instance) {
            return std::erase(lucid::database::instances, instance) > 0;
        }

        static bool shutdown() {
            lucid::database::instances.clear();
            lucid::database::initialized = false;
            return true;
        }

        static void draw_rect(/*arg*/) {}
    };
}   
