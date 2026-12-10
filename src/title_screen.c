#include "global.h"
#include "berry_fix_program.h"
#include "clear_save_data_menu.h"
#include "config/quickstart.h"
#include "event_data.h"
#include "event_object_movement.h"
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
#include "util.h"
#include "title_screen.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/rgb.h"
#include "constants/songs.h"

#define CLEAR_SAVE_BUTTON_COMBO (B_BUTTON | SELECT_BUTTON | DPAD_UP)
#define RESET_RTC_BUTTON_COMBO (B_BUTTON | SELECT_BUTTON | DPAD_LEFT)
#define BERRY_UPDATE_BUTTON_COMBO (B_BUTTON | SELECT_BUTTON)
#define TITLE_SCREEN_MAP_BLOCK 31
#define TITLE_PETAL_TAG 1000
#define TITLE_TEXT_PALETTE_START 252
#define TITLE_TEXT_PALETTE_COUNT 4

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

#define ORACLE_LIGHT_TAG 1003
#define ORACLE_LIGHT_COUNT 3
#define ORACLE_RING_COUNT 12
#define ORACLE_AWAKEN_FRAME 110
#define ORACLE_END_FRAME 205
#define ORACLE_BRIDGE_END_FRAME 194
#define ORACLE_BRIDGE_DECK_Y 115

static const u16 sOracleBridgeTiles[] = INCGFX_U16("graphics/title_screen/oracle_bridge.png", ".8bpp");
static const u16 sOracleBridgePalette[] = INCGFX_U16("graphics/title_screen/oracle_bridge.png", ".gbapal");
static const u16 sOracleShrineTiles[] = INCGFX_U16("graphics/title_screen/oracle_shrine.png", ".8bpp");
static const u16 sOracleShrinePalette[] = INCGFX_U16("graphics/title_screen/oracle_shrine.png", ".gbapal");
static const u32 sOracleLightTiles[] =
{
    0x00020000, 0x00020000, 0x00212000, 0x22111220,
    0x00212000, 0x00020000, 0x00020000, 0x00000000,
};
static const struct SpriteSheet sOracleLightSheet =
{
    sOracleLightTiles, sizeof(sOracleLightTiles), ORACLE_LIGHT_TAG,
};
static const u16 sOracleHiddenCaption[TITLE_TEXT_PALETTE_COUNT] =
{
    RGB(2, 1, 4), RGB(2, 1, 4), RGB(2, 1, 4), RGB(2, 1, 4),
};
static const u16 sOracleLightPalettes[][16] =
{
    { RGB_BLACK, RGB(26, 31, 31), RGB(8, 20, 31) },
    { RGB_BLACK, RGB(31, 26, 31), RGB(25, 10, 25) },
    { RGB_BLACK, RGB(31, 31, 23), RGB(31, 18, 6) },
};
static EWRAM_DATA u8 sOracleSpriteIds[ORACLE_LIGHT_COUNT + ORACLE_RING_COUNT] = {0};

static void CB2_AnimateOracleOpening(void);
static void CB2_InitOracleBridge(void);
static void CB2_AnimateOracleBridge(void);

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

static void CB2_ShowAnimatedTitle(void);
static void CB2_HandleTitleScreen(void);
static void CB2_GoToMainMenu(void);
static void CB2_GoToClearSaveDataScreen(void);
static void CB2_GoToResetRtcScreen(void);
static void CB2_GoToBerryFixScreen(void);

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
    ProcessSpriteCopyRequests();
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

static void LoadOracleLightSprites(void)
{
    u32 i;

    LoadSpriteSheet(&sOracleLightSheet);
    for (i = 0; i < ORACLE_LIGHT_COUNT; i++)
    {
        struct SpritePalette palette = { sOracleLightPalettes[i], TITLE_PETAL_TAG + i };
        LoadSpritePalette(&palette);
    }
}

