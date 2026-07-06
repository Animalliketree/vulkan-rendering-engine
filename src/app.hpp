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

    VkSurfaceKHR create_vulkan_surface(const VkInstance) const noexcept;
    bool poll_event(SDL_Event& event) const noexcept;

 private:
    SDL_Window* window_;
};
}  // namespace app

#endif  // SRC_APP_HPP_
