/** !
 * Battleship implementation
 *
 * @file battleship.c
 *
 * @author Trevor Onions and Sebastian Delgado
 */

// headers
#include "battleship.h"
#include <stdbool.h>
//define
#define SHIP_QUANTITY 5
#define SHIP_SEGMENTS 7
static int p1_ship_count = 0;
static int p2_ship_count = 0;
static int p1_hit_ships = 0;
static int p2_hit_ships = 0;
static int p1_turn_counter = 0;
static int p2_turn_counter = 0;
static int p1_prev_turn = 0;
static int p2_prev_turn = 0;
static int p1_prev_hits = 0;
static int p2_prev_hits = 0;
// forward declarations
static void poll_switches ( void );
static void poll_potentiometers ( void );
static void poll_buttons (void);
// static void store_message ( const char *p_message );
static void display_message (char message[], int size);
static void state_start(void);
static void state_p1_place(void);
static void state_p2_place(void);
static void state_p1_turn(void);
static void state_p2_turn(void);
static void state_result(void);
typedef void fn_state(void);
// different game states 
static fn_state *_pfn_states[] =
{
	[STATE_START]    = state_start,
	[STATE_P1_PLACE] = state_p1_place,
	[STATE_P2_PLACE] = state_p2_place,
	[STATE_P1_TURN]  = state_p1_turn,
	[STATE_P2_TURN]  = state_p2_turn,
	[STATE_RESULT]   = state_result,
};
// device state for all gpio 
struct
{
	unsigned short sw;     // the switches (16 switches -> 16 bits -> short)
	unsigned short ld;     // the led's (16 leds -> 16 bits -> short)
	bool pc10;             // true IF PC10 is down ELSE false
	bool pc11;             // true IF PC11 is down ELSE false
	bool pc11_pressed;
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
// various messages used in the program
char startingMessage[] = {SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,
		CHAR_B,CHAR_A,CHAR_T,CHAR_T,CHAR_L,CHAR_E,CHAR_S,CHAR_H,CHAR_I,CHAR_P,
		SPACE,SPACE,SPACE,SPACE,SPACE,SPACE,SPACE};
char playerOneMessage[] = {
    SPACE, SPACE, SPACE, SPACE, SPACE,
    SPACE, SPACE, 

    CHAR_P, CHAR_L, CHAR_A, CHAR_Y, CHAR_E, CHAR_R,
    SPACE, SPACE,
    CHAR_O, CHAR_N, CHAR_E,

    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE
};
char playerTwoMessage[] = {
    SPACE, SPACE, SPACE, SPACE, SPACE,
    SPACE, SPACE,

    CHAR_P, CHAR_L, CHAR_A, CHAR_Y, CHAR_E, CHAR_R,
    SPACE, SPACE,
    CHAR_T, CHAR_W, CHAR_O,

    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE
};
char hitMessage[] = {
	 SPACE, SPACE, SPACE, SPACE, SPACE,
    SPACE, SPACE,

    CHAR_H, CHAR_I, CHAR_T, 

    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE
};
char missMessage[] = {
	 SPACE, SPACE, SPACE, SPACE, SPACE,
    SPACE, SPACE,

    CHAR_M, CHAR_I, CHAR_S, CHAR_S, 

    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE
};
char p1WinMessage[] = {
    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE,

    CHAR_P, CHAR_L, CHAR_A, CHAR_Y, CHAR_E, CHAR_R,
    SPACE,
    CHAR_O, CHAR_N, CHAR_E,
    SPACE,
    CHAR_W, CHAR_I, CHAR_N, CHAR_S,

    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE
};
char p2WinMessage[] = {
    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE,

    CHAR_P, CHAR_L, CHAR_A, CHAR_Y, CHAR_E, CHAR_R,
    SPACE,
    CHAR_T, CHAR_W, CHAR_O,
    SPACE,
    CHAR_W, CHAR_I, CHAR_N, CHAR_S,

    SPACE, SPACE, SPACE, SPACE, SPACE, SPACE, SPACE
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

// function to display whatever message by cycling through the seven segment and putting the chars in 
void display_message (char message[], int size){
	for(int i = 0; i< size -7; i++){
    	for(int j = 0; j < 8; j++){
        	Seven_Segment_Digit(7-j, message[j+i], 0);
      	}
    	HAL_Delay(250);
    }

}

// function to go through all of the inputs 
extern void input_poll ( void )
{


	// poll the potentiometers & buttons
	poll_potentiometers();
	poll_buttons();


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


	// done 
	return;
}

static void poll_buttons(void)
{
    static bool previous_pc11 = false; 
    static bool last_raw = false;
    static int last_change = 0; // time since last change 

    bool raw_pc11 = !((GPIOC->IDR >> 11) & 0x1); // checks the 11th bit on the gpioc and uses and mask to only see that bit 

    device_state.pc10 = !((GPIOC->IDR >> 10) & 0x1); //similar as above

    // detect a change in the physical button
    if (raw_pc11 != last_raw)
    {
        last_change = HAL_GetTick();
        last_raw = raw_pc11;
    }

    // debounce the button for 20 ms
    if (HAL_GetTick() - last_change >= 20)
    {
        device_state.pc11 = raw_pc11;
    }

    // detect a new button press
    device_state.pc11_pressed =  device_state.pc11 && !previous_pc11;

    previous_pc11 = device_state.pc11;

	//done 
	return; 
}

extern void timer_step ( void )
{
	// increment the time
	device_state.time++;

	// done
	return;
}
// function to draw the board on the seven seg 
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

		// set the middle segment based on the horizontal[1] map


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
		// set the bottom segment based on the horizontal[2] map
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

		// set the top left segment based on the vertical[0] map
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

		// set the top right segment based on the vertical[0] map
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
		// set the bottom left segment based on the vertical[1] map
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
		// set the bottom right segment based on the vertical[1] map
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

// function to update the score through the LEDs on the board based on the hit ships var 
extern void score_update(void){

	int score_one = p1_hit_ships; //sets it equal to one so we can manipulate it to convert to binary
	if (p1_hit_ships > p1_prev_hits){
		p1_prev_hits = p1_hit_ships; // brings prev hits eq to p1
		
		GPIOD->ODR &= ~(0b111<<2); // and mask to reset the leds if there is a change in score

		if (score_one / 4 == 1){
			GPIOD->ODR |= (1 << 4); // if includes a bit in the four position, lights up the ld4 on the board
			score_one -= 4;
		}
		if (score_one / 2 == 1 ){ //same as above but for 2's position 
			GPIOD->ODR |= (1<<3);
			score_one -= 2;
		}
		if (score_one == 1){
			GPIOD->ODR |= (1<<2);
		}
	}
	int score_two = p2_hit_ships;
		if (p2_hit_ships > p2_prev_hits){
			p2_prev_hits = p2_hit_ships;
			GPIOD->ODR &= ~(0b111 << 13);

			if (score_two / 4 == 1){
				GPIOD->ODR |= (1 << 15);
				score_two -= 4;
			}
			if (score_two / 2 == 1 ){
				GPIOD->ODR |= (1<<14);
				score_two -= 2;
			}
			if (score_two == 1){
				GPIOD->ODR |= (1<<13);
			}
		}


	//done
	return;

}

//fundamental game logic for the program that changes the state of the program 
extern void game_logic ( void )
{

	// static data
	static int state = STATE_START;

	// update state
	_pfn_states[state]();

	// state transition
	switch (state)
	{
		//start of the game	
		case STATE_START:
			//transistion
			state = STATE_P1_PLACE;
			display_message(playerOneMessage, sizeof(playerOneMessage)/sizeof(playerOneMessage[0])); 
			break;

		// player 1 places boats
		case STATE_P1_PLACE:

			// transition
			if ( p1_ship_count == SHIP_QUANTITY ){
				state = STATE_P2_PLACE;
				display_message(playerTwoMessage, sizeof(playerTwoMessage)/sizeof(playerTwoMessage[0]));}
			break;

		// player 2 places boats
		case STATE_P2_PLACE:

			// transition
			if (p2_ship_count == SHIP_QUANTITY){
				state = STATE_P1_TURN;
				display_message(playerOneMessage, sizeof(playerOneMessage)/sizeof(playerOneMessage[0]));}
			break;

		// player 1 takes a shot
		case STATE_P1_TURN:

			// transition
			if (p1_hit_ships == SHIP_SEGMENTS ) // if player one hits all ships it ends game
				state = STATE_RESULT;
			else if (p1_turn_counter > p1_prev_turn){ //here to check if player one takes a shot 
				p1_prev_turn = p1_turn_counter;
				display_message(playerTwoMessage, sizeof(playerTwoMessage)/sizeof(playerTwoMessage[0]));

				state = STATE_P2_TURN;
			}


			break;

		// player 2 takes a shot
		case STATE_P2_TURN:

			// transition 
			if (p2_hit_ships == SHIP_SEGMENTS )// if player two hits all ships it ends game 
				state = STATE_RESULT;
			else if (p2_turn_counter > p2_prev_turn){ //here to check if player two takes a shot 
				p2_prev_turn = p2_turn_counter;
				display_message(playerOneMessage, sizeof(playerOneMessage)/sizeof(playerOneMessage[0]));
				state = STATE_P1_TURN;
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

void state_start ( void )
{

	// Display battle ship start of game 
	int size = (sizeof(startingMessage)/sizeof(startingMessage[0]));
	display_message(startingMessage, size);



	// done
	return;
}

void state_p1_place ( void )
{

	// bool to check if the button has been pressed
	bool place = device_state.pc11_pressed;

	// actual map to directly access the map and a display map so you can move the cursor without effecting the main map
	map *actualMap = &players[PLAYER_A].maps[SHIP];
	map dispMap = *actualMap;
	
	bool verticalBool = (device_state._pa[2] >= 128); //  when 3rd pot is above 50 percent it will be vertical
	
	if(p1_ship_count == SHIP_QUANTITY){ // here to check if game is over 
		return;
	}

	// if count is below 3 the boats are one length 
	if(p1_ship_count < 3){
		if (verticalBool != 1){ // check if horizontal
			int x = device_state._pa[0] * 8 / 256; // splitting the pot into 8 segments so it can move across the x axis' seven seg when horz
			int y = device_state._pa[1] * 3 / 256; // splitting the pot into 3 seg so you can move through the horizontal 

			if (place == 1 && dispMap.horizontal[y][x] != HIT){ // if the button is pressed and there is nothing on the main map ship is placed
				dispMap.horizontal[y][x] = HIT; //display on disp and actual
				actualMap->horizontal[y][x] = HIT;
				p1_ship_count++; //increment count 
			}

			else{
				dispMap.horizontal[y][x] = CURSOR; // display cursor when moving around 
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256; // splits pot into 16 seg 
			int y = device_state._pa[1] * 2 / 256; // splits pot into 2 seg

			if (place==1 && dispMap.vertical[y][x] != HIT){  // if pressed and nothing on main map a ship is placed
				dispMap.vertical[y][x] = HIT;
				actualMap->vertical[y][x] = HIT;
				p1_ship_count++; // increment count
			}
			else{
				dispMap.vertical[y][x] = CURSOR; // display cursor when moving 
			}
		}
	}
	else{
		if (verticalBool != 1){
			// horizontal code
			int x = device_state._pa[0] * 7 / 256; // splits pot into seven because they are 2 long
			int y = device_state._pa[1] * 3 / 256; // splits pot into 3 

			if (place == 1 && dispMap.horizontal[y][x] != HIT && dispMap.horizontal[y][x+1] != HIT){ //if the location and the one adjecent then you are clear to place
				// display on both segments on display and actual map 
				dispMap.horizontal[y][x] = HIT;
				actualMap->horizontal[y][x] = HIT;
				dispMap.horizontal[y][x+1] = HIT;
				actualMap->horizontal[y][x+1]= HIT;
				p1_ship_count++; //increment count
			}

			else{
				dispMap.horizontal[y][x] = CURSOR; // place cursor when moving 
				dispMap.horizontal[y][x+1] = CURSOR;
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256; // 16 different segments for pot 
			int y = 0; // set to zero b/c they are two tall

			if (place==1 && dispMap.vertical[y][x] != HIT && dispMap.vertical[y+1][x] != HIT){ // checking if both vertical's are open to place
				dispMap.vertical[y][x] = HIT; // change display and actual map 
				actualMap->vertical[y][x] = HIT; 
				dispMap.vertical[y+1][x] = HIT;
				actualMap->vertical[y+1][x] = HIT;
				p1_ship_count++; // increment count

			}
			else{
				dispMap.vertical[y][x] = CURSOR; // cursor when moving 
				dispMap.vertical[y+1][x] = CURSOR;
			}
		}
	}
	
	draw_board(dispMap); // display the display board on the seven seg 

	// done
	return;
}

void state_p2_place ( void )
{
	// bool to place with button
	bool place = device_state.pc11_pressed;

	// actual and display map so you can have a cursor variable without messing map up 
	map *actualMap = &players[PLAYER_B].maps[SHIP];
	map dispMap = *actualMap;

	bool verticalBool = (device_state._pa[2] >= 128); //  if above half way they will be vertical
	if(p2_ship_count == SHIP_QUANTITY){ // if count is equivalent to max it ends game 
		return;
	}


	if(p2_ship_count < 3){ // less than 3 ships the ships are one segment long
		if (verticalBool != 1){
			// horizontal code
			int x = device_state._pa[0] * 8 / 256; // splits pot into 8 seg
			int y = device_state._pa[1] * 3 / 256; // splits pot into 3 seg

			if (place == 1 && dispMap.horizontal[y][x] != HIT){ //check if button is pressed and cords are open 
				dispMap.horizontal[y][x] = HIT;
				actualMap->horizontal[y][x] = HIT;
				p2_ship_count++; //increment count
			}

			else{
				dispMap.horizontal[y][x] = CURSOR; // cursor when moving 
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256; // splits pot into 16 seg
			int y = device_state._pa[1] * 2 / 256; // splits pot into 2 seg

			if (place==1 && dispMap.vertical[y][x] != HIT){ // check if button is pressed and cords are still 
				dispMap.vertical[y][x] = HIT;
				actualMap->vertical[y][x] = HIT;
				p2_ship_count++; // increment count 
			}
			else{
				dispMap.vertical[y][x] = CURSOR; //cursor whem moving 
			}
		}
	}
	else{
		if (verticalBool != 1){
			// horizontal code
			int x = device_state._pa[0] * 7 / 256; // seven because they are 2 long
			int y = device_state._pa[1] * 3 / 256; // splits pot into 3 seg

			if (place == 1 && dispMap.horizontal[y][x] != HIT && dispMap.horizontal[y][x+1] != HIT){ // check if btn is pressed and open for both cords
				dispMap.horizontal[y][x] = HIT; // updates maps 
				actualMap->horizontal[y][x] = HIT;
				dispMap.horizontal[y][x+1] = HIT;
				actualMap->horizontal[y][x+1]= HIT;
				p2_ship_count++; //increment count
			}

			else{
				dispMap.horizontal[y][x] = CURSOR; // cursor when moving 
				dispMap.horizontal[y][x+1] = CURSOR;
			}
		}
		else{
			// vertical placement
			int x = device_state._pa[0] * 16 / 256; // 16 diff segments for pot 
			int y = 0; // set to zero b/c they are two tall

			if (place==1 && dispMap.vertical[y][x] != HIT && dispMap.vertical[y+1][x] != HIT){ // check btn and open for both cords
				dispMap.vertical[y][x] = HIT; // updates both maps 
				actualMap->vertical[y][x] = HIT;
				dispMap.vertical[y+1][x] = HIT;
				actualMap->vertical[y+1][x] = HIT;
				p2_ship_count++; // increments count 

			}
			else{
				dispMap.vertical[y][x] = CURSOR; // cursor when moving
				dispMap.vertical[y+1][x] = CURSOR;
			}
		}
		
	}
	// displays board on seven segment
	draw_board(dispMap);


	// done
	return;
}

void state_p1_turn ( void ) // player one shoots ships
{
	bool shoot = device_state.pc11_pressed; //setting shoot button to btn11
	// shot map and opposing ship so you can shoot the opposing ships
	map *shotMap = &players[PLAYER_A].maps[SHOT]; 
	map *oppShip = &players[PLAYER_B].maps[SHIP]; 
	// display map eq to the shot map 
	map dispMap = *shotMap;

	bool verticalBool = (device_state._pa[2] >= 128); // changes cursor to horz to vert

	if (verticalBool != 1){
		// horizontal code 
		int x = device_state._pa[0] * 8 / 256; //splits pot to 8 seg
		int y = device_state._pa[1] * 3 / 256; // splits pot to 3 seg

		if (shotMap->horizontal[y][x] == STILL) // if open 
		{
			if (shoot) // shoot btn 
			{
				if (oppShip->horizontal[y][x] == HIT) // checking if there is a boat
				{
					shotMap->horizontal[y][x] = HIT; // display map 
					dispMap = *shotMap; // changes so you can see after your turn before it goes to the next person 
					draw_board(dispMap); // ^
					play_hit(); // play hit sound
					HAL_Delay(2000); // delay so you can see the map 
					p1_hit_ships++; // increment count 
					display_message(hitMessage, sizeof(hitMessage)/sizeof(hitMessage[0])); // display hit 
				}
				else if (oppShip->horizontal[y][x] == STILL) // same as above but for misses
				{
					shotMap->horizontal[y][x] = MISS;
					dispMap = *shotMap;
					draw_board(dispMap);
					play_miss();
					HAL_Delay(2000);
					display_message(missMessage, sizeof(missMessage)/sizeof(missMessage[0]));
				}

				// Only increment if a valid shot was registered
				if (shotMap->horizontal[y][x] != STILL)
				{
					p1_turn_counter++;
				}

				dispMap = *shotMap; // update disp map 
			}
			else // if shoot was not hit 
			{
				dispMap.horizontal[y][x] = CURSOR; // cursor
			}
		}
		else{
			dispMap.horizontal[y][x] = CURSOR; // added b/c the cursor was originally meant to not appear when moving over hit, but was hard to find when a bunch of boats were hit
		}
	}
	else{
		// vertical 
		int x = device_state._pa[0] * 16 / 256; // splits pot to 16
		int y = device_state._pa[1] * 2 / 256; // splits pot to 2 
		if (shotMap->vertical[y][x] == STILL) //open cord
		{
			if (shoot) // shoot button 
			{
				if (oppShip->vertical[y][x] == HIT) // if your shot is succesful triggers hit code which is described above
				{
					shotMap->vertical[y][x] = HIT;
					p1_hit_ships++;
					dispMap = *shotMap;
					draw_board(dispMap);
					play_hit();
					HAL_Delay(2000);
					display_message(hitMessage, sizeof(hitMessage)/sizeof(hitMessage[0]));
				}
				else if (oppShip->vertical[y][x] == STILL) // if your shot misses triggers miss code
				{
					shotMap->vertical[y][x] = MISS;
					dispMap = *shotMap;
					draw_board(dispMap);
					play_miss();
					HAL_Delay(2000);
					display_message(missMessage, sizeof(missMessage)/sizeof(missMessage[0]));
				}

				// only increment if a valid shot was registered
				if (shotMap->vertical[y][x] != STILL)
				{
					p1_turn_counter++;
				}

				dispMap = *shotMap; // update disp map 
			}
			else
			{
				dispMap.vertical[y][x] = CURSOR; // cursor when moving 
			}
		}
		else{
			dispMap.horizontal[y][x] = CURSOR; // cursor when moving 
		}
	}
	//display map
	draw_board(dispMap);



	// done
	return;
}

void state_p2_turn ( void )
{ // second player turn 

	bool shoot = device_state.pc11_pressed; //setting shoot button to btn11
	// init shot map and opposing ship map to compare 
	map *shotMap = &players[PLAYER_B].maps[SHOT];
	map *oppShip = &players[PLAYER_A].maps[SHIP];
	// display map for cursor
	map dispMap = *shotMap;

	bool verticalBool = (device_state._pa[2] >= 128); // for changing from horz to vert
	if (verticalBool != 1){ // horizontal
		int x = device_state._pa[0] * 8 / 256; // splits to 8
		int y = device_state._pa[1] * 3 / 256; // splits to 3 

		if (shotMap->horizontal[y][x] == STILL) // if open 
		{
			if (shoot) // if shot 
			{
				if (oppShip->horizontal[y][x] == HIT) // hit code
				{
					shotMap->horizontal[y][x] = HIT;
					p2_hit_ships++;
					dispMap = *shotMap;
					draw_board(dispMap);
					play_hit();
					HAL_Delay(2000);
					display_message(hitMessage, sizeof(hitMessage)/sizeof(hitMessage[0]));
				}
				else if (oppShip->horizontal[y][x] == STILL) // miss code
				{
					shotMap->horizontal[y][x] = MISS;
					dispMap = *shotMap;
					draw_board(dispMap);
					play_miss();
					HAL_Delay(2000);
					display_message(missMessage, sizeof(missMessage)/sizeof(missMessage[0]));
				}

				// Only increment if a valid shot was registered
				if (shotMap->horizontal[y][x] != STILL)
				{
					p2_turn_counter++;
				}

				dispMap = *shotMap;
			}
			else
			{
				dispMap.horizontal[y][x] = CURSOR; // update cursor location on map 
			}
		}
		else
			{
				dispMap.horizontal[y][x] = CURSOR;
			}
	}
	else{// vertical
		int x = device_state._pa[0] * 16 / 256; // 16 different segments on pot 
		int y = device_state._pa[1] * 2 / 256; // 2 different segments 
		if (shotMap->vertical[y][x] == STILL) // if shot map was open 
		{
			if (shoot) // shoot detected
			{
				if (oppShip->vertical[y][x] == HIT) // hit code
				{
					shotMap->vertical[y][x] = HIT;
					dispMap = *shotMap;
					draw_board(dispMap);
					play_hit();
					HAL_Delay(2000);
					p2_hit_ships++;
					display_message(hitMessage, sizeof(hitMessage)/sizeof(hitMessage[0]));
				}
				else if (oppShip->vertical[y][x] == STILL) // miss code
				{
					shotMap->vertical[y][x] = MISS;
					dispMap = *shotMap;
					draw_board(dispMap);
					play_miss();
					HAL_Delay(2000);
					display_message(missMessage, sizeof(missMessage)/sizeof(missMessage[0]));
				}

				// Only increment if a valid shot was registered
				if (shotMap->vertical[y][x] != STILL)
				{
					p2_turn_counter++;
				}

				dispMap = *shotMap; 
			}
			else
			{
				dispMap.vertical[y][x] = CURSOR; // display cursor 
			}
		}
		else
			{
				dispMap.horizontal[y][x] = CURSOR;
			}
	}
	// display map 
	draw_board(dispMap);


	// done
	return;
}

void state_result ( void )
{

	// display Winner player and play song for player 2 and else is for player 1 
	if(p2_hit_ships > p1_hit_ships){
		play_victory();
		display_message(p2WinMessage, sizeof(p2WinMessage)/sizeof(p2WinMessage[0]));
	}
	else{
		play_victory();
		display_message(p1WinMessage, sizeof(p1WinMessage)/sizeof(p1WinMessage[0]));
	}

	// done
	return;
}