void CB2_InitShinyOracleOpening(void)
{
    struct SpriteTemplate lightTemplate = sTitlePetalTemplate;
    u32 i;

    LoadTitleBackground(sOracleShrineTiles, sizeof(sOracleShrineTiles),
                        sOracleShrinePalette, sizeof(sOracleShrinePalette));
    SetVBlankCallback(NULL);
    ResetSpriteData();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 0;
    LoadOracleLightSprites();

    lightTemplate.tileTag = ORACLE_LIGHT_TAG;
    lightTemplate.callback = SpriteCallbackDummy;
    for (i = 0; i < ARRAY_COUNT(sOracleSpriteIds); i++)
    {
        u32 color = i < ORACLE_LIGHT_COUNT ? i : ORACLE_LIGHT_COUNT - 1;
        lightTemplate.paletteTag = TITLE_PETAL_TAG + color;
        sOracleSpriteIds[i] = CreateSprite(&lightTemplate, 0, 0, 0);
        if (sOracleSpriteIds[i] < MAX_SPRITES)
            gSprites[sOracleSpriteIds[i]].invisible = TRUE;
    }

    BuildOamBuffer();
    LoadPalette(sOracleHiddenCaption, TITLE_TEXT_PALETTE_START, sizeof(sOracleHiddenCaption));
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(VBlankCB_TitleScreen);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_BG0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetMainCallback2(CB2_AnimateOracleOpening);
}

static void CB2_AnimateOracleOpening(void)
{
    static const s16 startX[] = { -5, DISPLAY_WIDTH + 5, DISPLAY_WIDTH / 2 };
    static const s16 startY[] = { 36, 48, -8 };
    const s16 altarX = DISPLAY_WIDTH / 2;
    const s16 altarY = 90;
    u32 frame = ++gMain.state;
    u32 i;

    if (JOY_NEW(A_BUTTON | START_BUTTON | B_BUTTON))
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, gPaletteFade.y, 16, RGB_BLACK);
        SetMainCallback2(CB2_ShowAnimatedTitle);
        return;
    }
    if (frame == ORACLE_END_FRAME)
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_InitOracleBridge);
        return;
    }
    if (frame == 34)
        PlaySE(SE_M_REFLECT);
    if (frame == ORACLE_AWAKEN_FRAME)
        PlaySE(SE_SHINY);
    if (frame == ORACLE_AWAKEN_FRAME + 12)
        LoadPalette(&sOracleShrinePalette[TITLE_TEXT_PALETTE_START], TITLE_TEXT_PALETTE_START, sizeof(sOracleHiddenCaption));

    if (!UpdatePaletteFade())
    {
        u32 sinceAwakening = frame > ORACLE_AWAKEN_FRAME ? frame - ORACLE_AWAKEN_FRAME : 0;
        u8 glow = sinceAwakening < 32 && frame >= ORACLE_AWAKEN_FRAME ? (32 - sinceAwakening) / 4 : 0;

        BlendPalettes(0xFFFF, glow, RGB(31, 23, 9));
        if (frame >= ORACLE_AWAKEN_FRAME + 12 && frame < ORACLE_AWAKEN_FRAME + 36)
        {
            u8 hidden = 16 - (frame - ORACLE_AWAKEN_FRAME - 12) * 16 / 24;
            BlendPalette(TITLE_TEXT_PALETTE_START, TITLE_TEXT_PALETTE_COUNT, hidden, RGB(2, 1, 4));
        }
    }

    for (i = 0; i < ARRAY_COUNT(sOracleSpriteIds); i++)
    {
        struct Sprite *sprite;
        if (sOracleSpriteIds[i] >= MAX_SPRITES)
            continue;
        sprite = &gSprites[sOracleSpriteIds[i]];
        if (i < ORACLE_LIGHT_COUNT)
        {
            s32 progress = (s32)frame - 16 - (s32)i * 12;
            sprite->invisible = progress < 0 || frame >= ORACLE_AWAKEN_FRAME;
            if (!sprite->invisible)
            {
                s32 duration = ORACLE_AWAKEN_FRAME - 16 - i * 12;
                s32 angle = progress * 128 / duration;
                s32 travel = 128 - Cos(angle, 128);
                sprite->x = startX[i] + (altarX - startX[i]) * travel / 256;
                sprite->y = startY[i] + (altarY - startY[i]) * travel / 256 - Sin(angle, 18);
            }
        }
        else
        {
            s32 spread = (s32)frame - ORACLE_AWAKEN_FRAME;
            u8 angle = (i - ORACLE_LIGHT_COUNT) * 256 / ORACLE_RING_COUNT;
            sprite->invisible = spread < 0 || spread >= 35;
            if (!sprite->invisible)
            {
                sprite->x = altarX + Cos(angle, 4 + spread * 2);
                sprite->y = altarY + Sin(angle, 2 + spread);
            }
        }
    }
    BuildOamBuffer();
}

