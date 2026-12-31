#include "pos_store.h"

static void put_le32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++)
    {
        p[i] = (uint8_t)(v >> (8 * i));
    }
}

static uint32_t get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

void pos_encode(uint8_t *buf, const pos_rec_t *r)
{
    put_le32(buf, r->audio_id);
    put_le32(buf + 4, r->block);
}

bool pos_decode(const uint8_t *buf, size_t len, pos_rec_t *r)
{
    if (!buf || len != POS_FILE_SIZE)
    {
        return false;
    }
    r->audio_id = get_le32(buf);
    r->block = get_le32(buf + 4);
    return true;
}

bool pos_pick(uint64_t uid, uint64_t last_uid, uint32_t last_audio_id, pos_file_t state, const pos_rec_t *rec,
              uint32_t *block, uint32_t *audio_id)
{
    if (!uid)
    {
        return false;
    }
    if (uid == last_uid)
    {
        if (state != POS_FILE_MISSING)
        {
            return false; /* RTC position as before */
        }
        *block = 0;
        *audio_id = last_audio_id;
        return true;
    }
    if (state != POS_FILE_OK || !rec)
    {
        return false; /* new figure: from the beginning as before */
    }
    *block = rec->block;
    *audio_id = rec->audio_id;
    return true;
}
