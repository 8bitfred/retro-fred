#include "Window.hpp"
#include "Config.hpp"
#include "TextureManager.hpp"
#include "platform/Renderer.hpp"
#include "Game.hpp"
#include "DisplayConfig.hpp"
#include <algorithm>
#include <string_view>
#include <iostream>
#include <cstdio>

// Game screen
//
// The game screen consists of a 1 characer window on all sides of the screen, a game
// window where the map and characters are shown, and a scoreboard where the score and
// other game information is displayed. The scoreboard is 7 characters wide and goes from
// the top to the bottom of the screen. We allow the size of the screen to be
// configurable, so the size of the game window varies with the screen size.
//
// In the original ZX Spectrum game the screen is 256x192 pixels (32x24 characters) and
// the game window is 192x176 pixels (24x22 characters):
//
//       |   0   |   1   |   2   |   3   |   4   |   5   |   6   |   7   |   8   |
//       |0|1|2|3|0|1|2|3|0|1|2|3|0|1|2|3|0|1|2|3|0|1|2|3|0|1|2|3|0|1|2|3|0|1|2|3|
//     --+-------+-------+-------+-------+-------+-------+-------+-------+-------+--
//     0 |       |       |       |       |       |       |       |       |       |
//     1 |  X X X|X X X X|X X X X|X X X X|X X X X|X X X X|X X X X|X X X X|X      |
//   0 2 |  X S  |       |       |       |       |       |    X  |       |X      |
//     3 |  X    |       |       |       |       |       |    X  |       |X      |
//     4 |  X    |       |       |       |       |       |    X  |       |X      |
//     --+-------+-------+-------+-------+-------+-------+-------+-------+-------+--
//     0 |  X    |       |       |       |       |       |    X X|X X X X|X      |
//     1 |  X    |       |       |       |       |       |    X  |M A P  |X      |
//   1 2 |  X    |       |       |       |       |       |    X  |       |X      |
//     3 |  X    |       |       |       |       |       |    X  |       |X      |
//     4 |  X    |       |       |       |       |       |    X  |       |X      |
//     --+-------+-------+-------+-------+-------+-------+-------+-------+-------+--
//     0 |  X    |       |       |       |       |       |    X  |       |X      |
//     1 |  X    |       |       |  OO   |       |       |    X  |       |X      |
//   2 2 |  X    |       |       |+ mmm  |       |       |    X X|X X X X|X      |
//     3 |  X    |       |       | ===== |       |       |    X P|O W E R|X      |
//     4 |  X    |       |       |  d d  |       |       |    X  |       |X      |
//     --+-------+-------+-------+-------+-------+-------+-------+-------+-------+--
//     0 |  X    |       |       |       |       |       |    X  |       |X      |
//     1 |  X    |       |       |       |       |       |    X  |       |X      |
//   3 2 |  X    |       |       |       |       |       |    X X|X X X X|X      |
//     3 |  X    |       |       |       |       |       |    X S|C O R E|X      |
//     4 |  X    |       |       |       |       |       |    X  |       |X      |
//     --+-------+-------+-------+-------+-------+-------+-------+-------+-------+--
//     0 |  X    |       |       |       |       |       |    X X|X X X X|X      |
//     1 |  X    |       |       |       |       |       |    X H|I G H  |X      |
//   4 2 |  X    |       |       |       |       |       |    X  |       |X      |
//     3 |  X    |       |       |       |       |       |    X X|X X X X|X      |
//     4 |  X X X|X X X X|X X X X|X X X X|X X X X|X X X X|X X X X|X X X X|X      |
//     --+-------+-------+-------+-------+-------+-------+-------+-------+-------+--
//
// Our main character, Fred, is always placed on the center of the screen.
Window::Window(Config const &cfg, Rect const &game_window_rect)
    : game_window(game_window_rect)
{
    auto const &window_rect = game_window.getWindowRect();
    // Position of the center cell (for Fred): in the center of the screen, rounded down
    // to a character (in the example: center_offset_x = 80, center_offset_y = 64)
    center_offset_x = round_down((window_rect.w - MapPos::CELL_WIDTH_PIXELS) / 2,
                                 MapPos::PIXELS_PER_CHAR);
    center_offset_y = round_down((window_rect.h - MapPos::CELL_HEIGHT_PIXELS) / 2,
                                 MapPos::PIXELS_PER_CHAR);

    if (cfg.getMapMode() != MapMode::NORMAL)
    {
        min_window_pos = {-MapPos::CELL_WIDTH_PIXELS, -MapPos::CELL_HEIGHT_PIXELS};
        max_window_pos = {
            (cfg.map_width + 1) * MapPos::CELL_WIDTH_PIXELS - window_rect.w,
            (cfg.map_height + 1) * MapPos::CELL_HEIGHT_PIXELS - window_rect.h,
        };
    }
    else
    {
        min_window_pos = { MapPos::CELL_WIDTH_PIXELS - center_offset_x, -center_offset_y };
        max_window_pos = {
            (cfg.map_width - 2) * MapPos::CELL_WIDTH_PIXELS - center_offset_x,
            (cfg.map_height - 2) * MapPos::CELL_HEIGHT_PIXELS - center_offset_y
        };
    }

    if (cfg.debug_map)
    {
        std::cout << std::endl
                  << "window_rect=(" << window_rect.x
                  << ", " << window_rect.y
                  << ", " << window_rect.w
                  << ", " << window_rect.h << ")"
                  << std::endl
                  << "center_offset_x=" << center_offset_x
                  << " center_offset_y=" << center_offset_y
                  << std::endl;
    }
}

