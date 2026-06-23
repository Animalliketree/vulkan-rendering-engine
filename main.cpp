/*
 * This file is part of the Vulkan Rendering Engine.
 *
 * Developed for Animalliketree's game engine.
 * 
 * This program uses the MIT license; see the LICENSE file at the root
 * directory of this repository for more details.
 */

#include <SDL3/SDL_events.h>
#include <quill/Logger.h>
#include <quill/SimpleSetup.h>
#include <quill/LogFunctions.h>

#include <chrono>

#include "src/app.hpp"
#include "src/graphics/vulkan_renderer.hpp"
#include "src/utils/dsa/stack_allocator.hpp"
#include "src/utils/dsa/double_stack_allocator.hpp"

int main() {
#ifdef _DEBUG
    printf("Calling main()\n");
#endif
    quill::Logger* logger = quill::simple_logger();

    app::App application;
    graphics::vk_renderer::VulkanRenderer renderer(application);

    utils::dsa::StackAllocator single_frame_allocator(128);
    utils::dsa::DoubleStackAllocator double_buf_allocator(128);

    float delta_time = 0.0f;
    bool done = false;
    while (!done) {
        SDL_Event event;
        const std::chrono::time_point kStartTime
            = std::chrono::high_resolution_clock::now();
        quill::info(logger, "FPS: {}", 1 / delta_time);

        single_frame_allocator.clear();
        double_buf_allocator.swapBuffers();
        double_buf_allocator.clearCurrentBuffer();

        while (application.pollEvent(event)) {
            switch (event.type) {
            case SDL_EVENT_QUIT:
                done = true;
                break;
            default:
                break;
            }
        }

        renderer.drawFrame();






        std::chrono::time_point end_time
            = std::chrono::high_resolution_clock::now();
        delta_time = std::chrono::duration<float>
            (end_time - kStartTime).count();
    }

    return 0;
}
