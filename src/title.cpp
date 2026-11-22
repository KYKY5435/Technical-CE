#include <graphx.h>
#include <keypadc.h>
#include <debug.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#include "random.h"
#include "perlin.h"
#include "gfx/gfx.h"

void title()
{
    bool do_continue = false;
    uint8_t index = 0;
    gfx_SetPalette(titlep, sizeof(titlep), 0);
    gfx_SetPalette(game8, sizeof(game8), 0);
    uint24_t title_seed = create_randSeed();
    perlinInit(title_seed);

    uint8_t level_offset_x = 1;
    uint24_t level_x = 0;

    tinystl::unordered_map<uint24_t, uint8_t> filler_data;

    gfx_sprite_t *background_of_title = gfx_MallocSprite(168, 86);

    gfx_GetSprite(background_of_title, 78, 4);

    while (!kb_IsDown(kb_KeyClear) || do_continue)
    {
        //gfx_ZeroScreen();
        gfx_BlitScreen();
        gfx_Sprite_NoClip(background_of_title, 78, 4);
        gfx_ShiftLeft(4);
        for (uint8_t j = 0; j < 15 /* 240/16 */; j++)
        {

            gfx_Sprite(gameTiles_tiles[hashTerrain(level_x, j, filler_data)], GFX_LCD_WIDTH-4*level_offset_x, 16 * j);
        }
        level_offset_x++;
        if (level_offset_x > 4)
        {
            level_x++;
            level_offset_x = 1;
        }
        
        gfx_GetSprite(background_of_title, 78, 4);
        gfx_TransparentSprite_NoClip(title_anim_tiles[index], 78 + 90, 4 + 2);
        gfx_TransparentSprite_NoClip(title_static, 78 + 7, 4 + 32);
        index++;
        if (index == 30)
            index = 0;

        gfx_SwapDraw();
    }

    free(background_of_title);
}