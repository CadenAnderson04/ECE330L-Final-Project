#include "sound.h"
#include "stm32f4xx_hal.h"
#include <stddef.h>

// Example values assuming TIM7 ticks at ~125 kHz (1 tick = 8 us).
// Adjust period_ticks and duration_ticks to match your actual TIM7 interrupt rate.
static const sfx_note_t sfx_start[] = {
	{ 120U, 8750U },  // ~70 ms tone
	{ 95U,  8750U },
	{ 80U,  15000U }, // ~120 ms tone
	{ 0U,   0U }      // End sentinel
};

static const sfx_note_t sfx_place_valid[] = {
	{ 71U,  7500U },  // ~60 ms high ping
	{ 0U,   0U }
};

static const sfx_note_t sfx_place_err[] = {
	{ 319U, 11250U }, // ~90 ms low tone
	{ 0U,   5000U },  // ~40 ms pause
	{ 379U, 13750U }, // ~110 ms lower tone
	{ 0U,   0U }
};

static const sfx_note_t sfx_miss[] = {
	{ 189U, 10000U },
	{ 253U, 17500U },
	{ 0U,   0U }
};

static const sfx_note_t sfx_hit[] = {
	{ 106U, 7500U },
	{ 71U,  11250U },
	{ 0U,   0U }
};

static const sfx_note_t sfx_win[] = {
	{ 120U, 11250U },
	{ 95U,  11250U },
	{ 80U,  11250U },
	{ 60U,  27500U },
	{ 0U,   0U }
};

static const sfx_note_t *volatile g_seq = NULL;
static volatile uint8_t  g_note_idx = 0U;
static volatile uint32_t g_tone_ticks = 0U;
static volatile uint32_t g_note_ticks = 0U;

static const sfx_note_t *get_seq(sound_fx_t fx)
{
	switch (fx)
	{
		case SFX_START:     return sfx_start;
		case SFX_PLACE_VALID:  return sfx_place_valid;
		case SFX_PLACE_ERR: return sfx_place_err;
		case SFX_MISS:      return sfx_miss;
		case SFX_HIT:       return sfx_hit;
		case SFX_WIN:       return sfx_win;
		case SFX_NONE:
		default:            return NULL;
	}
}

void sound_play(sound_fx_t fx)
{
	const sfx_note_t *seq = get_seq(fx);
	if (seq == NULL)
	{
		return;
	}

	uint32_t primask = __get_PRIMASK();
	__disable_irq();

	g_seq = seq;
	g_note_idx = 0U;
	g_tone_ticks = 0U;
	g_note_ticks = 0U;

	__set_PRIMASK(primask);
}

void sound_isr_step_tim7(void)
{
	if (g_seq == NULL)
	{
		// Keep PD0 low when idle so output does not stay high on a rest/end
		GPIOD->ODR &= ~(1U << 0);
		return;
	}

	sfx_note_t cur = g_seq[g_note_idx];
	if (cur.duration_ticks == 0U)
	{
		g_seq = NULL;
		g_note_idx = 0U;
		g_tone_ticks = 0U;
		g_note_ticks = 0U;
		GPIOD->ODR &= ~(1U << 0);
		return;
	}

	if (cur.period_ticks > 0U)
	{
		g_tone_ticks++;
		if (g_tone_ticks >= cur.period_ticks)
		{
			g_tone_ticks = 0U;
			GPIOD->ODR ^= (1U << 0);
		}
	}
	else
	{
		// Rest/gap between notes
		g_tone_ticks = 0U;
		GPIOD->ODR &= ~(1U << 0);
	}

	g_note_ticks++;
	if (g_note_ticks >= cur.duration_ticks)
	{
		g_note_ticks = 0U;
		g_tone_ticks = 0U;
		g_note_idx++;
	}
}
