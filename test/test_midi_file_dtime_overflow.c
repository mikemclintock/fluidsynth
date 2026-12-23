#include "test.h"
#include "midi/fluid_midi.h"
#include <limits.h>
#include <string.h>

/* Largest 4-byte variable-length delta-time: 0x0FFFFFFF ticks. */
#define MAX_DELTA 0xFF, 0xFF, 0xFF, 0x7F
/* Copyright meta event: stored nowhere, so it does not reset the
 * accumulated delta-time of the following event. */
#define COPYRIGHT_AT_MAX_DELTA MAX_DELTA, 0xFF, 0x02, 0x00
#define REP9 COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, \
    COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, \
    COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA
#define REP17 REP9, COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, \
    COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA, \
    COPYRIGHT_AT_MAX_DELTA, COPYRIGHT_AT_MAX_DELTA

#define MTHD 'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, 96

/* 9 * 0x0FFFFFFF = 2415919105 ticks before the EndOfTrack event:
 * more than INT_MAX, so accumulating it in a signed int (and summing
 * it into the track duration) used to overflow. */
static const unsigned char dtime_over_int_max[] =
{
    MTHD,
    'M', 'T', 'r', 'k', 0, 0, 0, 67,
    REP9,
    0, 0xFF, 0x2F, 0
};

/* 17 * 0x0FFFFFFF exceeds even UINT_MAX: the file must be rejected
 * instead of wrapping the accumulated delta-time around. */
static const unsigned char dtime_over_uint_max[] =
{
    MTHD,
    'M', 'T', 'r', 'k', 0, 0, 0, 123,
    REP17,
    0, 0xFF, 0x2F, 0
};

int main(void)
{
    fluid_settings_t *settings = new_fluid_settings();
    fluid_synth_t *synth;
    fluid_player_t *player;

    TEST_ASSERT(settings != NULL);
    TEST_SUCCESS(fluid_settings_setstr(settings, "player.timing-source", "sample"));
    synth = new_fluid_synth(settings);
    TEST_ASSERT(synth != NULL);

    player = new_fluid_player(synth);
    TEST_ASSERT(player != NULL);
    TEST_SUCCESS(fluid_player_add_mem(player, dtime_over_int_max, sizeof(dtime_over_int_max)));
    TEST_SUCCESS(fluid_player_play(player));
    TEST_SUCCESS(fluid_synth_process(synth, 64, 0, NULL, 0, NULL));
    TEST_ASSERT(player->ntracks == 1);
    /* Duration saturates at INT_MAX, the return type of the API. */
    TEST_ASSERT(fluid_player_get_total_ticks(player) == INT_MAX);
    delete_fluid_player(player);

    player = new_fluid_player(synth);
    TEST_ASSERT(player != NULL);
    TEST_SUCCESS(fluid_player_add_mem(player, dtime_over_uint_max, sizeof(dtime_over_uint_max)));
    TEST_SUCCESS(fluid_player_play(player));
    TEST_SUCCESS(fluid_synth_process(synth, 64, 0, NULL, 0, NULL));
    TEST_ASSERT(player->ntracks == 0);
    delete_fluid_player(player);

    delete_fluid_synth(synth);
    delete_fluid_settings(settings);
    return EXIT_SUCCESS;
}
