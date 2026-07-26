/* Copyright 2026 Alix Boivin */

#ifndef SRC_APP_HPP_
#define SRC_APP_HPP_

#include "../src/utils/log.hpp"
#include <SDL3/SDL.h>
#include <volk.h>

namespace app {
class App {
 public:
    static constexpr char TITLE[] = "Vulkan Engine";

    App(utils::Logger&) noexcept;
    App(const App&) = delete;
    ~App() noexcept;

    VkSurfaceKHR
    create_vulkan_surface(const VkInstance) const noexcept;

    bool
    poll_event(SDL_Event&) const noexcept;

 private:
    utils::Logger& logger_;
    SDL_Window* window_;
};
}  // namespace app

#endif  // SRC_APP_HPP_
