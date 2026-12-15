#ifndef EVENTS_SHARED_US_TALK_H
#define EVENTS_SHARED_US_TALK_H

extern int us_voice_language_8c754c00;

/* The events read the language again after each call, including stop. */
#define US_TALK_START(japanese, english) US_TALK_PLAYER(0, japanese, english)
#define US_TALK_PLAYER(player, japanese, english)                 \
    do {                                                         \
        if (us_voice_language_8c754c00 == 0) {                   \
            event_talk_start(event_get_player(player), (japanese)); \
        }                                                        \
        if (us_voice_language_8c754c00 == 1) {                   \
            event_talk_start(event_get_player(player), (english)); \
        }                                                        \
    } while (0)

#define US_TALK_STOP() US_TALK_STOP_PLAYER(0)
#define US_TALK_STOP_PLAYER(player)                               \
    do {                                                         \
        if (us_voice_language_8c754c00 == 0) {                   \
            event_talk_stop(event_get_player(player));           \
        }                                                        \
        if (us_voice_language_8c754c00 == 1) {                   \
            event_talk_stop(event_get_player(player));           \
        }                                                        \
    } while (0)

#endif
