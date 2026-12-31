/* <figure>.pos: encoding, broken files, and which position a placed figure starts from */
#include <stdio.h>
#include <string.h>
#include "pos_store.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main(void)
{
    uint8_t buf[POS_FILE_SIZE];
    pos_rec_t r = {0x5F3A1C00u, 1234}, d;

    /* 8 bytes, little endian: audio ID, block */
    CHECK(POS_FILE_SIZE == 8);
    pos_encode(buf, &r);
    CHECK(!memcmp(buf, "\x00\x1C\x3A\x5F\xD2\x04\x00\x00", 8));
    CHECK(pos_decode(buf, sizeof(buf), &d) && d.audio_id == r.audio_id && d.block == r.block);

    /* cut off, longer (foreign file), empty */
    CHECK(!pos_decode(buf, 7, &d));
    CHECK(!pos_decode(buf, 9, &d));
    CHECK(!pos_decode(buf, 0, &d));
    CHECK(!pos_decode(NULL, 8, &d));

    uint32_t block = 99, aid = 99;
    const uint64_t A = 0x1111, B = 0x2222;
    pos_rec_t ra = {0xAAAA, 500};

    /* another figure with a readable file: its position and audio ID (the
       playback then compares the audio ID with the file: a damaged .pos
       or new content starts from the beginning) */
    CHECK(pos_pick(A, B, 0xBBBB, POS_FILE_OK, &ra, &block, &aid) && block == 500 && aid == 0xAAAA);
    /* nothing in RTC memory (cold start) */
    CHECK(pos_pick(A, 0, 0, POS_FILE_OK, &ra, &block, &aid) && block == 500);
    /* no file / unreadable file: from the beginning as before (unchanged state) */
    CHECK(!pos_pick(A, B, 0, POS_FILE_MISSING, NULL, &block, &aid));
    CHECK(!pos_pick(A, B, 0, POS_FILE_BAD, NULL, &block, &aid));

    /* same figure as in RTC memory: RTC fast path, the file is not read */
    CHECK(!pos_pick(A, A, 0xAAAA, POS_FILE_OK, NULL, &block, &aid));
    CHECK(!pos_pick(A, A, 0xAAAA, POS_FILE_BAD, NULL, &block, &aid));
    /* ... but its .pos was deleted: from the beginning */
    block = 99;
    CHECK(pos_pick(A, A, 0xAAAA, POS_FILE_MISSING, NULL, &block, &aid) && block == 0 && aid == 0xAAAA);

    /* no UID: nothing */
    CHECK(!pos_pick(0, 0, 0, POS_FILE_OK, &ra, &block, &aid));

    /* played to the end: stored as block 0, starts from the beginning */
    pos_rec_t end = {0xAAAA, 0};
    pos_encode(buf, &end);
    CHECK(pos_decode(buf, sizeof(buf), &d) && pos_pick(A, B, 0, POS_FILE_OK, &d, &block, &aid) && block == 0);

    printf("pos_store: %s\n", fails ? "FAILED" : "all tests ok");
    return fails != 0;
}