void Window::addUserOffset(int delta_x, int delta_y)
{
    user_offset_x += delta_x;
    user_offset_y += delta_y;
}

void Window::resetUserOffset()
{
    user_offset_x = user_offset_y = 0;
}

void Window::update(EventMask event_mask)
{
    if (event_mask.check(GameEvent::DBG_LEFT))
        addUserOffset(-MapPos::CELL_WIDTH_PIXELS, 0);
    else if (event_mask.check(GameEvent::DBG_RIGHT))
        addUserOffset(MapPos::CELL_WIDTH_PIXELS, 0);
    else if (event_mask.check(GameEvent::DBG_UP))
        addUserOffset(0, -MapPos::CELL_HEIGHT_PIXELS);
    else if (event_mask.check(GameEvent::DBG_DOWN))
        addUserOffset(0, MapPos::CELL_HEIGHT_PIXELS);
    else if (event_mask.check(GameEvent::DBG_CENTER_WINDOW))
        resetUserOffset();
}

void Window::setWindowPos(MapPos const &ref_pos)
{
    auto raw_x = ref_pos.px() - center_offset_x + user_offset_x;
    auto raw_y = ref_pos.py() - center_offset_y + user_offset_y;
    game_window.setPos(MapPixelPos{std::min(std::max(raw_x, min_window_pos.x), max_window_pos.x),
                                   std::min(std::max(raw_y, min_window_pos.y), max_window_pos.y)});
}

CellPos Window::getCenter() const
{
    return CellPos{(game_window.getPos().x + center_offset_x) / MapPos::CELL_WIDTH_PIXELS,
                   (game_window.getPos().y + center_offset_y) / MapPos::CELL_HEIGHT_PIXELS};
}

