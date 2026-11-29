#include "DisplayConfig.hpp"
#include "platform/Platform.hpp"
#include "Coord.hpp"
#include "Config.hpp"
#include "Controller.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace
{
    // Maximum width of the game window, in game pixels, in full map mode when the size of
    // the window is fixed (e.g. a phone screen), in portrait and landscape orientations.
    // The window is scaled up to fill the screen, so this determines how much of the map is
    // visible. On screens with enough pixels per inch the game window can be wider, as long
    // as Fred is at least FULL_MAP_MIN_FRED_INCHES on the screen.
    constexpr int FULL_MAP_MAX_WIDTH_PORTRAIT = 512;
    constexpr int FULL_MAP_MAX_WIDTH_LANDSCAPE = 1024;
    // Minimum size of Fred on the screen in full map mode (see above): Fred is 4x4 characters
    constexpr double FULL_MAP_MIN_FRED_INCHES = 1.0 / 8;
    constexpr int FRED_SIZE_PIXELS = 4 * MapPos::PIXELS_PER_CHAR;
    // scoreboard strip at the top of the window in portrait orientation (see
    // DisplayConfig::scoreboard_on_top), in units of the scoreboard scale: the height of the
    // 5 rows of
    // characters (the border of the game frame below it separates it from the game), and the
    // minimum width (the width of the four columns of
    // scoreboard blocks plus a small gap between them)
    constexpr int SCOREBOARD_ROWS_HEIGHT = 5 * MapPos::PIXELS_PER_CHAR;
    constexpr int SCOREBOARD_MIN_WIDTH = 24 * MapPos::PIXELS_PER_CHAR;
}

int DisplayConfig::getScoreboardHeight() const
{
    return scoreboard_on_top
               ? (SCOREBOARD_ROWS_HEIGHT + getScoreboardTopMargin()) * scoreboard_scale
               : 0;
}

// Row of border above the scoreboard, in units of the scoreboard scale
int DisplayConfig::getScoreboardTopMargin() const
{
    return MapPos::PIXELS_PER_CHAR;
}

// In the full map and full size modes, in portrait orientation (the window is narrower than
// tall) the scoreboard is shown as a strip at the top of the window instead of at the right
// side of the game window. game_w is the width of the game window.
void DisplayConfig::updateScoreboard(MapMode new_mode, int game_w)
{
    auto const safe_area = getSafeArea();
    scoreboard_on_top = new_mode != MapMode::NORMAL && safe_area.w < safe_area.h;
    scoreboard_scale =
        std::clamp(game_w / SCOREBOARD_MIN_WIDTH, 1, std::max(window_frame_scale, 1));
}

void DisplayConfig::initWindowAndRenderer(Platform &platform, int width, int height,
                                          WindowFlags flags)
{
    renderer = platform.createWindowAndRenderer(width, height, flags);
}

// Size of a window with the whole map, with the current scale of the window frame and
// the scoreboard at the top of the window or at its right side
std::pair<int, int> DisplayConfig::getFullMapSize(Config const &cfg, bool on_top,
                                                  int sb_scale) const
{
    // Size of the scoreboard and the window frame, in characters
    // (with the scoreboard on top there is nothing at the side, the scoreboard is a strip at
    // the top)
    auto frame_x_size = (on_top ? 2 : (1 + Config::SCOREBOARD_WIDTH)) * MapPos::PIXELS_PER_CHAR;
    auto frame_y_size = (1 + 1) * MapPos::PIXELS_PER_CHAR;
    // Map width in characters: the map width in cells, plus one extra cell on each side
    // of the map (so we show a block of sand on each side of the map)
    auto map_width_pixels = (cfg.map_width + 2) * MapPos::CELL_WIDTH_PIXELS;
    // Map height in characters: the map height in cells, plus one extra cell on each side
    // of the map (so we show a block of sand on the bottom and a block of sky on top)
    auto map_height_pixels = (cfg.map_height + 2) * MapPos::CELL_HEIGHT_PIXELS;
    auto sb_height =
        on_top ? (SCOREBOARD_ROWS_HEIGHT + getScoreboardTopMargin()) * sb_scale : 0;
    return {frame_x_size * window_frame_scale + map_width_pixels,
            frame_y_size * window_frame_scale + map_height_pixels + sb_height};
}

