/** !
 * Battleship implementation
 *
 * @file battleship.c
 *
 * @author Jacob Smith
 */

// headers
#include "tmpl.h"
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

// forward declarations
static void poll_switches ( void );
static void poll_potentiometers ( void );
static void store_message ( const char *p_message );

void state_start(void);
void state_p1_place(void);
void state_p2_place(void);
void state_p1_turn(void);
void state_p2_turn(void);
void state_result(void);

// data
static fn_state *_pfn_states[] =
{
	[STATE_START]    = state_start,
	[STATE_P1_PLACE] = state_p1_place,
	[STATE_P2_PLACE] = state_p2_place,
	[STATE_P1_TURN]  = state_p1_turn,
	[STATE_P2_TURN]  = state_p2_turn,
	[STATE_RESULT]   = state_result,
};

struct
{
	unsigned short sw;     // the switches (16 switches -> 16 bits -> short)
	unsigned short ld;     // the led's (16 leds -> 16 bits -> short)
	bool pc10;             // true IF PC10 is down ELSE false
	bool pc11;             // true IF PC11 is down ELSE false
	unsigned short _pa[3]; // raw potentiometer values (3 potentiometers -> 3 values -> array of 3 shorts)
	unsigned int time;     // the time (in ms) since the board started (incremented by timer interrupt)
}
device_state =
{
	.sw   = 0,
	.ld   = 0,
	.pc10 = false,
	.pc11 = false,
	._pa  =
	{
		0, // <- PA1
		0, // <- PA2
		0, // <- PA3
	},
};

// player data
player players[PLAYER_QUANTITY]  =
{

	// player A's data
	[PLAYER_A] =
	{

		// player A's maps
		.maps =
		{

			// player A's ship map is empty when the game starts
			[SHIP] =
			{
				.horizontal =
				{
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
				},
				.vertical =
				{
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
					{ STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, STILL, },
				},
			},

			// player A's shot map is empty when the game starts
			[SHOT] =
			{
				.horizontal = { 0 },
				.vertical   = { 0 },
			}
		}

	},

	// Player B's data
	[PLAYER_B] =
	{

		// player B's maps
		.maps =
		{

			// player B's ship map is empty when the game starts
			[SHIP] =
			{
				.horizontal = { 0 },
				.vertical   = { 0 },
			},

			// player B's shot map is empty when the game starts
			[SHOT] =
			{
				.horizontal = { 0 },
				.vertical   = { 0 },
			}
		},
	},
};

extern void input_poll ( void )
{

	// poll the switches
	poll_switches();

	// poll the potentiometers
	poll_potentiometers();

	// todo: poll any other input devices
	device_state.pc10 = ((GPIOC-> IDR & (1 << 10)) == 0); // PC10 button enter when low/pressed
	device_state.pc11 = (GPIOC-> IDR & (1 << 11)) == 0; // PC11 button enter when low/pressed

	// done
	return;
}

static void poll_switches ( void ) //Consider what switches will be used
{

	// todo: store the state of the switches in device_state.sw
	//
	device_state.sw = GPIOC->IDR;

	// done
	return;
}

static void poll_potentiometers ( void )
{

	// todo: iterate through each potentiometer and store the value in the corresponding index of device_state._pa
	//
	for (int i = 0; i < 3; i++)
	    {
	        // Select ADC channel 1, 2, or 3.
	        ADC1->SQR3 = i + 1;

	        // Clear any previous end-of-conversion flag.
	        ADC1->SR &= ~(1U << 1);

	        // Start this channel's conversion.
	        ADC1->CR2 |= (1U << 30);

	        // Wait until this conversion finishes.
	        while ((ADC1->SR & (1U << 1)) == 0U)
	        {
	        }

	        // Save the result before selecting another channel.
	        device_state._pa[i] = ADC1->DR;
	    }
	// done
	return;
}

extern void timer_step ( void )
{

	// todo: call this function from the SysTick handler
	//

	// increment the time
	device_state.time++;

	// done
	return;
}