void Window::renderFrame(GameBase const &game, DisplayConfig const &display_cfg,
                         TextureManager const &tmgr) const
{
    auto &renderer = display_cfg.getRenderer();
    auto &base_window = tmgr.get(TextureID::FRAME_BASE);

    auto [frame_w, frame_h] = display_cfg.setWindowFrameViewport();
    Rect const window_char = {0, 0, MapPos::PIXELS_PER_CHAR, MapPos::PIXELS_PER_CHAR};
    for (int x = 0; x < frame_w; x += MapPos::PIXELS_PER_CHAR)
    {
        Rect dst_rect = {x, 0, MapPos::PIXELS_PER_CHAR, MapPos::PIXELS_PER_CHAR};
        renderer.renderCopy(base_window, &window_char, &dst_rect);
        dst_rect.y = frame_h - MapPos::PIXELS_PER_CHAR;
        renderer.renderCopy(base_window, &window_char, &dst_rect);
    }

    for (int y = 0; y < frame_h; y += MapPos::PIXELS_PER_CHAR)
    {
        Rect dst_rect = {0, y, MapPos::PIXELS_PER_CHAR, MapPos::PIXELS_PER_CHAR};
        renderer.renderCopy(base_window, &window_char, &dst_rect);
    }

    // Right side of the frame, when the scoreboard is not there
    if (display_cfg.isScoreboardOnTop())
    {
        auto const fs = display_cfg.getWindowFrameScale();
        auto const game_rect = display_cfg.getGameWindowRect();
        for (int y = 0; y < frame_h; y += MapPos::PIXELS_PER_CHAR)
        {
            Rect dst_rect = {(game_rect.x + game_rect.w) / fs, y,
                             MapPos::PIXELS_PER_CHAR, MapPos::PIXELS_PER_CHAR};
            renderer.renderCopy(base_window, &window_char, &dst_rect);
        }
    }

    // The scoreboard is made of five blocks (stats, map, power, score and high score), and
    // the texture has them in a vertical layout. At the side of the window we draw the
    // texture as it is, and in the scoreboard strip at the top of the window we draw the
    // blocks in four columns. These are the positions of the blocks.
    struct Pos { int x, y; };
    Pos stats, map, power, score, high;
    auto fill_background = [&](int w, int h) {
        for (int y = 0; y < h; y += MapPos::PIXELS_PER_CHAR)
        {
            for (int x = 0; x < w; x += MapPos::PIXELS_PER_CHAR)
            {
                Rect dst_rect = {x, y, MapPos::PIXELS_PER_CHAR, MapPos::PIXELS_PER_CHAR};
                renderer.renderCopy(base_window, &window_char, &dst_rect);
            }
        }
    };
    if (display_cfg.isScoreboardOnTop())
    {
        // The map has a vertical title at its left, so its column is wider
        constexpr int COLUMN_W = 40, TITLE_W = MapPos::PIXELS_PER_CHAR;
        constexpr int COLUMNS_W = 4 * COLUMN_W + TITLE_W;
        auto [sb_w, sb_h] = display_cfg.setTopScoreboardViewport();
        fill_background(sb_w, sb_h);
        auto const gap = std::max((sb_w - COLUMNS_W) / 5, 0);
        auto const column0 = gap, column1 = column0 + COLUMN_W + gap,
                   column2 = column1 + TITLE_W + COLUMN_W + gap,
                   column3 = column2 + COLUMN_W + gap;
        // 5 rows of characters (below a row of border): the stats
        // are centered vertically, and the rest of the blocks are aligned to the top
        auto const TOP = display_cfg.getScoreboardTopMargin();
        constexpr int ROWS_H = 5 * MapPos::PIXELS_PER_CHAR;
        stats = {column0, TOP + (ROWS_H - 24) / 2};
        map = {column1 + TITLE_W, TOP};
        power = {column2, TOP};
        score = {column3, TOP};
        // The row of border between them (the background) separates the score from the high score
        high = {column3, TOP + ROWS_H - 16};
        auto blit = [&](Pos const &src, int h, Pos const &dst) {
            Rect src_rect{src.x, src.y, COLUMN_W, h};
            Rect dst_rect{dst.x, dst.y, COLUMN_W, h};
            renderer.renderCopy(base_window, &src_rect, &dst_rect);
        };
        blit({8, 8}, 24, stats);
        // The minimap, with the "MAP" title written vertically at its left (the title in the
        // texture is horizontal and the block with it is too tall for the 5 rows)
        blit({8, 48}, 40, map);
        Rect title{column1, TOP, TITLE_W, ROWS_H};
        renderer.renderFillRect(&title, Color{206, 206, 206, 255});
        for (int i = 0; i < 3; ++i)
            tmgr.renderText(renderer, std::string_view{&"MAP"[i], 1}, column1,
                            TOP + (ROWS_H - 3 * 8) / 2 + i * 8, Color{0, 0, 0});
        blit({8, 96}, 32, power);
        blit({8, 136}, 16, score);
        blit({8, 160}, 16, high);
    }
    else
    {
        auto [sb_w, sb_h] = display_cfg.setScoreboardViewport();
        fill_background(sb_w, sb_h);
        Rect src_scoreboard{8, 8, 40, 176};
        Rect dst_scoreboard{MapPos::PIXELS_PER_CHAR, MapPos::PIXELS_PER_CHAR, 40, 176};
        renderer.renderCopy(base_window, &src_scoreboard, &dst_scoreboard);
        stats = {8, 8};
        map = {8, 48};
        power = {8, 96};
        score = {8, 136};
        high = {8, 160};
    }

    char buf[12]; // Large enough for any int
    std::snprintf(buf, sizeof(buf), "%02d", game.getBulletCount());
    tmgr.renderText(renderer, buf, stats.x + 3 * 8, stats.y, Color{0, 0, 0});
    std::snprintf(buf, sizeof(buf), "%02d", game.getLevel());
    tmgr.renderText(renderer, buf, stats.x + 3 * 8, stats.y + 8, Color{0, 0, 0});
    std::snprintf(buf, sizeof(buf), "%02d", game.getFredPos().y());
    tmgr.renderText(renderer, buf, stats.x + 3 * 8, stats.y + 2 * 8, Color{0, 0, 0});
    tmgr.renderScore(renderer, game.getScore(), score.x + 3, score.y + 10,
                     Color{206, 206, 206});
    tmgr.renderScore(renderer, game.getHighScore(), high.x + 2, high.y + 10,
                     Color{206, 206, 206});

    auto &power_texture = tmgr.get(TextureID::POWER);
    for (int i = game.getPower(); i < 15; ++i)
    {
        Rect power_rect = {power.x + 8 * (i % 5), power.y + 8 + 8 * (i / 5), 8, 8};
        renderer.renderCopy(power_texture, nullptr, &power_rect);
    }
    drawMinimap(game, renderer, map.x, map.y);
}

