#pragma once
#include <cstdint>
#include <atomic>
#include <vector>
#include <variant>
#include <memory>
#include <cmath>
#include <algorithm>
#include <mutex>

namespace lucid {
    struct vector2 { float x = 0.f, y = 0.f; };
    struct vector3 { float x = 0.f, y = 0.f, z = 0.f; };
    struct vector4 { float x = 0.f, y = 0.f, z = 0.f, w = 0.f; };

    struct color32 { uint8_t r = 0, g = 0, b = 0, a = 255; };

    struct screen_initialization_context { color32 color; };
    struct drawrect_context { vector4 field; color32 color; float roundness = 0.f; };
    using command_context = std::variant<screen_initialization_context, drawrect_context>;

    struct frame_buffer_context {
        uint32_t* pixels = nullptr;
        int width = 0;
        int height = 0;
        int stride = 0; //the number of pixels in a line
        color32 screen_initialization_color;
    };

    struct instance_context {
        frame_buffer_context frame_buffer;

        std::vector<command_context> command_queue;

        bool in_frame = false;
    };

    namespace database {
        inline std::mutex mutex;
        inline bool initialized = false;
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
        
        inline void clear_buffer(frame_buffer_context& frame_buffer, const screen_initialization_context& command) {
            uint32_t color = utilities::normalize_color_format({ command.color.r, command.color.g, command.color.b, command.color.a });

            if (frame_buffer.stride == frame_buffer.width) {
                const size_t total_pixels = static_cast<size_t>(frame_buffer.width) * static_cast<size_t>(frame_buffer.height);
                std::fill(frame_buffer.pixels, frame_buffer.pixels + total_pixels, color);
            }
            else {
                for (int y = 0; y < frame_buffer.height; ++y) {
                    uint32_t* line = frame_buffer.pixels + (static_cast<size_t>(y) * frame_buffer.stride);
                    std::fill(line, line + frame_buffer.width, color);
                }
            }
        }

        inline void rasterize_rect(frame_buffer_context& frame_buffer, const drawrect_context& rect) {
            int x0 = static_cast<int>(std::floor(rect.field.x));
            int y0 = static_cast<int>(std::floor(rect.field.y));
            int x1 = static_cast<int>(std::floor(rect.field.x + rect.field.z));
            int y1 = static_cast<int>(std::floor(rect.field.y + rect.field.w));
            x0 = std::clamp(x0, 0, frame_buffer.width);
            y0 = std::clamp(y0, 0, frame_buffer.height);
            x1 = std::clamp(x1, 0, frame_buffer.width);
            y1 = std::clamp(y1, 0, frame_buffer.height);

            if (x0 >= x1 || y0 >= y1) return;

            uint32_t color = utilities::normalize_color_format(rect.color);
            for (int y = y0; y < y1; ++y) {
                uint32_t* line = frame_buffer.pixels + (static_cast<size_t>(y) * frame_buffer.stride);
                std::fill(line + x0, line + x1, color);
            }
        }

        inline void flush(instance_context& instance) {
            for (const auto& command : instance.command_queue) {
                if (const auto* screen_initialization = std::get_if<screen_initialization_context>(&command)) {
                    lucid::backend::clear_buffer(instance.frame_buffer, *screen_initialization);
                }
                else if (const auto* drawrect = std::get_if<drawrect_context>(&command)) {
                    lucid::backend::rasterize_rect(instance.frame_buffer, *drawrect);
                }
            }
        }
    }

    class engine {
    public:
        static std::shared_ptr<instance_context> create_instance(uint32_t* pixels = nullptr, int width = 0, int height = 0, int stride = 0, color32 screen_initialization_color = { 0, 0, 0, 255 }) {
            std::scoped_lock lock(database::mutex);

            if (!lucid::database::initialized) backend::internal_init();
            
            auto instance = std::make_shared<instance_context>();
            
            instance->frame_buffer.pixels = pixels;
            instance->frame_buffer.width = width;
            instance->frame_buffer.height = height;
            instance->frame_buffer.stride = stride;
            instance->frame_buffer.screen_initialization_color = screen_initialization_color;

            lucid::database::instances.push_back(instance);
            return instance;
        }

        static bool begin_frame(const std::shared_ptr<instance_context>& instance) {
            if (!utilities::is_instance_valid(instance) || instance->in_frame) return false;
            
            instance->in_frame = true;
            instance->command_queue.clear();

            instance->command_queue.push_back(screen_initialization_context{ instance->frame_buffer.screen_initialization_color });

            return true;
        }

        static bool resize_buffer(const std::shared_ptr<instance_context>& instance, uint32_t* new_pixels, int new_width, int new_height, int new_stride) {
            if (!lucid::utilities::is_instance_valid(instance)) return false;
            if (new_pixels == nullptr || new_width <= 0 || new_height <= 0) return false; //new frame checks

            int real_stride = (new_stride == 0) ? new_width : new_stride;
            if (real_stride < new_width) return false;

            instance->frame_buffer.pixels = new_pixels;
            instance->frame_buffer.width = new_width;
            instance->frame_buffer.height = new_height;
            instance->frame_buffer.stride = real_stride;
            
            return true;
        }

        static bool end_frame(const std::shared_ptr<instance_context>& instance) {
            if (!utilities::is_instance_valid(instance) || !instance->in_frame) return false;

            if (utilities::is_frame_valid(*instance)) lucid::backend::flush(*instance);

            instance->command_queue.clear();
            instance->in_frame = false;
            return true;
        }

        static bool destroy_instance(const std::shared_ptr<instance_context>& instance) {
            if (!utilities::is_instance_valid(instance)) return false;
            std::scoped_lock lock(database::mutex);
            return std::erase(database::instances, instance) > 0;
        }

        static void shutdown() {
            std::scoped_lock lock(database::mutex);
            database::instances.clear();
            database::initialized = false;
        }

        static bool draw_rect(const std::shared_ptr<instance_context>& instance, vector4 field, color32 color, float roundness = 0.f) {
            if (!utilities::is_instance_valid(instance) || !instance->in_frame) return false;
            if (!std::isfinite(field.x) || !std::isfinite(field.y) || !std::isfinite(field.z) || !std::isfinite(field.w)) return false;
            if (field.z <= 0.f || field.w <= 0.f) return false;

            instance->command_queue.push_back(drawrect_context{ field, color, roundness });
            return true;
        }
    };
}
