/* Copyright 2026 Alix Boivin */

#include "../src/app.hpp"
#include "../src/utils/log.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>
#include <quill/Logger.h>
#include <quill/SimpleSetup.h>
#include <quill/LogFunctions.h>
#include <cassert>
#include <vulkan/vulkan_core.h>

namespace {
constexpr char kAppTitle[] = "Game";
constexpr uint32_t kWindowWidth = 800;
constexpr uint32_t kWindowHeight = 600;
}  // namespace

namespace app {
App::App(utils::Logger& logger) noexcept : logger_(logger) {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called App::App()");
#endif
    SDL_SetAppMetadata(kAppTitle, "0.0.1", "");
    SDL_Init(SDL_INIT_VIDEO);
    window_ = SDL_CreateWindow(kAppTitle, kWindowWidth, kWindowHeight,
                               SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
}

App::~App() noexcept {
#ifdef _DEBUG
    logger_.log(utils::Logger::Rank::Debug, "Called App::~App()");
#endif
    SDL_DestroyWindow(window_);
    SDL_Quit();
}

VkSurfaceKHR App::create_vulkan_surface(const VkInstance instance) const noexcept {
    VkSurfaceKHR surface;
    bool success = SDL_Vulkan_CreateSurface(window_, instance,
                                            nullptr, &surface);
    if (!success) {
        printf("Failed to create Vulkan surface: %s", SDL_GetError());
        abort();
    }
    return surface;
}

bool App::poll_event(SDL_Event& event) const noexcept {
    return SDL_PollEvent(&event);
}
}  // namespace app
