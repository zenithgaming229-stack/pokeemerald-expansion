// Named speakers use their native artwork. Other NPCs use a 32x32 field portrait.
#include "event_data.h"
#include "event_object_movement.h"
#include "palette.h"
#include "sprite.h"
#include "constants/characters.h"
#include "constants/event_objects.h"
#include "constants/speaker_names.h"

struct SpeakerArt
{
    u16 colors[16];
    u32 tiles[512];
};

#include "oracle_faces.h"

#define SPEAKER_PAL_TAG (BLEND_IMMUNE_FLAG | 0x5731)
static EWRAM_DATA u32 sSpeakerTiles[128] = {0};
static EWRAM_INIT u8 sSpeakerId = MAX_SPRITES;
static const struct SpriteFrameImage sSpeakerFrames[] = { obj_frame_tiles(sSpeakerTiles) };
static const struct OamData sSpeakerOam = {.size = 2};
static const struct SpriteTemplate sSpeakerTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sSpeakerOam,
    .images = sSpeakerFrames,
    .anims = gDummySpriteAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

// Keep the frame descriptor alive until the engine finishes its tile transfer.
static EWRAM_DATA struct SpriteFrameImage sLargeSpeakerFrame = {0};
static const struct OamData sLargeSpeakerOam = {.size = 3};
static const struct SpriteTemplate sLargeSpeakerTemplate =
{
    .tileTag = TAG_NONE,
    .paletteTag = TAG_NONE,
    .oam = &sLargeSpeakerOam,
    .images = &sLargeSpeakerFrame,
    .anims = gDummySpriteAnimTable,
    .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy,
};

static void ClearSpeakerPortrait(void)
{
    if (sSpeakerId < MAX_SPRITES)
    {
        struct Sprite *sprite = &gSprites[sSpeakerId];
        if (sprite->inUse && (sprite->template == &sSpeakerTemplate || sprite->template == &sLargeSpeakerTemplate))
            DestroySprite(sprite);
        FreeSpritePaletteByTag(SPEAKER_PAL_TAG);
        sSpeakerId = MAX_SPRITES;
    }
}

// Compare a game-encoded speaker label, without matching a name in the sentence.
static bool32 SpeakerLabel(const u8 *text, const char *label)
{
    while (*label)
    {
        u8 c = *text++;
        u8 expected = *label == ' ' ? CHAR_SPACE : *label == '.' ? CHAR_PERIOD : CHAR_A + *label - 'A';
        if (c >= CHAR_a && c <= CHAR_z)
            c -= CHAR_a - CHAR_A;
        if (c != expected)
            return FALSE;
        label++;
    }
    return *text == CHAR_COLON || *text == EOS;
}

static const struct SpeakerArt *GetSpeakerArt(const u8 *text, u32 gfx)
{
    if (SpeakerLabel(text, "MOM"))
        return &sArtMom;
    if (SpeakerLabel(text, "PROF. SAKURA") || SpeakerLabel(text, "SAKURA"))
        return &sArtSakura;
    if (gSpeakerName == gSpeakerNamesTable[SP_NAME_PLAYER]
        || (gSaveBlock2Ptr->playerName[0] != EOS
            && !StringCompareN(text, gSaveBlock2Ptr->playerName, StringLength(gSaveBlock2Ptr->playerName))
            && text[StringLength(gSaveBlock2Ptr->playerName)] == CHAR_COLON))
        return gSaveBlock2Ptr->playerGender == FEMALE ? &sArtHikari : &sArtRen;
    if (SpeakerLabel(text, "REN"))
        return &sArtRen;
    if (SpeakerLabel(text, "HIKARI"))
        return &sArtHikari;
    switch (gfx)
    {
    case OBJ_EVENT_GFX_MOM: return &sArtMom;
    case OBJ_EVENT_GFX_PROF_BIRCH: return &sArtSakura;
    case OBJ_EVENT_GFX_BRENDAN_NORMAL:
    case OBJ_EVENT_GFX_RIVAL_BRENDAN_NORMAL: return &sArtRen;
    case OBJ_EVENT_GFX_MAY_NORMAL:
    case OBJ_EVENT_GFX_RIVAL_MAY_NORMAL: return &sArtHikari;
    default: return NULL;
    }
}

