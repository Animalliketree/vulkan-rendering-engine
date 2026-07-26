/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include <SDL3/SDL_events.h>

#include <chrono>

#include "../src/app.hpp"
#include "../src/graphics/vulkan_renderer.hpp"
#include "../src/utils/dsa/stack_allocator.hpp"
#include "../src/utils/dsa/double_stack_allocator.hpp"
#include "../src/utils/log.hpp"

int main() {
    utils::Logger logger;
#ifdef _DEBUG
    logger.log(utils::Logger::Rank::Debug, "Calling main()");
#endif
    app::App application(logger);
    graphics::VulkanRenderer renderer(application, logger);

    utils::dsa::StackAllocator single_frame_allocator(128);
    utils::dsa::DoubleStackAllocator double_buf_allocator(128);

    float delta_time = 0.0f;
    while (true) {
        SDL_Event event;
        const std::chrono::time_point kStartTime = std::chrono::high_resolution_clock::now();

        single_frame_allocator.clear();
        double_buf_allocator.swap_buffers();
        double_buf_allocator.clear_current_buffer();

        while (application.poll_event(event)) {
            switch (event.type) {
            case SDL_EVENT_QUIT:
                return 0;
            default:
                continue;
            }
        }

        renderer.draw_frame(delta_time);

        std::chrono::time_point end_time = std::chrono::high_resolution_clock::now();
        delta_time = std::chrono::duration<float>(end_time - kStartTime).count();
    }

    return 0;
}
