#include <graphx.h>
#include <keypadc.h>
#include <debug.h>
#include <tice.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <fileioc.h>

#include "title.h"
#include "save.h"
#include "draw.h"
#include "tick.h"
#include "random.h"
#include "perlin.h"

#include "TINYSTL/unordered_map.h"

#include "gfx/gfx.h"

#include "game.h"

#define NUMBER_OF_TILES 16
#define TILE_SIZE 16

uint8_t tilemap_buffer[128][128] = {};
uint24_t preloaded_x = 0;
uint24_t preloaded_y = 0;

uint24_t seed = 0;
uint24_t x = 0, y = 0;

uint8_t selection_x = 7, selection_y = 7;

void init()
{
    kb_SetMode(MODE_3_CONTINUOUS);
    // gfx_SetClipRegion(0, 0, BASE_X, BASE_Y);
    gfx_SetMonospaceFont(8);
    // lcd_Control = 0x13925; // 4bpp //not anymore
    gfx_ZeroScreen();
    gfx_SetDrawBuffer();
    gfx_ZeroScreen();
    gfx_SetTransparentColor(0xff);

    gfx_SetTextFGColor(0x1);
    gfx_SetTextBGColor(0x0);

    title();

    game();
}

void game()
{
    // player x is x+=4
    // player y is += 2

    tinystl::unordered_map<uint24_t, uint8_t> modified_tiles;
    modified_tiles[0] = 0;

    tinystl::unordered_map<uint24_t, uint8_t> tick_tiles;
    tick_tiles[0] = 0;

    gfx_sprite_t *curser_bg = gfx_MallocSprite(16, 16);

    uint8_t tile_selection = 1;

    readSave(seed, x, y, tile_selection, modified_tiles);

    perlinInit(seed);

    preloaded_x = x & 0xFFFF80;
    preloaded_y = y & 0xFFFF80;

    preload_values(modified_tiles);

    /*
    true: veritcal is generated (x movement)
    false: horizontal is generated (y movement)
    */
    bool moveX = false;
    /*
    Should the level be generated
    */
    bool generate = false;
    /*
    Should the new stuff be drawn from top left corner
    */
    bool generateTopLeft = false;

    gfx_SetPalette(game8, sizeof_game8, 0);

    render_level(seed, modified_tiles, true);

    // gfx_PrintStringXY("Tasks:", 0, 96);
    // gfx_SetTextXY(48, 96);
    // gfx_PrintUInt(0u, 3);
    gfx_PrintStringXY("x:", BASE_X - 5 * TILE_SIZE, 104);
    gfx_SetTextXY(BASE_X - 5 * TILE_SIZE + 16, 104);
    gfx_PrintUInt(x, 8);
    gfx_PrintStringXY("y:", BASE_X - 5 * TILE_SIZE, 112);
    gfx_SetTextXY(BASE_X - 5 * TILE_SIZE + 16, 112);
    gfx_PrintUInt(y, 8);

    gfx_GetSprite_NoClip(curser_bg, 64, 32);
    gfx_TransparentSprite_NoClip(cursor, 64, 32);

    gfx_SwapDraw();

    gfx_SetDrawScreen();

    while (!kb_IsDown(kb_KeyClear))
    {
        if (kb_AnyKey())
        {
            msleep(20);

            if (kb_IsDown(kb_KeyUp))
            {
                generate = true;
                generateTopLeft = true;
                moveX = false;
            }
            if (kb_IsDown(kb_KeyDown))
            {
                generate = true;
                moveX = false;
                generateTopLeft = false;
            }
            if (kb_IsDown(kb_KeyLeft))
            {
                generate = true;
                moveX = true;
                generateTopLeft = true;
            }
            if (kb_IsDown(kb_KeyRight))
            {
                generate = true;
                moveX = true;
                generateTopLeft = false;
            }

            // selection movement
            if (kb_IsDown(kb_Key1) || kb_IsDown(kb_Key2) || kb_IsDown(kb_Key3) || kb_IsDown(kb_Key4) || kb_IsDown(kb_Key6) || kb_IsDown(kb_Key7) || kb_IsDown(kb_Key8) || kb_IsDown(kb_Key9))
            {
                gfx_Sprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                if (kb_IsDown(kb_Key8) || kb_IsDown(kb_Key7) || kb_IsDown(kb_Key9))
                {
                    selection_y--;
                }
                if (kb_IsDown(kb_Key2) || kb_IsDown(kb_Key1) || kb_IsDown(kb_Key3))
                {
                    selection_y++;
                }
                if (kb_IsDown(kb_Key6) || kb_IsDown(kb_Key9) || kb_IsDown(kb_Key3))
                {
                    selection_x++;
                }
                if (kb_IsDown(kb_Key4) || kb_IsDown(kb_Key7) || kb_IsDown(kb_Key1))
                {
                    selection_x--;
                }
                if (selection_x == 14 * 4 + 1)
                    selection_x = 14 * 4;
                if (selection_y == 14 * 4 + 1)
                    selection_y = 14 * 4;
                if (selection_x == 0xff /* 255 */)
                    selection_x = 0;
                if (selection_y == 0xff)
                    selection_y = 0;

                gfx_GetSprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                gfx_TransparentSprite_NoClip(cursor, 16 * selection_x / 4, 16 * selection_y / 4);
            }

            if (kb_IsDown(kb_Key2nd))
            {
                gfx_Sprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);

                add_tick_tile(x + (selection_x + 2 /*sprite offset*/) / 4, y + (selection_y + 2) / 4, tile_selection, Tick_Types::ADD);

                gfx_GetSprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                gfx_TransparentSprite_NoClip(cursor, 16 * selection_x / 4, 16 * selection_y / 4);
            }
            if (kb_IsDown(kb_KeyAlpha))
            {
                if (tilemap_buffer[x % 128 + 4][y % 128 + 2] != 0)
                {

                    add_tick_tile(x + selection_x / 4, y + selection_y / 4, tile_selection, Tick_Types::REMOVE);

                    gfx_Sprite_NoClip(gameTiles_tiles[0], selection_x / 4, 16 * selection_y / 4);
                    gfx_GetSprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                    gfx_TransparentSprite_NoClip(cursor, 16 * selection_x / 4, 16 * selection_y / 4);
                }
            }
            if (kb_IsDown(kb_KeyMode))
            {
                tile_selection_menu(tile_selection, modified_tiles, x, y);
            }

            if (generate)
            {
                gfx_Sprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                gfx_SetDrawBuffer();

                gfx_SetClipRegion(0, 0, BASE_X - 5 * TILE_SIZE, BASE_Y);
                render_level(seed, modified_tiles, false, moveX, generateTopLeft, 2);
                x += moveX * (generateTopLeft ? -1 : 1);
                y += !moveX * (generateTopLeft ? -1 : 1);
                generate = false;

                gfx_SetDrawScreen();
                gfx_SetTextXY(BASE_X - 5 * TILE_SIZE + 16, 104);
                gfx_PrintUInt(x, 8);
                gfx_SetTextXY(BASE_X - 5 * TILE_SIZE + 16, 112);
                gfx_PrintUInt(y, 8);

                gfx_GetSprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                gfx_TransparentSprite_NoClip(cursor, 16 * selection_x / 4, 16 * selection_y / 4);
            }
        }
        else
        {
            // to do: make it so that only updates if tick
            if (getTicksLeft())
            {
                gfx_Sprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                concurrent_tick(modified_tiles);
                gfx_GetSprite_NoClip(curser_bg, 16 * selection_x / 4, 16 * selection_y / 4);
                gfx_TransparentSprite_NoClip(cursor, 16 * selection_x / 4, 16 * selection_y / 4);
            }
        }
        // tick(tick_tiles, modified_tiles,x,y); not needed if nothing happens
    }

    writeSave(seed, x, y, tile_selection, modified_tiles);

    free(curser_bg);
    modified_tiles.clear();
}