std::pair<int, int> DisplayConfig::getFullMapSize(Config const &cfg) const
{
    return getFullMapSize(cfg, scoreboard_on_top, scoreboard_scale);
}

// Scale of the window frame (and scoreboard) in full map mode with a window that can have
// any size: the frame must be legible when the map is shown at scale 1
int DisplayConfig::getFullMapFrameScale(Config const &cfg) const
{
    auto [display_w, display_h] = display_resolution;
    auto scale_w = static_cast<int>(static_cast<double>(display_w * .6 / cfg.logical_width));
    auto scale_h = static_cast<int>(static_cast<double>(display_h * .6 / cfg.logical_height));
    return std::max(std::min(scale_w, scale_h), 1);
}

std::pair<int, int> DisplayConfig::getFullMapWindowSize(Config const &cfg) const
{
    auto [display_w, display_h] = display_resolution;
    auto const limit_w = display_w * 19 / 20, limit_h = display_h * 19 / 20;
    // The scoreboard is at the top if the window is narrower than tall (see
    // updateScoreboard()): the window has the size for that layout, unless it is not
    // portrait, in which case the scoreboard is at the right side.
    auto const top_scale = std::clamp(
        getFullMapSize(cfg, true, 1).first / SCOREBOARD_MIN_WIDTH, 1, window_frame_scale);
    auto [top_w, top_h] = getFullMapSize(cfg, true, top_scale);
    top_w = std::min(top_w, limit_w);
    top_h = std::min(top_h, limit_h);
    if (top_w < top_h)
        return {top_w, top_h};
    auto [side_w, side_h] = getFullMapSize(cfg, false, 1);
    return {std::min(side_w, limit_w), std::min(side_h, limit_h)};
}

int DisplayConfig::getNormalScale(Config const &cfg) const
{
    auto [display_w, display_h] = display_resolution;
    auto scale_w = static_cast<int>(static_cast<double>(display_w * .8 / cfg.logical_width));
    auto scale_h = static_cast<int>(static_cast<double>(display_h * .8 / cfg.logical_height));
    return std::max(std::min(scale_w, scale_h), 1);
}

std::pair<int, int> DisplayConfig::getNormalWindowSize(Config const &cfg) const
{
    auto scale = getNormalScale(cfg);
    return {cfg.logical_width * scale, cfg.logical_height * scale};
}

// Layout of the screen in full map mode, for a window that can have any size: the map is
// shown at scale 1, and the window frame is scaled up
void DisplayConfig::setFullMapLayout(Config const &cfg)
{
    window_frame_scale = getFullMapFrameScale(cfg);
    auto const safe_area = getSafeArea();
    updateScoreboard(MapMode::FULL_MAP, safe_area.w);
    auto [max_w, max_h] = getFullMapSize(cfg);
    game_window_w = std::min(max_w, safe_area.w);
    game_window_h = std::min(max_h, safe_area.h);
    reserved_side = reserved_bottom = 0;
}

// Layout of the screen in normal mode: the original screen, scaled to fit the window
void DisplayConfig::setNormalLayout(Config const &cfg)
{
    game_window_w = cfg.logical_width;
    game_window_h = cfg.logical_height;
    window_frame_scale = 1;
    scoreboard_on_top = false;
    scoreboard_scale = 1;
    reserved_side = reserved_bottom = 0;
}