void Window::drawMinimap(GameBase const &game, Renderer &renderer, int x, int y) const
{
    static constexpr int MINIMAP_MAX = 10;
    static constexpr int MINIMAP_CELL_SIZE = 2;
    auto minimap_pos = game.getMinimapPos();
    if (!minimap_pos)
        return;
    Rect dst{x, y, MINIMAP_CELL_SIZE, MINIMAP_CELL_SIZE};
    for (int i = -MINIMAP_MAX; i < MINIMAP_MAX; ++i)
    {
        for (int j = -MINIMAP_MAX; j < MINIMAP_MAX; ++j)
        {
            if (auto cell = game.getGameMap().getBlock(*minimap_pos, j, i);
                cell == GameMap::Cell::EMPTY ||
                cell == GameMap::Cell::ROPE_START ||
                cell == GameMap::Cell::ROPE_MAIN ||
                cell == GameMap::Cell::ROPE_END ||
                (cell == GameMap::Cell::TRAPDOOR && game.getConfig().minimap_exit))
            {
                renderer.renderFillRect(&dst, Color{206, 206, 206, 255});
            }
            dst.x += MINIMAP_CELL_SIZE;
        }
        dst.x = x;
        dst.y += MINIMAP_CELL_SIZE;
    }
    if (game.getConfig().minimap_tracker)
    {
        // coordingates of fred in a map assuming cells have size MINIMAP_CELL_SIZE pixels
        int fred_x = game.getFredPos().getCharX() * MINIMAP_CELL_SIZE / MapPos::CELL_WIDTH;
        int fred_y = game.getFredPos().getCharY() * MINIMAP_CELL_SIZE / MapPos::CELL_HEIGHT;

        int top_left_x = (minimap_pos->x - MINIMAP_MAX) * MINIMAP_CELL_SIZE;
        int top_left_y = (minimap_pos->y - MINIMAP_MAX) * MINIMAP_CELL_SIZE;

        Rect minimap_rect = {x, y,
                             2 * MINIMAP_MAX * MINIMAP_CELL_SIZE,
                             2 * MINIMAP_MAX * MINIMAP_CELL_SIZE};
        Rect tracker_rect = {x + fred_x - top_left_x, y + fred_y - top_left_y,
                             MINIMAP_CELL_SIZE, MINIMAP_CELL_SIZE};
        Rect visible_rect;
        if (intersectRect(minimap_rect, tracker_rect, visible_rect))
        {
            renderer.renderFillRect(&visible_rect, Color{206, 0, 0, 255});
        }
    }
}
