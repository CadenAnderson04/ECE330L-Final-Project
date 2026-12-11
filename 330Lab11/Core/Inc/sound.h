#ifndef SOUND_H
#define SOUND_H

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
	SFX_NONE = 0,
	SFX_START,
	SFX_PLACE_VALID,
	SFX_PLACE_ERR,
	SFX_MISS,
	SFX_HIT,
	SFX_WIN
} sound_fx_t;

typedef struct
{
	uint16_t period_ticks;
	uint32_t duration_ticks;
} sfx_note_t;

void sound_play(sound_fx_t);
void sound_isr_step_tim7(void);

#endif