void DisplayConfig::initFullMapMode(Platform &platform, Config const &cfg)
{
    // The size of the window depends on the scale of the window frame
    window_frame_scale = getFullMapFrameScale(cfg);

    WindowFlags window_flags = cfg.high_dpi ? WindowFlags::HIGH_DPI : WindowFlags::NONE;
    if (cfg.user_window_size)
        initWindowAndRenderer(platform, cfg.window_width, cfg.window_height,
                              window_flags | WindowFlags::RESIZABLE | WindowFlags::BORDERLESS);
    else
    {
        auto [width, height] = getFullMapWindowSize(cfg);
        initWindowAndRenderer(platform, width, height, window_flags | WindowFlags::RESIZABLE);
    }
    setFullMapLayout(cfg);
}

void DisplayConfig::initNormalMode(Platform &platform, Config const &cfg)
{
    auto [display_w, display_h] = display_resolution;
    WindowFlags window_flags = cfg.high_dpi ? WindowFlags::HIGH_DPI : WindowFlags::NONE;
    int width = display_w, height = display_h;
    if (cfg.full_screen)
        // Also mark the window as resizable: on Android, SDL only allows the device to be
        // rotated if the window is resizable (otherwise it locks the orientation the app
        // was started in).
        window_flags = window_flags | WindowFlags::FULLSCREEN_DESKTOP | WindowFlags::RESIZABLE;
    else if (cfg.user_window_size)
    {
        width = cfg.window_width;
        height = cfg.window_height;
        window_flags = window_flags | WindowFlags::BORDERLESS;
    }
    else
    {
        std::tie(width, height) = getNormalWindowSize(cfg);
        window_flags = window_flags | WindowFlags::RESIZABLE;
    }
    initWindowAndRenderer(platform, width, height, window_flags);
    setNormalLayout(cfg);
}

DisplayConfig::DisplayConfig(Config const &cfg, Platform &platform)
    : display_resolution(platform.getDisplayResolution())
    , fixed_window(cfg.fixed_window_size)
    , resizable_window(!cfg.fixed_window_size && !cfg.full_screen && !cfg.user_window_size)
    , mode(cfg.max_resolution && !cfg.fixed_window_size ? MapMode::FULL_MAP : MapMode::NORMAL)
    , intro_window_w(cfg.logical_width)
    , intro_window_h(cfg.logical_height)
{
    if (mode == MapMode::FULL_MAP)
        initFullMapMode(platform, cfg);
    else
        initNormalMode(platform, cfg);
    updateFrameTexture();
}

std::pair<int, int> DisplayConfig::getWindowSize() const
{
    return renderer->getOutputSize();
}

void DisplayConfig::updateLayout(Config const &cfg)
{
    auto const new_mode = cfg.getMapMode();
    auto const changed = new_mode != mode;

    // The mode can be changed while the game is running: the window needs the size of the
    // map in full map mode, and goes back to the size of the original screen when the mode
    // is disabled
    if (changed && resizable_window)
    {
        if (new_mode == MapMode::FULL_MAP)
        {
            window_frame_scale = getFullMapFrameScale(cfg);
            auto [width, height] = getFullMapWindowSize(cfg);
            renderer->setWindowSize(width, height);
        }
        else if (mode == MapMode::FULL_MAP)
        {
            auto [width, height] = getNormalWindowSize(cfg);
            renderer->setWindowSize(width, height);
        }
    }
    mode = new_mode;

    if (fixed_window)
        setFixedWindowLayout(cfg);
    else if (mode == MapMode::FULL_SIZE)
        // The size of the window can be changed by the user at any time
        setFullSizeLayout(cfg);
    else if (changed)
    {
        if (mode == MapMode::FULL_MAP)
            setFullMapLayout(cfg);
        else
            setNormalLayout(cfg);
    }
    updateFrameTexture();
}

