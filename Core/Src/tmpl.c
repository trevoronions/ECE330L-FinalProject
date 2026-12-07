/** !
 * Battleship implementation
 *
 * @file battleship.c
 *
 * @author Jacob Smith
 */

// headers
#include "tmpl.h"
#include <stdbool.h>
//define
#define SHIP_QUANTITY 5
#define SHIP_SEGMENTS 7
static int p1_ship_count = 0;
static int p2_ship_count = 0;
static bool prev_pc11 = 0; // to check if a button has been pressed
// forward declarations
static void poll_switches ( void );
static void poll_potentiometers ( void );
static void poll_buttons (void);
static void store_message ( const char *p_message );

static void state_start(void);
static void state_p1_place(void);
static void state_p2_place(void);
static void state_p1_turn(void);
static void state_p2_turn(void);
static void state_result(void);
typedef void fn_state(void);
//static const char *Message_Pointer;
//static const char *Save_Pointer;
//static uint32_t Message_Length = 0;
//static uint32_t Delay_msec = 200;
//static bool Animate_On = false;
//// data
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

char startingMessage[] = {SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
		CHAR_B,CHAR_A,CHAR_T,CHAR_T,CHAR_L,CHAR_E,CHAR_S,CHAR_H,CHAR_I,CHAR_P,
		SPACE,SPACE,SPACE,
		CHAR_T, CHAR_I, CHAR_M, CHAR_E, SPACE, SPACE, CHAR_T, CHAR_O, SPACE, SPACE, CHAR_P, CHAR_L, CHAR_A, CHAR_C, CHAR_E,
		SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE};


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
				.horizontal = {{ 0 }},
				.vertical   = {{ 0 }},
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
				.horizontal = {{ 0 }},
				.vertical   = {{0 }},
			},

			// player B's shot map is empty when the game starts
			[SHOT] =
			{
				.horizontal = {{ 0 }},
				.vertical   = {{ 0 }},
			}
		},
	},
};

extern void test(void)
{
    map testMap = players[PLAYER_A].maps[SHIP];

    testMap.horizontal[0][0] = HIT;
    testMap.horizontal[1][1] = HIT;
    testMap.horizontal[2][2] = HIT;

    testMap.vertical[0][6] = HIT;
    testMap.vertical[1][8] = HIT;

    draw_board(testMap);
}
extern void input_poll ( void )
{

	// poll the switches
	poll_switches();

	// poll the potentiometers
	poll_potentiometers();
	poll_buttons();

	// todo: poll any other input devices
	//

	// done
	return;
}

static void poll_switches ( void )
{

	// todo: store the state of the switches in device_state.sw


	// done
	return;
}

static void poll_potentiometers ( void )
{

	// iterate through each potentiometer and store the value in the corresponding index of device_state._pa
	for (int i = 0; i < 3; i++){

		ADC1->SQR3 = i + 1;

		ADC1->CR2 |= (1<<30);
		//wait for conversion to finish by checking the EOC flag
		while(!(ADC->CSR & (1 << 1)));

		// convert 12 bit to 8 bit max 256
		device_state._pa[i] = ADC1->DR >> 4;

	}



	return; //todo : unsure if I need
}

