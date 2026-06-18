/* Copyright 2026 Alix Boivin */

#ifndef SRC_APP_HPP_
#define SRC_APP_HPP_

#include <SDL3/SDL.h>
#include <volk.h>

namespace app {
class App {
 public:
    App() noexcept;
    App(const App&) = delete;
    ~App() noexcept;
    App& operator=(const App&) = delete;

    VkSurfaceKHR createVulkanSurface(const VkInstance) const noexcept;
    bool pollEvent(SDL_Event& event) const noexcept;

 private:
    SDL_Window* window_;
};
}  // namespace app

#endif  // SRC_APP_HPP_
