#include "global.h"
#include "berry_fix_program.h"
#include "clear_save_data_menu.h"
#include "config/quickstart.h"
#include "event_data.h"
#include "gba/m4a_internal.h"
#include "gpu_regs.h"
#include "intro.h"
#include "m4a.h"
#include "main.h"
#include "main_menu.h"
#include "palette.h"
#include "quickstart.h"
#include "reset_rtc_screen.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "trig.h"
#include "title_screen.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define CLEAR_SAVE_BUTTON_COMBO (B_BUTTON | SELECT_BUTTON | DPAD_UP)
#define RESET_RTC_BUTTON_COMBO (B_BUTTON | SELECT_BUTTON | DPAD_LEFT)
#define BERRY_UPDATE_BUTTON_COMBO (B_BUTTON | SELECT_BUTTON)
#define TITLE_SCREEN_MAP_BLOCK 31
#define TITLE_PETAL_TAG 1000
#define TITLE_CREDIT_HOLD_FRAMES 100

static const u16 sShinyOracleTitleTiles[] = INCGFX_U16("graphics/title_screen/shiny_oracle.png", ".8bpp");
static const u16 sShinyOracleTitlePalette[] = INCGFX_U16("graphics/title_screen/shiny_oracle.png", ".gbapal");

static const u16 sShinyOracleCreditTiles[] = INCGFX_U16("graphics/title_screen/shiny_oracle_credit.png", ".8bpp");
static const u16 sShinyOracleCreditPalette[] = INCGFX_U16("graphics/title_screen/shiny_oracle_credit.png", ".gbapal");

// One 8x8 tile with transparent corners and a two-tone pink petal.
static const u32 sTitlePetalTiles[] =
{
    0x00000000,
    0x00022000,
    0x00211200,
    0x02111200,
    0x02112000,
    0x00220000,
    0x00000000,
    0x00000000,
};
static const u16 sTitlePetalColors[16] = { RGB_BLACK, RGB(31, 25, 28), RGB(27, 14, 22) };
static const struct SpriteSheet sTitlePetalSheet = { sTitlePetalTiles, sizeof(sTitlePetalTiles), TITLE_PETAL_TAG };
static const struct SpritePalette sTitlePetalPalette = { sTitlePetalColors, TITLE_PETAL_TAG };
static const struct OamData sTitlePetalOam =
{
    .shape = SPRITE_SHAPE(8x8),
    .size = SPRITE_SIZE(8x8),
};

static void SpriteCB_TitlePetal(struct Sprite *sprite);
static const struct SpriteTemplate sTitlePetalTemplate =
{
    .tileTag = TITLE_PETAL_TAG,
    .paletteTag = TITLE_PETAL_TAG,
    .oam = &sTitlePetalOam,
    .anims = gDummySpriteAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCB_TitlePetal,
};

static void CB2_HandleCreditScreen(void);
static void CB2_ShowAnimatedTitle(void);
static void CB2_HandleTitleScreen(void);
static void CB2_GoToMainMenu(void);
static void CB2_GoToClearSaveDataScreen(void);
static void CB2_GoToResetRtcScreen(void);
static void CB2_GoToBerryFixScreen(void);
static void CB2_GoToCopyrightScreen(void);

const u16 gTitleScreenAlphaBlend[64] =
{
    BLDALPHA_BLEND(16, 0),
    BLDALPHA_BLEND(16, 1),
    BLDALPHA_BLEND(16, 2),
    BLDALPHA_BLEND(16, 3),
    BLDALPHA_BLEND(16, 4),
    BLDALPHA_BLEND(16, 5),
    BLDALPHA_BLEND(16, 6),
    BLDALPHA_BLEND(16, 7),
    BLDALPHA_BLEND(16, 8),
    BLDALPHA_BLEND(16, 9),
    BLDALPHA_BLEND(16, 10),
    BLDALPHA_BLEND(16, 11),
    BLDALPHA_BLEND(16, 12),
    BLDALPHA_BLEND(16, 13),
    BLDALPHA_BLEND(16, 14),
    BLDALPHA_BLEND(16, 15),
    BLDALPHA_BLEND(15, 16),
    BLDALPHA_BLEND(14, 16),
    BLDALPHA_BLEND(13, 16),
    BLDALPHA_BLEND(12, 16),
    BLDALPHA_BLEND(11, 16),
    BLDALPHA_BLEND(10, 16),
    BLDALPHA_BLEND(9, 16),
    BLDALPHA_BLEND(8, 16),
    BLDALPHA_BLEND(7, 16),
    BLDALPHA_BLEND(6, 16),
    BLDALPHA_BLEND(5, 16),
    BLDALPHA_BLEND(4, 16),
    BLDALPHA_BLEND(3, 16),
    BLDALPHA_BLEND(2, 16),
    BLDALPHA_BLEND(1, 16),
    BLDALPHA_BLEND(0, 16),
    [32 ... 63] = BLDALPHA_BLEND(0, 16)
};

static void VBlankCB_TitleScreen(void)
{
    LoadOam();
    TransferPlttBuffer();
}