void tile_selection_menu(uint8_t &current_selection, const tinystl::unordered_map<uint24_t, uint8_t> modified_tiles, uint24_t x, uint24_t y)
{
    uint8_t possible_tile_selections[] = {0, 1, 7, 8, 9, 10, 14};

    render_tile_selection_menu(current_selection, possible_tile_selections, sizeof(possible_tile_selections));

    const uint8_t ROW_SIZE = 9;
    const uint8_t COLUMN_SIZE = 7;

    // 9 max x
    // 7 max y

    uint8_t cursor_selection = 0;

    for (uint8_t j = 0; j < sizeof(possible_tile_selections) / sizeof(possible_tile_selections[0]); j++)
    {
        if (possible_tile_selections[j] == current_selection)
        {
            cursor_selection = j;
        }
    }

    gfx_sprite_t *cursor_bg = gfx_MallocSprite(16, 16);

    gfx_GetSprite_NoClip(cursor_bg, 8 + cursor_selection % ROW_SIZE * TILE_SIZE, 8 + cursor_selection / ROW_SIZE * TILE_SIZE);
    gfx_TransparentSprite_NoClip(cursor, 8 + cursor_selection % ROW_SIZE * TILE_SIZE, 8 + cursor_selection / ROW_SIZE * TILE_SIZE);

    bool generate = false;

    while (!kb_IsDown(kb_KeyAlpha) && !kb_IsDown(kb_KeyClear))
    {
        if (kb_AnyKey())
        {
            generate = false;
            uint8_t prev = cursor_selection;
            if (kb_IsDown(kb_KeyLeft))
            {
                generate = true;
                cursor_selection--;
            }
            if (kb_IsDown(kb_KeyRight))
            {
                generate = true;
                cursor_selection++;
            }
            if (kb_IsDown(kb_KeyDown))
            {
                generate = true;
                cursor_selection += ROW_SIZE;
            }

            if (kb_IsDown(kb_KeyUp))
            {
                generate = true;
                cursor_selection -= ROW_SIZE;
            }

            if (cursor_selection == 0xFF)
            {
                cursor_selection = 0;
            }

            if (cursor_selection > sizeof(possible_tile_selections) - 1)
            {
                cursor_selection = sizeof(possible_tile_selections) - 1;
            }

            if (generate)
            {
                gfx_Sprite_NoClip(cursor_bg, 8 + prev % ROW_SIZE * TILE_SIZE, 8 + prev / ROW_SIZE * TILE_SIZE);
                gfx_GetSprite_NoClip(cursor_bg, 8 + cursor_selection % ROW_SIZE * TILE_SIZE, 8 + cursor_selection / ROW_SIZE * TILE_SIZE);
                gfx_TransparentSprite_NoClip(cursor, 8 + cursor_selection % ROW_SIZE * TILE_SIZE, 8 + cursor_selection / ROW_SIZE * TILE_SIZE);
            }

            msleep(200);
        }
    }

    current_selection = possible_tile_selections[cursor_selection];

    while (kb_AnyKey())
        ;

    gfx_SetDrawBuffer();
    gfx_SwapDraw();

    free(cursor_bg);
}
