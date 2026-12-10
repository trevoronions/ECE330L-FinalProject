
// headers
#include "main.h"
#include "seg7.h"
#ifndef BATTLESHIP_H
#define BATTLESHIP_H
// decleration of extern func
void input_poll(void);
void game_logic(void);
void score_update(void);
void test(void);

// Sound and score functions
void play_hit(void);
void play_miss(void);
void play_victory(void);
void stop_sound(void);
void update_score(unsigned p1, unsigned p2);
#endif
// enumeration definitions
enum player_e
{
	PLAYER_A,        // <- 0
	PLAYER_B,        // <- 1
	PLAYER_QUANTITY, // <- 2
};

///
enum map_segment_e
{
	STILL,  // <- 0
	MISS,   // < 1
	HIT,    // < 2
	CURSOR, // < 3
};

enum map_type_e
{
	SHIP, // 0
	SHOT, // 1
	MAP_TYPE_QUANTITY, // 2
};

enum game_state_e
{
	STATE_START, // 0
	STATE_P1_PLACE, // 1
	STATE_P2_PLACE,
	STATE_P1_TURN,
	STATE_P2_TURN,
	STATE_RESULT,
};

enum seg7_segments_e
{
	SEG7_TOP          = (1 << 0),
	SEG7_TOP_RIGHT    = (1 << 1),
	SEG7_BOTTOM_RIGHT = (1 << 2),
	SEG7_BOTTOM       = (1 << 3),
	SEG7_BOTTOM_LEFT  = (1 << 4),
	SEG7_TOP_LEFT     = (1 << 5),
	SEG7_MIDDLE       = (1 << 6),
	SEG7_DOT          = (1 << 7),
};

// structure definitions
typedef struct
{
	unsigned char horizontal[3][8];
	unsigned char vertical[2][16];
} map;

typedef struct
{
	int boats;
	map maps[MAP_TYPE_QUANTITY];
} player;

typedef void (fn_state) ( void );
extern void draw_board(map _map);