#pragma once

#include "platform/Platform.hpp"
#include "sdl_raii.hpp"

class SdlPlatform : public Platform
{
    sdl::App app;
    // Directory that contains the sprites and sounds directories, with a trailing separator.
    // Empty if the paths of the assets are used as they are (see findAssetsDir()).
    std::string assets_dir;

public:
    // Throws std::runtime_error if the assets cannot be found
    SdlPlatform();

    // Report an error that ends the program to the user: with a message box if possible, and
    // in the standard error stream
    static void showFatalError(std::string const &message);

    std::uint32_t getTicks() const override;
    std::string getPrefPath(std::string const &org, std::string const &app) const override;
    std::pair<int, int> getDisplayResolution() const override;
    void persistFiles() const override;

    std::unique_ptr<Renderer> createWindowAndRenderer(int width, int height,
                                                       WindowFlags flags) override;
    std::unique_ptr<Renderer> createOffscreenRenderer(int width, int height) override;
    std::unique_ptr<AudioDevice> createAudioDevice() override;
    std::unique_ptr<EventSource> createEventSource(std::uint32_t ticks_per_frame) override;
};