// Layout of the screen in full size mode: the game window takes the whole window (except the
// space for the virtual controller), at the same scale as the normal mode, so the size of
// the game window changes with the size of the window
void DisplayConfig::setFullSizeLayout(Config const &cfg)
{
    auto const safe_area = getSafeArea();
    auto margins = cfg.virtual_controller ? Controller::getMargins(safe_area.w, safe_area.h)
                                          : Controller::Margins{};
    auto area_w = safe_area.w - 2 * margins.side;
    auto area_h = safe_area.h - margins.bottom;
    // Scale of the normal mode: the original screen fits in the window. For windows that
    // can have any size we use the same (integer) scale as the initial window of the
    // normal mode, unless the window is too small.
    auto scale = std::min(static_cast<double>(area_w) / cfg.logical_width,
                          static_cast<double>(area_h) / cfg.logical_height);
    if (!fixed_window)
        scale = std::min(scale, static_cast<double>(getNormalScale(cfg)));
    if (scale <= 0)
    {
        setNormalLayout(cfg);
        return;
    }

    reserved_side = margins.side;
    reserved_bottom = margins.bottom;
    window_frame_scale = 1;
    updateScoreboard(MapMode::FULL_SIZE, static_cast<int>(area_w / scale));
    // Do not show more than the whole map
    auto [max_w, max_h] = getFullMapSize(cfg);
    game_window_w = std::min(max_w, static_cast<int>(area_w / scale));
    game_window_h = std::min(max_h, static_cast<int>(area_h / scale));
}

// Layout of the screen for a window of fixed size (e.g. a phone screen). In full map mode
// the game window is scaled up to fill the window, so we limit its width to limit the scale
// and make the map visible. The size of the window can change when the device is rotated.
void DisplayConfig::setFixedWindowLayout(Config const &cfg)
{
    if (mode == MapMode::NORMAL)
    {
        setNormalLayout(cfg);
        return;
    }
    if (mode == MapMode::FULL_SIZE)
    {
        setFullSizeLayout(cfg);
        return;
    }

    auto const safe_area = getSafeArea();

    // Leave room for the virtual controller, so that it only covers part of the game
    auto margins = cfg.virtual_controller ? Controller::getMargins(safe_area.w, safe_area.h)
                                          : Controller::Margins{};
    reserved_side = margins.side;
    reserved_bottom = margins.bottom;
    auto area_w = safe_area.w - 2 * reserved_side;
    auto area_h = safe_area.h - reserved_bottom;

    auto max_game_w = safe_area.w < safe_area.h ? FULL_MAP_MAX_WIDTH_PORTRAIT
                                                : FULL_MAP_MAX_WIDTH_LANDSCAPE;
    // On screens with enough pixels per inch use a smaller scale, which shows more of the
    // map, down to the scale at which Fred is FULL_MAP_MIN_FRED_INCHES
    if (auto const pixels_per_inch = renderer->getPixelsPerInch(); pixels_per_inch > 0)
    {
        auto const min_scale = pixels_per_inch * FULL_MAP_MIN_FRED_INCHES / FRED_SIZE_PIXELS;
        max_game_w = std::max(max_game_w, static_cast<int>(area_w / min_scale));
    }

    // Scale the window frame and the scoreboard so that they are about the same size on
    // the screen as in normal mode (and full size mode), reducing the scale below if they
    // do not fit in the window.
    auto normal_scale = std::min(static_cast<double>(safe_area.w) / cfg.logical_width,
                                 static_cast<double>(safe_area.h) / cfg.logical_height);
    auto full_map_scale = static_cast<double>(area_w) / max_game_w;
    window_frame_scale = std::max(static_cast<int>(std::lround(normal_scale / full_map_scale)), 1);

    while (true)
    {
        updateScoreboard(MapMode::FULL_MAP, max_game_w);
        auto [max_w, max_h] = getFullMapSize(cfg);
        game_window_w = std::min(max_w, max_game_w);
        // Use the aspect ratio of the area available in the window, so that the game window
        // fills it
        game_window_h = std::min(max_h, static_cast<int>(static_cast<double>(area_h) *
                                                          game_window_w / area_w));
        // The scoreboard at the side of the window (with its borders) must not be cropped
        auto const side_scoreboard_h = (Config::SCOREBOARD_HEIGHT_CHARS) * MapPos::PIXELS_PER_CHAR;
        if (scoreboard_on_top || window_frame_scale == 1 ||
            side_scoreboard_h * window_frame_scale <= game_window_h)
            break;
        --window_frame_scale;
    }
}