extern void draw_board ( map _map )
{

	// initialized data
	unsigned char _board[8] = { 0 };
	bool should_dim   = (device_state.time % 2 == 0 );
	bool should_blink = ( (device_state.time / 250) % 2 == 0 );

	// draw the horizontal segments
	for (size_t i = 0; i < 8; i++)
	{

		// set the top segment based on the horizontal[0] map
		switch(_map.horizontal[0][i])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_TOP;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_TOP : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_TOP : 0;
				break;
		}

		// todo: set the middle segment based on the horizontal[1] map
		//
		switch(_map.horizontal[1][i])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_MIDDLE;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_MIDDLE : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_MIDDLE : 0;
				break;
		}

		// todo: set the bottom segment based on the horizontal[2] map
		//
		switch(_map.horizontal[2][i])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_BOTTOM;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_BOTTOM : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_BOTTOM : 0;
				break;
		}
	}

	// draw the vertical segments
	for (size_t i = 0; i < 8; i++)
	{

		// todo: set the top left segment based on the vertical[0] map
		//
		switch(_map.vertical[0][2*i])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_TOP_LEFT;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_TOP_LEFT : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_TOP_LEFT : 0;
				break;
		}

		// todo: set the top right segment based on the vertical[0] map
		//
		switch(_map.vertical[0][(2*i)+1])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_TOP_RIGHT;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_TOP_RIGHT : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_TOP_RIGHT : 0;
				break;
		}

		// todo: set the bottom left segment based on the vertical[1] map
		//
		switch(_map.vertical[1][2*i])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_BOTTOM_LEFT;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_BOTTOM_LEFT : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_BOTTOM_LEFT : 0;
				break;
		}


		// todo: set the bottom right segment based on the vertical[1] map
		//
		switch(_map.vertical[1][(2*i)+1])
		{
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_BOTTOM_RIGHT;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_BOTTOM_RIGHT : 0;
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_BOTTOM_RIGHT : 0;
				break;
		}

	}

	// write the board array to the seven segment display
	for(int i = 0; i < 8; i++)
		GPIOE->ODR = (0XFF00 | ~_board[i]) & ~(1<<((7-i)+8)),
		GPIOE->ODR |= 0xFF00;

	// done
	return;
}

// Main prepares this image. SysTick displays it.
static map placement_display;
static volatile bool placement_display_ready = false;

void placement_display_step(void)
{
    if (placement_display_ready && Animate_On == 0)
    {
        draw_board(placement_display);
    }
}

// Return true once for each debounced PC10 press.
static bool placement_pressed(int player_number)
{
    // Static variables retain their values between calls to this function.

    // Remember which player was handled during the previous call.
    // -1 ensures the first player triggers the setup block below.
    static int previous_player = -1;

    // Remember the last observed button state.
    // true means pressed, and false means released.
    static bool previous_button = true;

    // Remember whether a release has occurred so another press can count.
    // false prevents a held button from repeatedly placing ships.
    static bool armed = false;

    // Remember the time when the button last changed or setup began.
    // This timestamp is used to measure the 20 ms debounce interval.
    static uint32_t changed_at = 0;

    bool button = device_state.pc10;
    uint32_t now = HAL_GetTick();

    // Require a fresh release when a player's setup begins.
    if (player_number != previous_player)
    {
        // Remember that this player's placement phase has begun.
        previous_player = player_number;

        // Start tracking the button from its current pressed/released state.
        previous_button = button;

        // Begin a new debounce interval using the current time.
        changed_at = now;

        // Require this player to release the button before placing a ship.
        // This prevents the previous phase's held press from carrying over.
        armed = false;
    }

    if (button != previous_button)
    {
        // Remember the newly observed button state.
        previous_button = button;

        // Restart the debounce interval after every button change.
        // Button bounce keeps restarting this timer until the input settles.
        changed_at = now;
    }

    // Wait for the button state to remain stable for 20 ms.
    if ((uint32_t)(now - changed_at) < 20U)
    {
        return false;
    }

    // !button means button is false, so PC10 is released.
    // Reaching here means that release has been stable for at least 20 ms.
    if (!button)
    {
        // Allow the next stable press to count as one placement request.
        armed = true;

        // Releasing the button does not request a placement.
        return false;
    }

    if (armed)
    {
        armed = false;
        return true;
    }

    return false;
}