static void poll_buttons ( void ){



	    device_state.pc10 = (1 != ((GPIOC->IDR >> 10) & 0x1));
	    device_state.pc11 = (1 != ((GPIOC->IDR >> 11) & 0x1));
	    // Debug using LED 0
	    if (device_state.pc11)
	        GPIOD->ODR |= (1 << 0);
	    else
	        GPIOD->ODR &= ~(1 << 0);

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
	uint32_t time = HAL_GetTick();

	bool should_dim = (time % 5 == 0);
	bool should_blink = ((time / 250) % 2 == 0);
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


		switch(_map.horizontal[1][i]){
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
		switch(_map.horizontal[2][i]){
			case STILL:
				_board[i] |= 0;
				break;
			case HIT:
				_board[i] |= SEG7_BOTTOM;
				break;
			case MISS:
				_board[i] |= should_dim ? SEG7_BOTTOM : 0; // turns on SEG7_Bottom if should dim is true
				break;
			case CURSOR:
				_board[i] |= should_blink ? SEG7_BOTTOM : 0; // turns on seg7_bottom if should_blink is true
				break;


		}

	}




	// draw the vertical segments
	for (size_t i = 0; i < 8; i++)
	{

		// todo: set the top left segment based on the vertical[0] map
		switch(_map.vertical[0][i*2]) // this part tells it when to turn on (ie. only even)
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
		switch(_map.vertical[0][i*2+1]) // first part of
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
		switch(_map.vertical[1][i*2]) // first part of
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
		switch(_map.vertical[1][i*2+1]) // first part of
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
		GPIOE->ODR = (0XFF00 | _board[i]) & ~(1<<((7-i)+8)),
		GPIOE->ODR |= 0xFF00;

	// done
	return;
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
			if ( p1_ship_count == SHIP_QUANTITY )
				state = STATE_P2_PLACE;

			break;

		// player 2 places boats
		case STATE_P2_PLACE:

			// transition
			if (p2_ship_count == SHIP_QUANTITY)
				state = STATE_P1_TURN;

			break;

		// player 1 takes a shot
		case STATE_P1_TURN:

			// transition
			if ( 0 )
				state = STATE_P2_TURN;
			else if ( 0 )
				state = STATE_RESULT;

			break;

		// player 2 takes a shot
		case STATE_P2_TURN:

			// transition
			if ( 0 )
				state = STATE_P1_TURN;
			else
				state = STATE_RESULT;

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

void state_start ( void )
{

	// Display battle ship, time to place ships
	//DISPLAY STARTING MESSAGE

	Message_Pointer = &startingMessage[0];
	Save_Pointer = &startingMessage[0];
	Message_Length = sizeof(startingMessage)/sizeof(startingMessage[0]);
	Delay_msec = 200;
	Animate_On = 1;
	// Reset CRC value
	CRC->CR |= 1;
	// Calculate CRC
	for(int i = 0; i < Message_Length; i++){
		CRC->DR = startingMessage[i]; // goes thru whole message and puts it into data reg of crc
	}
	HAL_Delay(5000);



	// done
	return;
}

void state_p1_place ( void )
{
	// todo : scrolling player 1 message
	// todo : how to place with button
	bool place = device_state.pc11;
	// todo : have the visual map be one variable, and the actual map be a different
	map *actualMap = &players[PLAYER_A].maps[SHIP];
	map dispMap = *actualMap;
	bool verticalBool = (device_state._pa[2] >= 128); //  if above half way they will be vertical
	if(p1_ship_count == SHIP_QUANTITY){
		return;
	}
	if(p1_ship_count < 3){
		if (verticalBool != 1){
			// horizontal code
			int x = device_state._pa[0] * 8 / 256;
			int y = device_state._pa[1] * 3 / 256;

			if (place == 1 && dispMap.horizontal[y][x] != HIT){
				dispMap.horizontal[y][x] = HIT;
				actualMap->horizontal[y][x] = HIT;
				p1_ship_count++;
			}

			else{
				dispMap.horizontal[y][x] = CURSOR;
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256;
			int y = device_state._pa[1] * 2 / 256;

			if (place==1 && dispMap.vertical[y][x] != HIT){
				dispMap.vertical[y][x] = HIT;
				actualMap->vertical[y][x] = HIT;
				p1_ship_count++;
			}
			else{
				dispMap.vertical[y][x] = CURSOR;
			}
		}
	}
	else{
		if (verticalBool != 1){
			// horizontal code
			int x = device_state._pa[0] * 7 / 256; // seven because they are 2 long
			int y = device_state._pa[1] * 3 / 256;

			if (place == 1 && dispMap.horizontal[y][x] != HIT && dispMap.horizontal[y][x+1] != HIT){
				dispMap.horizontal[y][x] = HIT;
				actualMap->horizontal[y][x] = HIT;
				dispMap.horizontal[y][x+1] = HIT;
				actualMap->horizontal[y][x+1]= HIT;
				p1_ship_count++;
			}

			else{
				dispMap.horizontal[y][x] = CURSOR;
				dispMap.horizontal[y][x+1] = CURSOR;
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256;
			int y = 0; // set to zero b/c they are two tall

			if (place==1 && dispMap.vertical[y][x] != HIT && dispMap.vertical[y+1][x] != HIT){
				dispMap.vertical[y][x] = HIT;
				actualMap->vertical[y][x] = HIT;
				dispMap.vertical[y+1][x] = HIT;
				actualMap->vertical[y+1][x] = HIT;
				p1_ship_count++;

			}
			else{
				dispMap.vertical[y][x] = CURSOR;
				dispMap.vertical[y+1][x] = CURSOR;
			}
		}
	}
	
	draw_board(dispMap);





	//  Need to place boats for the first players (Need to update ship data)
	//

	// done
	return;
}

void state_p2_place ( void )
{

	// todo : Display ship map
	//  Need to place boats for the first players (Need to update ship data)
	// todo : scrolling player 1 message
	// todo : how to place with button
	bool place = device_state.pc11;
	// todo : have the visual map be one variable, and the actual map be a different
	map *actualMap = &players[PLAYER_B].maps[SHIP];
	map dispMap = *actualMap;
	bool verticalBool = (device_state._pa[2] >= 128); //  if above half way they will be vertical
	if(p2_ship_count == SHIP_QUANTITY){
		return;
	}
	if(p2_ship_count < 3){
		if (verticalBool != 1){
			// horizontal code
			int x = device_state._pa[0] * 8 / 256;
			int y = device_state._pa[1] * 3 / 256;

			if (place == 1 && dispMap.horizontal[y][x] != HIT){
				dispMap.horizontal[y][x] = HIT;
				actualMap->horizontal[y][x] = HIT;
				p2_ship_count++;
			}

			else{
				dispMap.horizontal[y][x] = CURSOR;
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256;
			int y = device_state._pa[1] * 2 / 256;

			if (place==1 && dispMap.vertical[y][x] != HIT){
				dispMap.vertical[y][x] = HIT;
				actualMap->vertical[y][x] = HIT;
				p2_ship_count++;
			}
			else{
				dispMap.vertical[y][x] = CURSOR;
			}
		}
	}
	else{
		if (verticalBool != 1){
			// horizontal code
			int x = device_state._pa[0] * 7 / 256; // seven because they are 2 long
			int y = device_state._pa[1] * 3 / 256;

			if (place == 1 && dispMap.horizontal[y][x] != HIT && dispMap.horizontal[y][x+1] != HIT){
				dispMap.horizontal[y][x] = HIT;
				actualMap->horizontal[y][x] = HIT;
				dispMap.horizontal[y][x+1] = HIT;
				actualMap->horizontal[y][x+1]= HIT;
				p2_ship_count++;
			}

			else{
				dispMap.horizontal[y][x] = CURSOR;
				dispMap.horizontal[y][x+1] = CURSOR;
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256;
			int y = 0; // set to zero b/c they are two tall

			if (place==1 && dispMap.vertical[y][x] != HIT && dispMap.vertical[y+1][x] != HIT){
				dispMap.vertical[y][x] = HIT;
				actualMap->vertical[y][x] = HIT;
				dispMap.vertical[y+1][x] = HIT;
				actualMap->vertical[y+1][x] = HIT;
				p2_ship_count++;

			}
			else{
				dispMap.vertical[y][x] = CURSOR;
				dispMap.vertical[y+1][x] = CURSOR;
			}
		}
	}
	
	draw_board(dispMap);


	// done
	return;
}

void state_p1_turn ( void )
{

	// todo: Display player 1 turn
	// Display shot map
	// blink as cursor moves across, then confirm shot and update shot map

	// done
	return;
}

void state_p2_turn ( void )
{

	// todo
	//

	// done
	return;
}

void state_result ( void )
{

	// todo: display Winner player x
	//

	// done
	return;
}
