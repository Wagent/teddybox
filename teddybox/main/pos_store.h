#pragma once
/*
 * Position of every figure (resume_all, issue #95): <figure file>.pos next to
 * the figure on the SD card, e.g. /sdcard/CONTENT/0A1B2C3D/500304E0.pos.
 *
 * Minimal: 8 bytes, little endian
 *   audio ID (4)  content the position belongs to: new content on the same
 *                 figure, or a damaged file, does not match and starts over
 *   block (4)     TAF block (4 KB Ogg page) the playback was at, the value
 *                 the RTC memory keeps for the last figure; 0 = beginning
 * The UID is the file name. The file stays within one sector and is
 * overwritten in place, so a write is a single sector and less likely to
 * be cut off partway; any other size is not a position file.
 *
 * Written only when the figure is taken off, another one is placed, and at
 * power off / deep sleep, always while nothing plays (see playback.c).
 * Plain C without ESP-IDF, unit tested on a PC.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define POS_FILE_SIZE 8
#define POS_SUFFIX ".pos"

typedef struct
{
    uint32_t audio_id;
    uint32_t block;
} pos_rec_t;

/* fills buf (POS_FILE_SIZE bytes) */
void pos_encode(uint8_t *buf, const pos_rec_t *r);
/* false unless len is exactly POS_FILE_SIZE (cut off, foreign file) */
bool pos_decode(const uint8_t *buf, size_t len, pos_rec_t *r);

typedef enum
{
    POS_FILE_MISSING, /* no .pos file (never written, or deleted: start over) */
    POS_FILE_BAD,     /* there, but not readable / wrong size */
    POS_FILE_OK,      /* there; for the last figure only checked to exist */
} pos_file_t;

/*
 * When a figure is placed: what the playback should take as the last figure's
 * position before it starts (its audio ID check comes after this).
 *   - same figure as the last one (RTC memory, fast path): the RTC position
 *     stays, unless its .pos file is gone (deleted: from the beginning)
 *   - another figure: the position from its .pos file if readable
 * Returns true when the last position has to be set to (uid, *block, *audio_id).
 */
bool pos_pick(uint64_t uid, uint64_t last_uid, uint32_t last_audio_id, pos_file_t state, const pos_rec_t *rec,
              uint32_t *block, uint32_t *audio_id);