// Ordinary NPCs use their own south-facing head and shoulders, even when turned.
static bool32 MakeNpcPortrait(const struct ObjectEventGraphicsInfo *info)
{
    if (!info || info->inanimate || info->compressionMode != OBJECT_EVENT_COMPRESSION_NONE
        || !info->images || !info->images[0].data || info->width != 16
        || (info->height != 32 && info->height != 16) || info->images[0].size < 8 * info->height)
        return FALSE;
    const u8 *pixels = info->images[0].data;
    u32 top = 0;
    for (; top < (u32)info->height; top++)
    {
        const u8 *line = pixels + (top / 8) * 64 + (top % 8) * 4;
        if (line[0] | line[1] | line[2] | line[3] | line[32] | line[33] | line[34] | line[35])
            break;
    }
    if (top == (u32)info->height)
        return FALSE;
    for (u32 y = 0; y < 32; y++)
    {
        u32 sy = top + y / 2;
        for (u32 tile = 0; tile < 4; tile++)
        {
            u32 row = 0;
            if (sy < (u32)info->height)
            {
                const u8 *src = pixels + (sy / 8) * 64 + (tile / 2) * 32 + (sy % 8) * 4 + (tile % 2) * 2;
                for (u32 x = 0; x < 4; x++)
                    row |= ((src[x / 2] >> (4 * (x % 2))) & 15u) * 17u << (x * 8);
            }
            sSpeakerTiles[(y / 8) * 32 + tile * 8 + y % 8] = row;
        }
    }
    return TRUE;
}

static void ShowSpeakerPortrait(void)
{
    ClearSpeakerPortrait();
    if (gMsgIsSignPost || IsMatchCallTaskActive())
        return;

    const struct ObjectEvent *npc = NULL;
    if (gSelectedObjectEvent < OBJECT_EVENTS_COUNT && gSpecialVar_LastTalked != LOCALID_NONE)
    {
        const struct ObjectEvent *obj = &gObjectEvents[gSelectedObjectEvent];
        if (obj->active && !obj->isPlayer && !obj->inanimate && obj->localId == gSpecialVar_LastTalked
            && obj->graphicsId < NUM_OBJ_EVENT_GFX && obj->spriteId < MAX_SPRITES && gSprites[obj->spriteId].inUse)
            npc = obj;
    }

    const struct SpeakerArt *art = GetSpeakerArt(gSpeakerName ? gSpeakerName : gStringVar4,
                                                npc ? npc->graphicsId : NUM_OBJ_EVENT_GFX);
    const u16 *colors;
    if (art)
    {
        sLargeSpeakerFrame.data = art->tiles;
        sLargeSpeakerFrame.size = sizeof(art->tiles);
        colors = art->colors;
    }
    else if (npc && MakeNpcPortrait(GetObjectEventGraphicsInfo(npc->graphicsId)))
    {
        colors = &gPlttBufferUnfaded[OBJ_PLTT_ID(gSprites[npc->spriteId].oam.paletteNum)];
    }
    else
        return;

    u32 slot = AllocSpritePalette(SPEAKER_PAL_TAG);
    if (slot >= 16)
        return;
    // Both visible regions end at y=112, just above the text.
    s16 x = GetNameboxWindowId() == WINDOW_NONE ? (art ? 32 : 24) : (art ? 128 : 112);
    u32 id = CreateSpriteAtEndUnchecked(art ? &sLargeSpeakerTemplate : &sSpeakerTemplate, x, 96, 0);
    if (id >= MAX_SPRITES)
    {
        FreeSpritePaletteByTag(SPEAKER_PAL_TAG);
        return;
    }
    LoadPalette(colors, OBJ_PLTT_ID(slot), 32);
    gSprites[id].oam.paletteNum = slot;
    sSpeakerId = id;
}
