#include "SdlRenderer.hpp"
#include "SdlTexture.hpp"
#include "SdlSurface.hpp"
#include <stdexcept>
#include <cmath>

namespace
{
    SDL_Rect toSdlRect(Rect const &r)
    {
        return SDL_Rect{r.x, r.y, r.w, r.h};
    }

    SDL_FRect toSdlFRect(Rect const &r)
    {
        return SDL_FRect{static_cast<float>(r.x), static_cast<float>(r.y),
                         static_cast<float>(r.w), static_cast<float>(r.h)};
    }

    SDL_Texture *sdlTextureOf(Texture &texture)
    {
        return static_cast<SdlTexture &>(texture).get();
    }
}

std::unique_ptr<Texture> SdlRenderer::loadTexture(std::string const &path)
{
    auto const full_path = assets_dir + path;
    sdl::TexturePtr texture(IMG_LoadTexture(renderer, full_path.c_str()));
    if (!texture)
        throw std::runtime_error("Cannot load " + full_path + ": " + SDL_GetError());
    // SDL3 defaults new textures to linear filtering (SDL2 defaulted to nearest-neighbor).
    // This is pixel art rendered at a large integer-ish scale: linear filtering blurs it and
    // bleeds adjacent sprite-sheet tiles into each other at their edges.
    if (!SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST))
        throw sdl::Error();
    return std::make_unique<SdlTexture>(std::move(texture));
}

std::unique_ptr<Surface> SdlRenderer::loadSurface(std::string const &path)
{
    auto const full_path = assets_dir + path;
    sdl::SurfacePtr surface(IMG_Load(full_path.c_str()));
    if (!surface)
        throw std::runtime_error("Cannot load " + full_path + ": " + SDL_GetError());
    return std::make_unique<SdlSurface>(std::move(surface));
}

std::unique_ptr<Texture> SdlRenderer::createTargetTexture(int width, int height)
{
    sdl::TexturePtr texture(SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                              SDL_TEXTUREACCESS_TARGET, width, height));
    // The content is scaled by a non-integer factor when it is drawn: use nearest-neighbor
    // scaling so that the pixels stay sharp (see loadTexture())
    if (!SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST))
        throw sdl::Error();
    if (!SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE))
        throw sdl::Error();
    return std::make_unique<SdlTexture>(std::move(texture));
}

void SdlRenderer::setRenderTarget(Texture *target)
{
    if (!SDL_SetRenderTarget(renderer, target ? sdlTextureOf(*target) : nullptr))
        throw sdl::Error();
    // SDL keeps a separate viewport and scale for each target: start from a known state
    viewport_rect.reset();
    scale_x = scale_y = 1;
    SDL_SetRenderViewport(renderer, nullptr);
    SDL_SetRenderScale(renderer, 1, 1);
}

void SdlRenderer::renderClear()
{
    if (!SDL_RenderClear(renderer))
        throw sdl::Error();
}

void SdlRenderer::renderCopy(Texture &texture, Rect const *src, Rect const *dst, bool hflip)
{
    SDL_FRect sdl_src, sdl_dst;
    SDL_FRect const *sdl_src_ptr = nullptr;
    SDL_FRect const *sdl_dst_ptr = nullptr;
    if (src)
    {
        sdl_src = toSdlFRect(*src);
        sdl_src_ptr = &sdl_src;
    }
    if (dst)
    {
        sdl_dst = toSdlFRect(*dst);
        sdl_dst_ptr = &sdl_dst;
    }
    if (!SDL_RenderTextureRotated(renderer, sdlTextureOf(texture), sdl_src_ptr, sdl_dst_ptr, 0,
                                  nullptr, hflip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE))
        throw sdl::Error();
}

void SdlRenderer::renderFillRect(Rect const *rect, Color const &color)
{
    auto blend_mode = color.a == 0xff ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND;
    sdl::ColorGuard color_guard(renderer, color.r, color.g, color.b, color.a, blend_mode);
    if (!rect)
    {
        if (!SDL_RenderFillRect(renderer, nullptr))
            throw sdl::Error();
        return;
    }
    auto sdl_rect = toSdlFRect(*rect);
    if (!SDL_RenderFillRect(renderer, &sdl_rect))
        throw sdl::Error();
}

void SdlRenderer::renderDrawRect(Rect const &rect, Color const &color)
{
    auto blend_mode = color.a == 0xff ? SDL_BLENDMODE_NONE : SDL_BLENDMODE_BLEND;
    sdl::ColorGuard color_guard(renderer, color.r, color.g, color.b, color.a, blend_mode);
    auto sdl_rect = toSdlFRect(rect);
    if (!SDL_RenderRect(renderer, &sdl_rect))
        throw sdl::Error();
}

void SdlRenderer::setTextureColorMod(Texture &texture, Color const &color)
{
    if (!SDL_SetTextureColorMod(sdlTextureOf(texture), color.r, color.g, color.b))
        throw sdl::Error();
}

