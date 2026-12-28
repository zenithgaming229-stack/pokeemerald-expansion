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
#include <string.h>
#include "oracle_hikari.h"

#include "bg.h"
#include "graphics.h"

// Field BG0 is 32 tiles wide. Keep the portrait above dialogue row 14,
// outside the window frame graphics and below the map blocks at tile 0x300.
#define FACE_TILE 0x280
#define FACE_PAL BG_PLTT_ID(13)
static EWRAM_DATA u32 sSpeakerTiles[128] = {0};
static EWRAM_DATA const struct SpeakerArt *sPendingSpeaker = NULL;
static EWRAM_DATA struct
{
    u16 *map;
    u16 saved[48], frame[30], normal[16], faded[16];
    u8 x, y, width, height;
} sFace = {0};

// Only the upper edge is raised. The lower edge uses flipped copies of
// the original frame, so leave its tiles and the text window untouched.
#define FACE_FRAME_TILE (FACE_TILE + 48)
static EWRAM_DATA u32 sFaceFrame[7 * 8] = {0};

static void JoinPortraitToFrame(u16 *map)
{
    for (u32 tile = 0; tile < 7; tile++)
    {
        for (u32 row = 0; row < 8; row++)
        {
            u32 src = tile * 8 + (row < 5 ? row + 3 : 7);
            memcpy(&sFaceFrame[tile * 8 + row], &gMessageBox_Gfx[src * 4], 4);
        }
    }
    if (LoadBgTiles(0, sFaceFrame, sizeof(sFaceFrame), FACE_FRAME_TILE) == 0xFFFF)
        return;

    for (u32 x = 0; x < 30; x++)
    {
        u16 *entry = &map[14 * 32 + x];
        u32 tile = (*entry & 0x3FF) - DLG_WINDOW_BASE_TILE_NUM;
        if (tile < 7 && (*entry >> 12) == DLG_WINDOW_PALETTE_NUM)
        {
            sFace.frame[x] = *entry;
            *entry = (*entry & 0xFC00) | (FACE_FRAME_TILE + tile);
        }
    }
}

static void ClearSpeakerPortrait(void)
{
    if (sFace.map && sFace.map == GetBgTilemapBuffer(0))
    {
        for (u32 j = 0; j < sFace.height; j++)
        {
            for (u32 i = 0; i < sFace.width; i++)
            {
                u32 index = (sFace.y + j) * 32 + sFace.x + i;
                u32 tile = j * sFace.width + i;
                if (sFace.map[index] == ((13 << 12) | (FACE_TILE + tile)))
                    sFace.map[index] = sFace.saved[tile];
            }
        }
        for (u32 x = 0; x < 30; x++)
        {
            u16 *entry = &sFace.map[14 * 32 + x];
            u32 tile = (*entry & 0x3FF) - FACE_FRAME_TILE;
            if (tile < 7 && (*entry >> 12) == DLG_WINDOW_PALETTE_NUM)
                *entry = sFace.frame[x];
        }
        memcpy(&gPlttBufferUnfaded[FACE_PAL], sFace.normal, 32);
        memcpy(&gPlttBufferFaded[FACE_PAL], sFace.faded, 32);
        CopyBgTilemapBufferToVram(0);
    }
    sFace.map = NULL;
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
    if (text[0] == PLACEHOLDER_BEGIN && text[2] == CHAR_COLON)
    {
        if (text[1] == PLACEHOLDER_ID_RIVAL)
            return gSaveBlock2Ptr->playerGender == FEMALE ? &sArtRen : &sArtHikari;
        if (text[1] == PLACEHOLDER_ID_PLAYER)
            return gSaveBlock2Ptr->playerGender == FEMALE ? &sArtHikari : &sArtRen;
    }
    if (text == gSpeakerNamesTable[SP_NAME_MOM] || SpeakerLabel(text, "MOM") || SpeakerLabel(text, "MUM"))
        return &sArtMom;
    if (SpeakerLabel(text, "PROF. SAKURA") || SpeakerLabel(text, "SAKURA"))
        return &sArtSakura;
    if ((text == gSpeakerNamesTable[SP_NAME_PLAYER])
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
    // Short sprites may have blank rows at the bottom. Shift down in
    // reverse order so the source pixels survive the in-place move.
    u32 end = 32;
    while (end)
    {
        u32 i = ((end - 1) / 8) * 32 + (end - 1) % 8;
        if (sSpeakerTiles[i] | sSpeakerTiles[i + 8] | sSpeakerTiles[i + 16] | sSpeakerTiles[i + 24])
            break;
        end--;
    }
    if (!end)
        return FALSE;
    if (end < 32)
    {
        for (s32 y = 31; y >= 0; y--)
        {
            s32 sy = y - (32 - (s32)end);
            for (u32 j = 0; j < 32; j += 8)
                sSpeakerTiles[y / 8 * 32 + j + y % 8] = sy < 0 ? 0 : sSpeakerTiles[sy / 8 * 32 + j + sy % 8];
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

    const struct SpeakerArt *art = sPendingSpeaker;
    if (!art && gSpeakerName)
        art = GetSpeakerArt(gSpeakerName, NUM_OBJ_EVENT_GFX);
    if (!art)
        art = GetSpeakerArt(gStringVar4, npc ? npc->graphicsId : NUM_OBJ_EVENT_GFX);

    if (art == &sArtHikari)
        art = HikariMood(gStringVar4);
    const u16 *colors;
    const u32 *tiles;
    if (art)
    {
        tiles = art->tiles;
        colors = art->colors;
    }
    else if (npc && MakeNpcPortrait(GetObjectEventGraphicsInfo(npc->graphicsId)))
    {
        tiles = sSpeakerTiles;
        colors = &gPlttBufferUnfaded[OBJ_PLTT_ID(gSprites[npc->spriteId].oam.paletteNum)];
    }
    else
        return;

    u16 *map = GetBgTilemapBuffer(0);
    u32 width = art ? 8 : 4;
    u32 height = art ? 6 : 4;
    if (!map || LoadBgTiles(0, tiles, width * height * 32, FACE_TILE) == 0xFFFF)
        return;

    JoinPortraitToFrame(map);
    sFace.map = map;
    sFace.width = width;
    sFace.height = height;
    sFace.x = GetNameboxWindowId() == WINDOW_NONE ? (art ? 0 : 1) : 12;
    sFace.y = 14 - height;
    for (u32 j = 0; j < height; j++)
        memcpy(&sFace.saved[j * width], &map[(sFace.y + j) * 32 + sFace.x], width * sizeof(u16));
    memcpy(sFace.normal, &gPlttBufferUnfaded[FACE_PAL], 32);
    memcpy(sFace.faded, &gPlttBufferFaded[FACE_PAL], 32);
    LoadPalette(colors, FACE_PAL, 32);
    WriteSequenceToBgTilemapBuffer(0, FACE_TILE, sFace.x, sFace.y, width, height, 13, 1);
    CopyBgTilemapBufferToVram(0);
}
