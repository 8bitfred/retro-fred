#include "SdlPlatform.hpp"
#include "SdlRenderer.hpp"
#include "SdlAudioDevice.hpp"
#include "SdlEventSource.hpp"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <vector>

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

namespace
{
#if defined(__EMSCRIPTEN__) || defined(SDL_PLATFORM_ANDROID)
    // The assets are not in the file system of the device: in the web version they are in
    // the virtual file system created by Emscripten, and in Android they are in the APK,
    // which SDL opens when it cannot find a relative path. In both cases the paths of the
    // assets are used as they are.
    std::string findAssetsDir()
    {
        return "";
    }
#else
    // The assets are found by the game in the directories sprites and sounds of the assets
    // directory. This file tells if a directory is the assets directory.
    constexpr char const *marker_file = "sprites/splash_screen.png";

    bool fileExists(std::string const &path)
    {
        SDL_PathInfo info;
        return SDL_GetPathInfo(path.c_str(), &info) && info.type == SDL_PATHTYPE_FILE;
    }

    std::string withSeparator(std::string dir)
    {
        if (!dir.empty() && dir.back() != '/' && dir.back() != '\\')
            dir += '/';
        return dir;
    }

    // Find the directory that contains the assets, looking in these places in order:
    //
    // - The directory in the environment variable RETRO_FRED_ASSETS.
    // - The directory of the executable. This is the base path of SDL, which is the
    //   resources directory in the macOS and iOS bundles. The packages of the game (zip,
    //   tarball, bundles, installers) have the assets there.
    // - The parent directories of the directory of the executable: in the build directory
    //   the executable is in the cpp directory (or in cpp/Release with Visual Studio) and
    //   the assets are in the build directory.
    // - The current directory.
    //
    // Throws std::runtime_error with a message for the user if they are not found.
    std::string findAssetsDir()
    {
        std::vector<std::string> candidates;
        if (auto const env = SDL_getenv("RETRO_FRED_ASSETS"); env && *env)
            candidates.push_back(withSeparator(env));
        if (auto const base_path = SDL_GetBasePath())
        {
            std::string const base(base_path);
            candidates.push_back(base);
            candidates.push_back(base + "../");
            candidates.push_back(base + "../../");
        }
        if (auto const cwd = SDL_GetCurrentDirectory())
        {
            candidates.push_back(withSeparator(cwd));
            SDL_free(cwd);
        }
        // Do not repeat directories (the current directory is often the executable directory)
        std::vector<std::string> unique_candidates;
        for (auto &dir : candidates)
            if (std::find(unique_candidates.begin(), unique_candidates.end(), dir) ==
                unique_candidates.end())
                unique_candidates.push_back(std::move(dir));
        candidates = std::move(unique_candidates);
        for (auto const &dir : candidates)
            if (fileExists(dir + marker_file))
                return dir;

        std::string message = "Cannot find the game data (the sprites and sounds directories). "
                              "These directories were searched:\n";
        for (auto const &dir : candidates)
            message += "\n    " + dir;
        message += "\n\nReinstall the game, or set the environment variable "
                   "RETRO_FRED_ASSETS to the directory that contains them.";
        throw std::runtime_error(message);
    }
#endif
}

SdlPlatform::SdlPlatform() : assets_dir(findAssetsDir())
{
}

void SdlPlatform::showFatalError(std::string const &message)
{
    std::cerr << "Retro-Fred: " << message << std::endl;
    if (!SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Retro-Fred", message.c_str(), nullptr))
        std::cerr << "Cannot show the message box: " << SDL_GetError() << std::endl;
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
    return std::make_unique<SdlRenderer>(std::move(win), std::move(rend), assets_dir);
}

std::unique_ptr<Renderer> SdlPlatform::createOffscreenRenderer(int width, int height)
{
    sdl::SurfacePtr surface(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA8888));
    sdl::RendererPtr renderer(SDL_CreateSoftwareRenderer(surface));
    return std::make_unique<SdlRenderer>(std::move(surface), std::move(renderer), assets_dir);
}

std::unique_ptr<AudioDevice> SdlPlatform::createAudioDevice()
{
    return std::make_unique<SdlAudioDevice>(assets_dir);
}

std::unique_ptr<EventSource> SdlPlatform::createEventSource(std::uint32_t ticks_per_frame)
{
    return std::make_unique<SdlEventSource>(ticks_per_frame);
}