Rect DisplayConfig::getGameArea() const
{
    auto const safe_area = getSafeArea();
    return {safe_area.x + reserved_side, safe_area.y, safe_area.w - 2 * reserved_side,
            safe_area.h - reserved_bottom};
}

Rect DisplayConfig::getGameWindowRect() const
{
    if (scoreboard_on_top)
    {
        auto const frame = MapPos::PIXELS_PER_CHAR * window_frame_scale;
        return {frame, getScoreboardHeight() + frame, game_window_w - 2 * frame,
                game_window_h - getScoreboardHeight() - 2 * frame};
    }
    return {
        1 * MapPos::PIXELS_PER_CHAR * window_frame_scale,
        1 * MapPos::PIXELS_PER_CHAR * window_frame_scale,
        game_window_w - ((1+Config::SCOREBOARD_WIDTH) * MapPos::PIXELS_PER_CHAR * window_frame_scale),
        game_window_h - (2 * MapPos::PIXELS_PER_CHAR * window_frame_scale)};
}

void DisplayConfig::setWindowTitleAndIcon(std::string const &title, Surface const &icon) const
{
    renderer->setTitle(title);
    renderer->setIcon(icon);
}

void DisplayConfig::setIntroViewport() const
{
    auto const safe_area = getSafeArea();
    auto gw_scale_w = static_cast<float>(safe_area.w) / game_window_w;
    auto gw_scale_h = static_cast<float>(safe_area.h) / game_window_h;
    auto gw_scale = std::min(gw_scale_w, gw_scale_h);
    auto iw_scale_w = static_cast<float>(game_window_w) / intro_window_w;
    auto iw_scale_h = static_cast<float>(game_window_h) / intro_window_h;
    auto iw_scale = std::min(iw_scale_w, iw_scale_h);
    auto scale = gw_scale * iw_scale;

    // The viewport is in raw pixels (independent of the scale): center the intro area, whose
    // size is intro_window_w x intro_window_h in scaled units, in the safe area of the window.
    auto pixel_w = static_cast<int>(intro_window_w * scale);
    auto pixel_h = static_cast<int>(intro_window_h * scale);
    Rect rect{safe_area.x + (safe_area.w - pixel_w) / 2,
              safe_area.y + (safe_area.h - pixel_h) / 2, pixel_w, pixel_h};
    renderer->setScale(scale, scale);
    renderer->setViewport(&rect);
}

void DisplayConfig::updateFrameTexture()
{
    if (frame_texture && frame_texture_w == game_window_w && frame_texture_h == game_window_h)
        return;
    frame_texture = renderer->createTargetTexture(game_window_w, game_window_h);
    frame_texture_w = game_window_w;
    frame_texture_h = game_window_h;
}

void DisplayConfig::beginGameFrame() const
{
    renderer->setRenderTarget(frame_texture.get());
}

void DisplayConfig::endGameFrame() const
{
    renderer->setRenderTarget(nullptr);

    // Scale the frame to fit the area of the window available to the game, and center it
    auto const area = getGameArea();
    auto scale_w = static_cast<float>(area.w) / game_window_w;
    auto scale_h = static_cast<float>(area.h) / game_window_h;
    auto scale = std::min(scale_w, scale_h);
    auto dst_w = static_cast<int>(game_window_w * scale);
    auto dst_h = static_cast<int>(game_window_h * scale);
    Rect dst{area.x + (area.w - dst_w) / 2, area.y + (area.h - dst_h) / 2, dst_w, dst_h};
    // In a window of fixed size (e.g. a phone screen), fill the whole area when the aspect
    // ratio is almost the same (the size of the game window is rounded to whole pixels),
    // instead of leaving thin empty bands
    if (fixed_window && std::abs(scale_w / scale_h - 1.0f) < 0.05f)
        dst = area;
    renderer->renderClear();
    renderer->renderCopy(*frame_texture, nullptr, &dst);
}

