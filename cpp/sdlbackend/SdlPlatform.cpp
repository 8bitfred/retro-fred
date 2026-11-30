#include "SdlPlatform.hpp"
#include "SdlRenderer.hpp"
#include "SdlAudioDevice.hpp"
#include "SdlEventSource.hpp"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#ifdef SDL_PLATFORM_APPLE
#include <unistd.h>
#endif

namespace
{
    SDL_WindowFlags toSdlWindowFlags(WindowFlags flags)
    {
        SDL_WindowFlags result = 0;
        if (flags & WindowFlags::HIGH_DPI)
            result |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
        if (flags & WindowFlags::RESIZABLE)
            result |= SDL_WINDOW_RESIZABLE;
        if (flags & WindowFlags::BORDERLESS)
            result |= SDL_WINDOW_BORDERLESS;
        if (flags & WindowFlags::FULLSCREEN_DESKTOP)
            result |= SDL_WINDOW_FULLSCREEN;
        return result;
    }
}

SdlPlatform::SdlPlatform()
{
#ifdef SDL_PLATFORM_APPLE
    // The game opens its sprites and sounds with paths relative to the working directory. An
    // app bundle that is started from the Finder (or the Dock) starts in the root directory,
    // and the assets are in the resources directory of the bundle: change to it. This applies
    // to the bundles made by CMake (cpack) too, since the startup executable is the program
    // itself, and not a script that changes to that directory.
    if (access("sprites", F_OK) != 0)
        if (auto const base_path = SDL_GetBasePath())
            if (chdir(base_path) != 0)
                SDL_Log("Cannot change to the directory %s", base_path);
#endif
}

std::uint32_t SdlPlatform::getTicks() const
{
    return static_cast<std::uint32_t>(SDL_GetTicks());
}

std::string SdlPlatform::getPrefPath(std::string const &org, std::string const &app_name) const
{
    auto pref_path_ptr = SDL_GetPrefPath(org.c_str(), app_name.c_str());
    std::string pref_path_str(pref_path_ptr);
    SDL_free(pref_path_ptr);
    return pref_path_str;
}

void SdlPlatform::persistFiles() const
{
#ifdef __EMSCRIPTEN__
    // /libsdl is mounted on IndexedDB (see emscripten/shell.html)
    EM_ASM(FS.syncfs(false, function (err) {
        if (err) console.error('Cannot save the files', err);
    }));
#endif
}

std::pair<int, int> SdlPlatform::getDisplayResolution() const
{
    auto display_mode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
    if (!display_mode)
        throw sdl::Error();
    return {display_mode->w, display_mode->h};
}

std::unique_ptr<Renderer> SdlPlatform::createWindowAndRenderer(int width, int height,
                                                                WindowFlags flags)
{
    auto [win, rend] = sdl::createWindowAndRenderer("", width, height, toSdlWindowFlags(flags));
    return std::make_unique<SdlRenderer>(std::move(win), std::move(rend));
}

std::unique_ptr<Renderer> SdlPlatform::createOffscreenRenderer(int width, int height)
{
    sdl::SurfacePtr surface(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA8888));
    sdl::RendererPtr renderer(SDL_CreateSoftwareRenderer(surface));
    return std::make_unique<SdlRenderer>(std::move(surface), std::move(renderer));
}

std::unique_ptr<AudioDevice> SdlPlatform::createAudioDevice()
{
    return std::make_unique<SdlAudioDevice>();
}

std::unique_ptr<EventSource> SdlPlatform::createEventSource(std::uint32_t ticks_per_frame)
{
    return std::make_unique<SdlEventSource>(ticks_per_frame);
}