static void CB2_InitOracleBridge(void)
{
    static const u16 runners[] = { OBJ_EVENT_GFX_RIVAL_MAY_NORMAL, OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL };
    struct SpriteTemplate lightTemplate = sTitlePetalTemplate;
    u32 i;

    if (UpdatePaletteFade())
        return;

    LoadTitleBackground(sOracleBridgeTiles, sizeof(sOracleBridgeTiles),
                        sOracleBridgePalette, sizeof(sOracleBridgePalette));
    SetVBlankCallback(NULL);
    ResetSpriteData();
    FreeAllSpritePalettes();
    gReservedSpritePaletteCount = 0;
    LoadOracleLightSprites();

    lightTemplate.tileTag = ORACLE_LIGHT_TAG;
    lightTemplate.callback = SpriteCallbackDummy;
    for (i = 0; i < ORACLE_LIGHT_COUNT; i++)
    {
        lightTemplate.paletteTag = TITLE_PETAL_TAG + i;
        sOracleSpriteIds[i] = CreateSprite(&lightTemplate, -12, 90, 0);
    }
    for (i = 0; i < ARRAY_COUNT(runners); i++)
    {
        u8 spriteId = CreateObjectGraphicsSprite(runners[i], SpriteCallbackDummy, -16, ORACLE_BRIDGE_DECK_Y - 16, 1);
        sOracleSpriteIds[ORACLE_LIGHT_COUNT + i] = spriteId;
        if (spriteId < MAX_SPRITES)
        {
            gSprites[spriteId].oam.priority = 0;
            StartSpriteAnim(&gSprites[spriteId], ANIM_RUN_EAST);
        }
    }

    AnimateSprites();
    BuildOamBuffer();
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(VBlankCB_TitleScreen);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_BG0_ON | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    SetMainCallback2(CB2_AnimateOracleBridge);
}

static void CB2_AnimateOracleBridge(void)
{
    u32 frame = ++gMain.state;
    u32 i;

    if (JOY_NEW(A_BUTTON | START_BUTTON | B_BUTTON) || frame == ORACLE_BRIDGE_END_FRAME)
    {
        BeginNormalPaletteFade(PALETTES_ALL, 0, gPaletteFade.y, 16, RGB_BLACK);
        SetMainCallback2(CB2_ShowAnimatedTitle);
        return;
    }

    if (frame == 28 || frame == 116)
        PlaySE(SE_M_REFLECT);

    for (i = 0; i < ORACLE_LIGHT_COUNT + 2; i++)
    {
        struct Sprite *sprite;
        s16 x;

        if (sOracleSpriteIds[i] >= MAX_SPRITES)
            continue;
        sprite = &gSprites[sOracleSpriteIds[i]];
        x = (s32)frame * 8 / 5 - 12 - (s16)i * 12;
        if (i == ORACLE_LIGHT_COUNT + 1)
            x -= 8;
        sprite->x = x;
        sprite->invisible = x < -8 || x >= DISPLAY_WIDTH + 8;
        if (i < ORACLE_LIGHT_COUNT)
            sprite->y = ORACLE_BRIDGE_DECK_Y - 24 + Sin((u8)(frame * 4 + i * 43), 10);
    }
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

void LoadShinyOracleCreditScreen(void)
{
    LoadTitleBackground(sShinyOracleCreditTiles, sizeof(sShinyOracleCreditTiles),
                        sShinyOracleCreditPalette, sizeof(sShinyOracleCreditPalette));
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
}

void CB2_InitTitleScreen(void)
{
    if (IS_FRLG)
        CB2_InitTitleScreenFrlg();
    else
        CB2_ShowAnimatedTitle();
}

void AnimateShinyOracleText(void)
{
    u8 phase = gMain.vblankCounter2 * 3;
    u32 brightness = 6 + Sin(phase, 6);

    BlendPalette(TITLE_TEXT_PALETTE_START, TITLE_TEXT_PALETTE_COUNT, brightness, RGB(26, 16, 10));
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
    if (!UpdatePaletteFade())
        AnimateShinyOracleText();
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
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        SetMainCallback2(CB2_ShowAnimatedTitle);
    }
}

static void CB2_GoToMainMenu(void)
{
    if (!UpdatePaletteFade())
        SetMainCallback2(CB2_InitMainMenu);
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