void DisplayConfig::setGameFrameIntroViewport() const
{
    // The text of the original screen is laid out for a game window 3 characters to the right
    // of the left side of the screen (it is not centered in the screen). In portrait mode the
    // game window takes the whole width, so shift the screen to center the text, and
    // center it vertically too.
    // The screen is drawn at the same scale as the scoreboard, reduced if it doesn't fit.
    auto const sb_h = getScoreboardHeight();
    auto scale = scoreboard_on_top ? scoreboard_scale : window_frame_scale;
    while (scale > 1 && (intro_window_w * scale > game_window_w ||
                         intro_window_h * scale > game_window_h - sb_h))
        --scale;
    scale = std::max(scale, 1);
    auto const offset_x = scoreboard_on_top ? 3 * MapPos::PIXELS_PER_CHAR * scale : 0;
    auto const w = intro_window_w * scale, h = intro_window_h * scale;
    // With the scoreboard at the top, center the screen vertically in the part below it
    Rect rect{(game_window_w - w) / 2 + offset_x, sb_h + (game_window_h - sb_h - h) / 2, w, h};
    renderer->setScale(1, 1);
    renderer->setViewport(&rect);
    renderer->setScale(static_cast<float>(scale), static_cast<float>(scale));
}

std::pair<int, int> DisplayConfig::setWindowFrameViewport() const
{
    if (scoreboard_on_top)
    {
        renderer->setScale(1, 1);
        Rect rect{0, getScoreboardHeight(), game_window_w,
                  game_window_h - getScoreboardHeight()};
        renderer->setViewport(&rect);
        renderer->setScale(static_cast<float>(window_frame_scale),
                           static_cast<float>(window_frame_scale));
        return {(rect.w + window_frame_scale - 1) / window_frame_scale,
                (rect.h + window_frame_scale - 1) / window_frame_scale};
    }
    auto scoreboard_w = Config::SCOREBOARD_WIDTH * MapPos::PIXELS_PER_CHAR * window_frame_scale;
    renderer->setScale(1, 1);
    Rect rect{0, 0, game_window_w - scoreboard_w, game_window_h};
    renderer->setViewport(&rect);
    renderer->setScale(static_cast<float>(window_frame_scale),
                       static_cast<float>(window_frame_scale));

    return {(game_window_w + window_frame_scale - 1) / window_frame_scale,
            (game_window_h + window_frame_scale - 1) / window_frame_scale};
}

std::pair<int, int> DisplayConfig::setScoreboardViewport() const
{
    auto scoreboard_w = Config::SCOREBOARD_WIDTH * MapPos::PIXELS_PER_CHAR * window_frame_scale;
    renderer->setScale(1, 1);
    Rect rect{game_window_w - scoreboard_w, 0, scoreboard_w, game_window_h};
    renderer->setViewport(&rect);
    renderer->setScale(static_cast<float>(window_frame_scale),
                       static_cast<float>(window_frame_scale));

    return {scoreboard_w / window_frame_scale,
            (game_window_h + window_frame_scale - 1) / window_frame_scale};
}

// Viewport of the scoreboard strip at the top of the window (only if scoreboard_on_top is
// true)
std::pair<int, int> DisplayConfig::setTopScoreboardViewport() const
{
    renderer->setScale(1, 1);
    Rect rect{0, 0, game_window_w, getScoreboardHeight()};
    renderer->setViewport(&rect);
    renderer->setScale(static_cast<float>(scoreboard_scale),
                       static_cast<float>(scoreboard_scale));
    return {(game_window_w + scoreboard_scale - 1) / scoreboard_scale,
            SCOREBOARD_ROWS_HEIGHT + getScoreboardTopMargin()};
}