void SdlRenderer::setTextureAlphaMod(Texture &texture, std::uint8_t alpha)
{
    if (!SDL_SetTextureAlphaMod(sdlTextureOf(texture), alpha))
        throw sdl::Error();
}

void SdlRenderer::applyViewport()
{
    if (!viewport_rect)
    {
        SDL_SetRenderViewport(renderer, nullptr);
        return;
    }
    // SDL3 multiplies every component of the viewport rect (origin and size) by the current
    // render scale. We were asked for a rect in raw pixels, so pre-divide all of it by the
    // scale so that SDL's multiplication recovers the pixel rect we were asked for.
    Rect compensated{
        static_cast<int>(std::lround(viewport_rect->x / scale_x)),
        static_cast<int>(std::lround(viewport_rect->y / scale_y)),
        static_cast<int>(std::lround(viewport_rect->w / scale_x)),
        static_cast<int>(std::lround(viewport_rect->h / scale_y))};
    auto sdl_rect = toSdlRect(compensated);
    SDL_SetRenderViewport(renderer, &sdl_rect);
}

void SdlRenderer::setViewport(Rect const *viewport)
{
    viewport_rect = viewport ? std::optional<Rect>(*viewport) : std::nullopt;
    applyViewport();
}

void SdlRenderer::setScale(float scale_x_, float scale_y_)
{
    scale_x = scale_x_;
    scale_y = scale_y_;
    SDL_SetRenderScale(renderer, scale_x, scale_y);
    applyViewport();
}

std::pair<int, int> SdlRenderer::getOutputSize() const
{
    int w, h;
    if (!SDL_GetRenderOutputSize(renderer, &w, &h))
        throw sdl::Error();
    return {w, h};
}

Rect SdlRenderer::getSafeArea() const
{
    auto [output_w, output_h] = getOutputSize();
    Rect const whole_output{0, 0, output_w, output_h};
    // In landscape orientation the whole output is used: the game is not covered by the
    // camera notch, and the margins at the sides and the bottom are not worth the space
    if (!window || output_w >= output_h)
        return whole_output;
    SDL_Rect safe_area;
    int window_w, window_h;
    if (!SDL_GetWindowSafeArea(window, &safe_area) ||
        !SDL_GetWindowSize(window, &window_w, &window_h) || window_w <= 0 || window_h <= 0)
        return whole_output;
    // In portrait orientation only exclude the top of the screen (the status bar and the
    // camera notch), and ignore the rest of the safe area (sides, home indicator). The safe
    // area is in window coordinates, which are points (not pixels) in high DPI windows:
    // convert the top to output pixels, rounding inwards so that it stays inside the safe
    // area.
    auto top = static_cast<int>(std::ceil(safe_area.y * static_cast<double>(output_h) / window_h));
    if (top <= 0 || top >= output_h)
        return whole_output;
    return {0, top, output_w, output_h - top};
}

double SdlRenderer::getPixelsPerInch() const
{
    if (!window)
        return 0;
    // SDL3 does not report the physical size of the screen. The display scale is the
    // number of pixels for each unit of content of the "standard" size, which is about 1/160
    // of an inch on phones and tablets (a point on iOS, a density-independent pixel on
    // Android), and 1/96 of an inch on other platforms (see the SDL_GetDisplayDPI() entry in
    // docs/README-migration.md in the SDL3 source)
#if defined(SDL_PLATFORM_IOS) || defined(SDL_PLATFORM_ANDROID)
    constexpr double UNITS_PER_INCH = 160;
#else
    constexpr double UNITS_PER_INCH = 96;
#endif
    auto display_scale = SDL_GetWindowDisplayScale(window);
    return display_scale > 0 ? display_scale * UNITS_PER_INCH : 0;
}

void SdlRenderer::setWindowSize(int width, int height)
{
    if (!window)
        return;
    if (!SDL_SetWindowSize(window, width, height))
        throw sdl::Error();
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    // The window manager can apply the change asynchronously: wait for it, so that the
    // output size reflects the new window size
    SDL_SyncWindow(window);
}

void SdlRenderer::setTitle(std::string const &title)
{
    if (window)
        SDL_SetWindowTitle(window, title.c_str());
}

void SdlRenderer::setIcon(Surface const &icon)
{
    if (window)
        SDL_SetWindowIcon(window, static_cast<SdlSurface const &>(icon).get());
}

void SdlRenderer::saveAsPNG(std::string const &path) const
{
    if (!offscreen_surface)
        throw std::logic_error("SdlRenderer::saveAsPNG: not an offscreen renderer");
    // Unlike SDL2, SDL3's software renderer buffers draws and only writes them through to
    // the backing surface on present -- flush before reading the surface back out.
    if (!SDL_RenderPresent(renderer))
        throw sdl::Error();
    if (!IMG_SavePNG(offscreen_surface, path.c_str()))
        throw sdl::Error();
}

void SdlRenderer::present()
{
    SDL_RenderPresent(renderer);
}