static void LoadTitleBackground(const u16 *tiles, u32 tileSize, const u16 *palette, u32 paletteSize)
{
    u32 x, y;
    u16 *tilemap = (u16 *)BG_SCREEN_ADDR(TITLE_SCREEN_MAP_BLOCK);

    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_FORCED_BLANK);
    ScanlineEffect_Stop();
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    DmaCopy16(3, tiles, (void *)BG_CHAR_ADDR(0), tileSize);
    for (y = 0; y < DISPLAY_HEIGHT / 8; y++)
    {
        for (x = 0; x < DISPLAY_WIDTH / 8; x++)
            tilemap[y * 32 + x] = y * (DISPLAY_WIDTH / 8) + x;
    }

    ResetPaletteFade();
    LoadPalette(palette, BG_PLTT_ID(0), paletteSize);
    SetVBlankCallback(TransferPlttBuffer);
    EnableInterrupts(INTR_FLAG_VBLANK);
    SetGpuReg(REG_OFFSET_BG0CNT, BGCNT_CHARBASE(0) | BGCNT_SCREENBASE(TITLE_SCREEN_MAP_BLOCK) | BGCNT_256COLOR | BGCNT_TXT256x256);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_BG0_ON);
}

void CB2_InitTitleScreen(void)
{
    if (IS_FRLG)
    {
        CB2_InitTitleScreenFrlg();
        return;
    }

    LoadTitleBackground(sShinyOracleCreditTiles, sizeof(sShinyOracleCreditTiles),
                        sShinyOracleCreditPalette, sizeof(sShinyOracleCreditPalette));
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetMainCallback2(CB2_HandleCreditScreen);
}

static void CB2_HandleCreditScreen(void)
{
    if (JOY_NEW(A_BUTTON | START_BUTTON) || (!UpdatePaletteFade() && ++gMain.state >= TITLE_CREDIT_HOLD_FRAMES))
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, gPaletteFade.y, 16, RGB_BLACK);
        SetMainCallback2(CB2_ShowAnimatedTitle);
    }
}

static void SpriteCB_TitlePetal(struct Sprite *sprite)
{
    sprite->data[0]++;
    sprite->x2 = Sin((u8)(sprite->data[0] * 2), 10);
    sprite->hFlip = (sprite->data[0] & 32) != 0;
    if (sprite->data[0] % sprite->data[1] == 0 && ++sprite->y > DISPLAY_HEIGHT + 4)
        sprite->y = -4;
}

static void CB2_ShowAnimatedTitle(void)
{
    static const u8 petalX[] = { 12, 224, 26, 208, 39, 231 };
    static const u8 petalY[] = { 8, 36, 69, 97, 125, 151 };
    u32 i;

    if (UpdatePaletteFade())
        return;

    LoadTitleBackground(sShinyOracleTitleTiles, sizeof(sShinyOracleTitleTiles),
                        sShinyOracleTitlePalette, sizeof(sShinyOracleTitlePalette));
    SetVBlankCallback(NULL);
    ResetSpriteData();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 0;
    LoadSpriteSheet(&sTitlePetalSheet);
    LoadSpritePalette(&sTitlePetalPalette);
    for (i = 0; i < ARRAY_COUNT(petalX); i++)
    {
        u8 spriteId = CreateSprite(&sTitlePetalTemplate, petalX[i], petalY[i], 0);
        if (spriteId != MAX_SPRITES)
        {
            gSprites[spriteId].data[0] = i * 37;
            gSprites[spriteId].data[1] = 2 + i % 3;
        }
    }

    BuildOamBuffer();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(VBlankCB_TitleScreen);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_BG0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    m4aSongNumStart(MUS_TITLE);
    SetMainCallback2(CB2_HandleTitleScreen);
}

static void CB2_HandleTitleScreen(void)
{
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
    if (QUICKSTART && JOY_NEW(SELECT_BUTTON))
        Quickstart();

    if (JOY_NEW(A_BUTTON | START_BUTTON))
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_WHITEALPHA);
        SetMainCallback2(CB2_GoToMainMenu);
    }
    else if (JOY_HELD(CLEAR_SAVE_BUTTON_COMBO) == CLEAR_SAVE_BUTTON_COMBO)
    {
        SetMainCallback2(CB2_GoToClearSaveDataScreen);
    }
    else if (JOY_HELD(RESET_RTC_BUTTON_COMBO) == RESET_RTC_BUTTON_COMBO && CanResetRTC())
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_GoToResetRtcScreen);
    }
    else if (JOY_HELD(BERRY_UPDATE_BUTTON_COMBO) == BERRY_UPDATE_BUTTON_COMBO)
    {
        FadeOutBGM(4);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_GoToBerryFixScreen);
    }
    else if ((gMPlayInfo_BGM.status & 0xFFFF) == 0)
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_WHITEALPHA);
        SetMainCallback2(CB2_GoToCopyrightScreen);
    }
}

static void CB2_GoToMainMenu(void)
{
    if (!UpdatePaletteFade())
        SetMainCallback2(CB2_InitMainMenu);
}

static void CB2_GoToCopyrightScreen(void)
{
    if (!UpdatePaletteFade())
        SetMainCallback2(CB2_InitCopyrightScreenAfterTitleScreen);
}

static void CB2_GoToClearSaveDataScreen(void)
{
    if (!UpdatePaletteFade())
        SetMainCallback2(CB2_InitClearSaveDataScreen);
}

static void CB2_GoToResetRtcScreen(void)
{
    if (!UpdatePaletteFade())
        SetMainCallback2(CB2_InitResetRtcScreen);
}

static void CB2_GoToBerryFixScreen(void)
{
    if (!UpdatePaletteFade())
    {
        m4aMPlayAllStop();
        SetMainCallback2(CB2_InitBerryFixProgram);
    }
}