static void place_boats(int player_number)
{
    if (players[player_number].boats >= 5)
    {
        return;
    }

    Animate_On = 0;

    // First three ships are singles. Last two are doubles.
    int length = 1;

    if (players[player_number].boats >= 3)
    {
        length = 2;
    }

    // 1U << 12 creates a mask with only bit 12 set.
    // & isolates bit 12 from the stored GPIOC switch reading.
    // != 0U produces true when PC12 is high, selecting vertical placement.
    // A low PC12 produces false, selecting horizontal placement.
    // The U suffix specifies an unsigned integer.
    bool vertical = (device_state.sw & (1U << 12)) != 0U;

    int x;
    int y;

    // Convert potentiometer readings into map coordinates.
    if (vertical)
    {
        x = device_state._pa[0] / 256;   // 0 through 15
        y = device_state._pa[1] / 2048;  // 0 through 1
    }
    else
    {
        x = device_state._pa[0] / 512;          // 0 through 7
        y = (device_state._pa[1] * 3U) / 4096U; // 0 through 2
    }

    // Keep the entire ship inside the selected map.
    const int max_x = vertical ? 15 : 8 - length;
    const int max_y = vertical ? 2 - length : 2;

    if (x < 0) x = 0;
    if (x > max_x) x = max_x;
    if (y < 0) y = 0;
    if (y > max_y) y = max_y;

    map board = players[player_number].maps[SHIP];
    bool valid = true;

    // Check that every segment fits and is empty.
    if (vertical)
    {
        if (y + length > 2)
        {
            valid = false;
        }
        else
        {
            for (int i = 0; i < length; i++)
            {
                if (board.vertical[y + i][x] != STILL)
                {
                    valid = false;
                }
            }
        }
    }
    else
    {
        if (x + length > 8)
        {
            valid = false;
        }
        else
        {
            for (int i = 0; i < length; i++)
            {
                if (board.horizontal[y][x + i] != STILL)
                {
                    valid = false;
                }
            }
        }
    }

    // Sample the button even when the position is invalid.
    bool pressed = placement_pressed(player_number);

    if (pressed && valid)
    {
        // A single ship occupies one display segment.
        // A double ship occupies two display segments.
        // This loop marks each occupied segment in the local board copy.
        // Here, HIT makes the ship segment display at full brightness.
        for (int i = 0; i < length; i++)
        {
            if (vertical)
            {
                // Keep column x fixed and move down through rows y + i.
                board.vertical[y + i][x] = HIT;
            }
            else
            {
                // Keep row y fixed and move right through columns x + i.
                board.horizontal[y][x + i] = HIT;
            }
        }

        // Copy the completed local board into this player's saved ship map.
        // This preserves the ship after this function returns.
        players[player_number].maps[SHIP] = board;

        // Count one successfully placed ship.
        // A double occupies two segments but still counts as one ship.
        players[player_number].boats++;
    }

    // Preview every segment of the ship using the blinking cursor.
    for (int i = 0; i < length; i++)
    {
        if (vertical)
        {
            // Stay within the two vertical rows.
            if (y + i < 2)
            {
                board.vertical[y + i][x] = CURSOR;
            }
        }
        else
        {
            // Stay within the eight horizontal columns.
            if (x + i < 8)
            {
                board.horizontal[y][x + i] = CURSOR;
            }
        }
    }

    // On the next call, board is copied from the saved ship map again.
    // Moving the cursor therefore restores the previous position's
    // original appearance, including any ship underneath it.

    // Pause interrupts briefly while publishing the whole image.
    uint32_t saved_interrupts = __get_PRIMASK();

    __disable_irq();

    placement_display = board;
    placement_display_ready = true;

    __set_PRIMASK(saved_interrupts);
}

static bool turn_shot_completed = false;
static int remaining_ships[PLAYER_QUANTITY] = { 7, 7 };

#define SHOT_FEEDBACK_MS 800U

static uint32_t shot_feedback_started_at = 0;
static int winning_player = -1;

static bool feedback_finished(void)
{
    return turn_shot_completed &&
           (uint32_t)(HAL_GetTick() - shot_feedback_started_at)
               >= SHOT_FEEDBACK_MS;
}

// Helper to check whether a single target cell is already in the shooter's shot map.
static bool already_fired_at(int shooter, bool vertical, int x, int y)
{
    const map *shots = &players[shooter].maps[SHOT];
    cell_t state = vertical ? shots->vertical[y][x] : shots->horizontal[y][x];
    return (state == HIT || state == MISS);
}

// Helper to read/write a cell on a given map layer (SHIP or SHOT).
static cell_t *get_map_cell(int player_idx, map_type_t layer, bool vertical, int x, int y)
{
    map *m = &players[player_idx].maps[layer];
    return vertical ? &m->vertical[y][x] : &m->horizontal[y][x];
}

// Shared turn routine for P1 (shooter=PLAYER_A, target=PLAYER_B) and P2 (shooter=PLAYER_B, target=PLAYER_A).
static void take_shot(int shooter, int target)
{
    Animate_On = 0;
    if (turn_shot_completed)
        return;

    // Optional: use SW bit 12 to pick vertical vs. horizontal grid, or lock to one orientation.
    bool vertical = (device_state.sw & (1U << 12)) != 0U;

    int x = vertical ? (device_state._pa[0] / 256)          // 0..15
                     : (device_state._pa[0] / 512);         // 0..7
    int y = vertical ? (device_state._pa[1] / 2048)         // 0..1
                     : ((device_state._pa[1] * 3U) / 4096U); // 0..2

    // Reuse or mirror placement_pressed(shooter) so a held PC10 press does not fire immediately.
    bool pressed = placement_pressed(shooter);
    bool repeat_shot = already_fired_at(shooter, vertical, x, y);

    if (pressed && !repeat_shot && !turn_shot_completed)
    {
        cell_t *target_ship_cell = get_map_cell(target, SHIP, vertical, x, y);
        cell_t *shooter_shot_cell = get_map_cell(shooter, SHOT, vertical, x, y);

        if (*target_ship_cell == HIT)
        {
            *shooter_shot_cell = HIT;
            *target_ship_cell = STILL; // Mark segment destroyed so it is not counted twice.
            if (remaining_ships[target] > 0)
            {
                remaining_ships[target]--;
            }
        }
        else
        {
            *shooter_shot_cell = MISS;
        }

        shot_feedback_started_at = HAL_GetTick();
        turn_shot_completed = true;
    }

    // Build display image from the shooter's SHOT map plus a blinking CURSOR at (x, y).
    map view = players[shooter].maps[SHOT];
    if (!turn_shot_completed)
    {
        if (vertical && y < 2 && x < 16)
        {
            view.vertical[y][x] = CURSOR;
        }
        else if (!vertical && y < 3 && x < 8)
        {
            view.horizontal[y][x] = CURSOR;
        }
    }

    uint32_t saved_interrupts = __get_PRIMASK();
    __disable_irq();
    placement_display = view;
    placement_display_ready = true;
    __set_PRIMASK(saved_interrupts);
}

