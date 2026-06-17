/* Copyright 2026 Alix Boivin */

#include "../src/app.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <quill/Logger.h>
#include <quill/SimpleSetup.h>
#include <quill/LogFunctions.h>
#include <cassert>

namespace {
constexpr char kAppTitle[] = "Game";
constexpr uint32_t kWindowWidth = 800;
constexpr uint32_t kWindowHeight = 600;
}  // namespace

namespace app {
SDLWindow::SDLWindow() noexcept {
#ifdef _DEBUG
    printf("Calling SDLWindow constructor\n");
#endif
    SDL_SetAppMetadata(kAppTitle, "0.0.1", "");
    SDL_Init(SDL_INIT_VIDEO);
    window_ = SDL_CreateWindow(kAppTitle, kWindowWidth, kWindowHeight,
                            SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    if (window_ == nullptr) {
        quill::Logger* log = quill::simple_logger();
        quill::error(log, "Failed to create SDL window: {}", SDL_GetError());
    }

    assert(window_ != nullptr);
}

bool App::pollEvent(SDL_Event& event) noexcept {
#ifdef _DEBUG
    printf("Calling method App::pollEvent(event)\n");
#endif
    return SDL_PollEvent(&event);
}
}  // namespace app