extern void game_logic ( void )
{

	// static data
	static int state = STATE_START;

	// update
	_pfn_states[state]();

	// state transition
	switch (state)
	{
		case STATE_START:
			if ( device_state.pc10 )
				state = STATE_P1_PLACE;
			break;

		// player 1 places boats
		case STATE_P1_PLACE:

			// transition
			if (players[PLAYER_A].boats == 5){
				state = STATE_P2_PLACE;
			}
			break;

		// player 2 places boats
		case STATE_P2_PLACE:

			// transition
			if (players[PLAYER_B].boats == 5) {
				state = STATE_P1_TURN;
			}
			break;

		// player 1 takes a shot
		case STATE_P1_TURN:
		    if (feedback_finished()) {
		        turn_shot_completed = false;

		        if (remaining_ships[PLAYER_B] == 0) {
		            winning_player = PLAYER_A;
		            state = STATE_RESULT;
		        } else {
		            state = STATE_P2_TURN;
		        }
		    }
		    break;

		// player 2 takes a shot
		case STATE_P2_TURN:
		    if (feedback_finished()) {
		        turn_shot_completed = false;

		        if (remaining_ships[PLAYER_A] == 0) {
		            winning_player = PLAYER_B;
		            state = STATE_RESULT;
		        } else {
		            state = STATE_P1_TURN;
		        }
		    }
			break;

		// game over
		case STATE_RESULT:
			if ( device_state.pc10 )
				state = STATE_START;
			break;

		// unknown state -> reset
		default:
			state = STATE_START;
			break;
	}

	// done
	return;
}

void state_start ( void ) // High Level functionality, display BATTLESHIP until button is pressed and wipe previous game contents
{

	// todo
    static bool initialized = false;

    // Static storage keeps the message available to SysTick.
    static char title[] =
    {
        SPACE, SPACE, SPACE, SPACE,
        SPACE, SPACE, SPACE, SPACE,

        CHAR_B, CHAR_A, CHAR_T, CHAR_T, CHAR_L,
        CHAR_E, CHAR_S, CHAR_H, CHAR_I, CHAR_P,

        SPACE, SPACE, SPACE, SPACE,
        SPACE, SPACE, SPACE, SPACE
    };

    // Initialize once when entering the start screen.
    if (!initialized)
    {
    	shot_feedback_started_at = 0;
    	winning_player = -1;
    	placement_display_ready = false;
        // Pause scrolling while updating the marquee settings.
        Animate_On = 0;

        // Clear both players' maps and boat counts.
        // STILL is zero in the template.
        memset(players, 0, sizeof(players));
        remaining_ships[PLAYER_A] = 7;
        remaining_ships[PLAYER_B] = 7;
        turn_shot_completed = false;

        Save_Pointer = title;
        Message_Pointer = title;
        Message_Length = (char)(sizeof(title) / sizeof(title[0]));

        Delay_msec = 200;
        Delay_counter = 0;

        Animate_On = 1;
        initialized = true;
    }

    // Prepare to leave the start screen.
    if (device_state.pc10)
    {
        Animate_On = 0;

        // Allow initialization when a future game returns here.
        initialized = false;
    }

	return;
}

void state_p1_place ( void ) //
{

	// todo
	place_boats(PLAYER_A);

	// done
	return;
}

void state_p2_place ( void )
{

	// todo
	place_boats(PLAYER_B);

	// done
	return;
}

void state_p1_turn(void)
{
    take_shot(PLAYER_A, PLAYER_B);
}

void state_p2_turn(void)
{
    take_shot(PLAYER_B, PLAYER_A);
}

void state_result ( void )
{

	// todo
	//

	// done
	return;
}
