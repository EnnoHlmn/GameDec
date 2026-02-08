#include <LedControl.h>
#include <TM1637.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH1106.h>
#include <Fonts/FreeSans9pt7b.h>
#include <avr/pgmspace.h>
#include "pitches.h"
#include "U8glib.h"

int CLK_TM1637 = 4;
int DIO_TM1637 = 5;
TM1637 tm(CLK_TM1637, DIO_TM1637);

///////////
// Music //
///////////
// notes in the melody:
int melody[] = {

  NOTE_C4, NOTE_G3, NOTE_G3, NOTE_A3, NOTE_G3, 0, NOTE_B3, NOTE_C4
};

// note durations: 4 = quarter note, 8 = eighth note, etc.:
int noteDurations[] = {

  4, 8, 8, 4, 4, 4, 4, 4
};

////////////////
// Snake Game //
////////////////

// there are defined all the pins
struct Pin {
  static const short joystickX = A2;   // joystick X axis pin
  static const short joystickY = A3;   // joystick Y axis pin
  static const short joystickVCC = 15; // virtual VCC for the joystick (Analog 1) (to make the joystick connectable right next to the arduino nano)
  static const short joystickGND = 14; // virtual GND for the joystick (Analog 0) (to make the joystick connectable right next to the arduino nano)

  static const short potentiometer = A1; // potentiometer for snake speed control

  static const short CLK = 10;   // clock for LED matrix
  static const short CS  = 8;  // chip-select for LED matrix
  static const short DIN = 9; // data-in for LED matrix
};

// LED matrix brightness: between 0(darkest) and 15(brightest)
const short intensity = 0;

// lower = faster message scrolling
const short messageSpeed = 8;

// initial snake length (1...63, recommended 3)
const short initialSnakeLength = 3;

int snakeLength = initialSnakeLength;

/////////////////
// Flappy Bird //
/////////////////

#define PIN_BUTTON  3
#define PIN_CS     8
#define PIN_CLK    10
#define PIN_DIN    9
#define ADDR 0

#define GAME_STATE_RUNNING 1
#define GAME_STATE_END     2

#define FIELD_WIDTH  8
#define FIELD_HEIGHT 8
#define FIELD_SIZE   FIELD_HEIGHT*FIELD_WIDTH
#define BIRD_SPEED   300  // delay in ms

const byte endScreen[] = {B10000001, B01000010, B00100100, B00011000, B00011000, B00100100, B01000010, B10000001};
const byte obstacleTypes[] = {B11000011, B10001111, B11000111, B11100011, B10011111, B11001111, B11100111, B11110011};

LedControl ledMatrix = LedControl(PIN_DIN, PIN_CLK, PIN_CS, 1);
bool buttonState;
byte birdPos, obstacles[8], gameState, nextObstacle;
unsigned long currentMillis, lastBirdAction, lastLevelAction;
int levelSpeed, gameScore;

/////////////////////
// Crane Simulator //
/////////////////////

const int VRx = A2;
const int VRy = A3;
const int SW = 3;
int xPosition = 0;
int yPosition = 0;
int SW_state = 0;

// 'cr0', 7x6px
const unsigned char cr0 [] PROGMEM = {0x38, 0x38, 0x44, 0x82, 0x82, 0xc6};
// 'cr1', 7x6px
const unsigned char cr1 [] PROGMEM = {0x38, 0x38, 0x44, 0x44, 0x44, 0x6c};
// 'box', 7x7px
const unsigned char box [] PROGMEM = {0xfe, 0x82, 0xaa, 0x92, 0xaa, 0x82, 0xfe};
// 'jerab', 15x10px
const unsigned char jerab [] PROGMEM = {0x40, 0x04, 0xff, 0xfe, 0x40, 0x04, 0xf8, 0x3e, 0xff, 0xfe, 0xff, 0xfe, 0xff, 0xfe, 0xff, 0xfe, 0xff, 0xfe, 0xf9, 0x3e};
// 'pas1', 29x4px
const unsigned char pas1 [] PROGMEM = {
  0x5b, 0x6d, 0xb6, 0xd8, 0xe0, 0x18, 0x0c, 0x00, 0xe0, 0x18, 0x0c, 0x00, 0x5b, 0x6d, 0xb6, 0xd8
};
// 'pas2', 29x4px
const unsigned char pas2 [] PROGMEM = {
  0x6d, 0xb6, 0xdb, 0x68, 0xe0, 0x18, 0x0c, 0x00, 0xe0, 0x18, 0x0c, 0x00, 0x6e, 0xdb, 0x6d, 0xb0
};

byte pas = 0;
byte vrychlost = 1;
byte hrychlost = 2;
byte x = 63; // 7 default
byte y = 25;
byte xbox = 20;
byte ybox = 56;
bool crane = false;
bool hold = false;
int i;
bool flipflop = false;
int v = 0;
long lastDebounceTime = 0;
long debounceDelay = 200;

////////////////////////
// DeathStar vs XWing //
////////////////////////

const int c = 261;
const int d = 294;
const int e = 329;
const int f = 349;
const int g = 391;
const int gS = 415;
const int a = 440;
const int aS = 455;
const int b = 466;
const int cH = 523;
const int cSH = 554;
const int dH = 587;
const int dSH = 622;
const int eH = 659;
const int fH = 698;
const int fSH = 740;
const int gH = 784;
const int gSH = 830;
const int aH = 880;

const unsigned char PROGMEM dioda16 [] = {

  0x00, 0x00, 0x00, 0x00, 0x1C, 0x00, 0x3F, 0xF0, 0x3C, 0x00, 0x3C, 0x00, 0xFF, 0x00, 0x7F, 0xFF,
  0x7F, 0xFF, 0xFF, 0x00, 0x3C, 0x00, 0x3C, 0x00, 0x1F, 0xF0, 0x1C, 0x00, 0x00, 0x00, 0x00, 0x00

};

const unsigned char PROGMEM storm [] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x7F, 0xFE, 0x00, 0x00, 0x00, 0x07, 0x80, 0x01, 0xE0, 0x00, 0x00, 0x0C,
  0x00, 0x00, 0x20, 0x00, 0x00, 0x18, 0x00, 0x00, 0x18, 0x00, 0x00, 0x30, 0x00, 0x00, 0x04, 0x00,
  0x00, 0x20, 0x00, 0x00, 0x04, 0x00, 0x00, 0x20, 0x00, 0x00, 0x04, 0x00, 0x00, 0x60, 0x00, 0x00,
  0x02, 0x00, 0x00, 0x40, 0x00, 0x00, 0x02, 0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00, 0x40,
  0x00, 0x00, 0x01, 0x00, 0x00, 0x40, 0x00, 0x00, 0x01, 0x00, 0x00, 0x7F, 0xE0, 0x00, 0x01, 0x00,
  0x00, 0x7F, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x7F, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0xD7, 0xFF, 0xFF,
  0xE1, 0x00, 0x01, 0xBF, 0xFC, 0x1F, 0xFA, 0x80, 0x01, 0xBF, 0xF1, 0xCF, 0xFA, 0x80, 0x01, 0x3F,
  0xC2, 0x37, 0xF7, 0x80, 0x01, 0xEF, 0x9C, 0x01, 0xE7, 0xC0, 0x01, 0xE0, 0x70, 0x06, 0x06, 0x80,
  0x01, 0xE0, 0xC0, 0x03, 0x06, 0x80, 0x01, 0xFF, 0x80, 0x01, 0xFF, 0x80, 0x01, 0xF8, 0x00, 0x00,
  0x1D, 0xC0, 0x03, 0x70, 0x00, 0x80, 0x0C, 0x60, 0x05, 0xB0, 0x07, 0xF0, 0x08, 0x90, 0x09, 0x10,
  0x1F, 0xF8, 0x09, 0xD0, 0x0B, 0x90, 0x1F, 0x7C, 0x03, 0xF0, 0x0F, 0xC0, 0xFC, 0x0F, 0x07, 0x90,
  0x0D, 0x43, 0xC0, 0x03, 0x07, 0x90, 0x05, 0x64, 0x00, 0x00, 0xCF, 0x10, 0x07, 0xFC, 0x00, 0x00,
  0x26, 0x10, 0x01, 0x80, 0x00, 0x00, 0x10, 0x20, 0x01, 0x00, 0x00, 0x00, 0x0E, 0x40, 0x01, 0x80,
  0x07, 0xF0, 0x01, 0x80, 0x00, 0x80, 0x07, 0xC8, 0x00, 0x80, 0x00, 0x80, 0x0B, 0xE8, 0x00, 0x80,
  0x00, 0x87, 0x97, 0xE9, 0xE0, 0x80, 0x00, 0x87, 0xDF, 0xEF, 0xA0, 0x80, 0x00, 0x4B, 0xFF, 0xFF,
  0xA0, 0x80, 0x00, 0x6B, 0xDF, 0xFB, 0xA3, 0x00, 0x00, 0x24, 0x97, 0xE8, 0x24, 0x00, 0x00, 0x1E,
  0x1F, 0xC0, 0x2C, 0x00, 0x00, 0x07, 0xF8, 0x1F, 0xF0, 0x00, 0x00, 0x00, 0x0F, 0xF8, 0x00, 0x00
};

/////////////////
// Pong 2Player //
/////////////////

//Define Pins
#define BEEPER 2
#define CONTROL_A A0
#define CONTROL_B A1

//Define Visuals
#define FONT_SIZE 2
#define SCREEN_WIDTH 127  //real size minus 1, because coordinate system starts with 0
#define SCREEN_HEIGHT 63  //real size minus 1, because coordinate system starts with 0
#define PADDLE_WIDTH 4
#define PADDLE_HEIGHT 15
#define PADDLE_PADDING 10
#define BALL_SIZE 3
#define SCORE_PADDING 10

#define EFFECT_SPEED 0.5
#define MIN_Y_SPEED 0.5
#define MAX_Y_SPEED 2

int paddleLocationA = 0;
int paddleLocationB = 0;

float ballX = SCREEN_WIDTH / 2;
float ballY = SCREEN_HEIGHT / 2;
float ballSpeedX = 2;
float ballSpeedY = 1;

int lastPaddleLocationA = 0;
int lastPaddleLocationB = 0;

int scoreA = 0;
int scoreB = 0;
/////////////////////////
// Sokoban_Puzzle_Game //
/////////////////////////
#define MAX_BOXES 6
#define RESET_BUTTON 3
#define END_GAME_LEVEL 10
#define JOY_ANALOG_X A2
#define JOY_ANALOG_Y A3

static const unsigned char PROGMEM box_bmp [] = { 0xFF, 0x81, 0xA5, 0x99, 0x99, 0xA5, 0x81, 0xFF, };
static const unsigned char PROGMEM wall_bmp [] = { 0xFF, 0x20, 0xFF, 0x04, 0xFF, 0x20, 0xFF, 0x04, };
static const unsigned char PROGMEM knight_bmp [] = { 0x7E, 0x81, 0xA5, 0x81, 0x5A, 0xFF, 0xBD, 0x24, };
static const unsigned char PROGMEM target_bmp [] = { 0x00, 0x5A, 0x00, 0x42, 0x42, 0x00, 0x5A, 0x00, };

unsigned char level [] = {
  0x00, 0x00, 0x00, 0x00, 0x3E, 0xE2, 0x8B, 0xA1, 0x85, 0xD1, 0x47, 0x7C, 0x00, 0x00, 0x00, 0x00
};

struct TRG {
  byte a; // active
  byte x; // x position
  byte y; // y position
};

struct BOX {
  byte a; // active
  byte x; // x position
  byte y; // y position
  char mx; // x box movement
  char my; // y box movement
};

struct LVL {
  byte px; // player starting position x
  byte py; // player starting position y
  byte l;  // level map to load
  BOX bxs [MAX_BOXES]; // array of boxes
  TRG tgs [MAX_BOXES]; // attay of targets
};

// game levels
static const LVL levels [] PROGMEM = {
  /* 0 */ { 6, 6, 0, { {1, 6, 2} }, { {1, 9, 3} } },
  /* 1 */ { 6, 6, 0, { {1, 6, 2}, {1, 6, 5} }, { {1, 9, 3}, {1, 8, 5} } },
  /* 2 */ { 6, 6, 0, { {1, 6, 2}, {1, 6, 5}, {1, 9, 5} }, { {1, 9, 3}, {1, 8, 5}, {1, 6, 4} } },
  /* 3 */ { 9, 5, 1, { {1, 5, 3} }, { {1, 6, 4} } },
  /* 4 */ { 9, 5, 1, { {1, 5, 3}, {1, 6, 5} }, { {1, 6, 4}, {1, 6, 5} } },
  /* 5 */ { 9, 5, 1, { {1, 5, 3}, {1, 6, 5}, {1, 8, 5} }, { {1, 6, 4}, {1, 6, 5}, {1, 5, 3} } },
  /* 6 */ { 8, 3, 2, { {1, 5, 3}, {1, 6, 5} }, { {1, 7, 6}, {1, 7, 4} } },
  /* 7 */ { 8, 3, 2, { {1, 5, 3}, {1, 6, 5}, {1, 7, 2} }, { {1, 7, 6}, {1, 7, 4}, {1, 5, 5} } },
  /* 8 */ { 9, 3, 3, { {1, 8, 3}, {1, 6, 2} }, { {1, 9, 5}, {1, 7, 5} } },
  /* 9 */ { 9, 3, 3, { {1, 8, 3}, {1, 6, 2}, {1, 9, 5} }, { {1, 7, 3}, {1, 7, 5}, {1, 8, 5} } },
};

static const unsigned char level_maps [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x3E, 0xE2, 0x8B, 0xA1, 0x85, 0xD1, 0x47, 0x7C, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x0F, 0xF9, 0x81, 0x89, 0xDB, 0x81, 0x91, 0x9F, 0xF0, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x7C, 0x46, 0xD3, 0x81, 0x89, 0xE3, 0x2A, 0x22, 0x3E, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xFC, 0x87, 0xB1, 0x85, 0xC1, 0x57, 0x44, 0x7C, 0x00, 0x00, 0x00, 0x00,
};

unsigned char x2;
unsigned char y2;
int i2;
int joy_x = 0;
int joy_y = 0;
int pl_x = 8;
int pl_y = 8;
int pm_x = 0;
int pm_y = 0;
BOX boxes [MAX_BOXES];
TRG targets [MAX_BOXES];
byte cur_level = 0;
int menu_pos = 0;
char menu_dir = 0;
byte menu_lev = 0;
bool in_menu = true;

///////////////////
// SpaceDefender //
///////////////////

int a2 = 40; //speed
long x1, x6, x3, x4, x5; // X-courdinates for the falling objects
int yy1 = -1, yy2 = -2, yy3 = -3, yy4 = -7, yy5 = -6 ; // Y-courdinates for falling objects
int i3 = 63;
int count = 0; // falling SPEED
int fullcount = 0; // counts to release CIRCLE AND TRIANGLE
int hit = 0; // score variable

const int buttonPin = 3; // PIN for the switch
int buttonState_SpaceDefender = 0;
int Potentiometer = A1;

///////////////
// TicTacToe //
///////////////

int Joystick_X = A2;
int Joystick_Y = A3;
int Pos_x;
int Pos_y;
int row;
int column;
int CurrentPlayer = 1;
int Enter = 3;

int r1c1 = 0;
int r1c2 = 0;
int r1c3 = 0;
int r2c1 = 0;
int r2c2 = 0;
int r2c3 = 0;
int r3c1 = 0;
int r3c2 = 0;
int r3c3 = 0;

int field_1;
int field_2;
int field_3;
int field_4;
int field_5;
int field_6;
int field_7;
int field_8;
int field_9;

int Global_Winner;

int Pull_Up_Time = 0;



//////////////////
// Display_Test //
//////////////////
#define NUMFLAKES 10
#define XPOS 0
#define YPOS 1
#define DELTAY 2

#define LOGO16_GLCD_HEIGHT 16
#define LOGO16_GLCD_WIDTH  16
static const unsigned char PROGMEM logo16_glcd_bmp[] =
{ B00000000, B11000000,
  B00000001, B11000000,
  B00000001, B11000000,
  B00000011, B11100000,
  B11110011, B11100000,
  B11111110, B11111000,
  B01111110, B11111111,
  B00110011, B10011111,
  B00011111, B11111100,
  B00001101, B01110000,
  B00011011, B10100000,
  B00111111, B11100000,
  B00111111, B11110000,
  B01111100, B11110000,
  B01110000, B01110000,
  B00000000, B00110000
};

/////////////
// Hole Io //
/////////////

int JoyStick_IO_X = A2;
int JoyStick_IO_Y = A3;
int Size_Progress;
unsigned long StartTime_Hole = 0;
unsigned long PlayTime_Hole = 0;
int Game = 0;
int Button_Hole = 3;

int Hole_X;
int Hole_Y;
int Pos_Hole_X;
int Pos_Hole_Y;
int Prev_Pos_Hole_X;
int Prev_Pos_Hole_Y;
int Radius_Hole = 5;
int Score_Hole = 0;

int Pos_Food_X_1;
int Pos_Food_Y_1;
int Food1_SizeX;
int Food1_SizeY;
bool Food1;

int Pos_Food_X_2;
int Pos_Food_Y_2;
int Food2_SizeX;
int Food2_SizeY;
bool Food2;

int Pos_Food_X_3;
int Pos_Food_Y_3;
int Food3_SizeX;
int Food3_SizeY;
bool Food3;

int Pos_Food_X_4;
int Pos_Food_Y_4;
int Food4_SizeX;
int Food4_SizeY;
bool Food4;

int Pos_Food_X_5;
int Pos_Food_Y_5;
int Food5_SizeX;
int Food5_SizeY;
bool Food5;

int Pos_Food_X_6;
int Pos_Food_Y_6;
int Food6_SizeX;
int Food6_SizeY;
bool Food6;

int Pos_Food_X_7;
int Pos_Food_Y_7;
int Food7_SizeX;
int Food7_SizeY;
bool Food7;

int Pos_Food_X_8;
int Pos_Food_Y_8;
int Food8_SizeX;
int Food8_SizeY;
bool Food8;

int Pos_Food_X_9;
int Pos_Food_Y_9;
int Food9_SizeX;
int Food9_SizeY;
bool Food9;

int Pos_Food_X_10;
int Pos_Food_Y_10;
int Food10_SizeX;
int Food10_SizeY;
bool Food10;

/////////////////
// Game Engine //
/////////////////

int TM_Score = 0;
int TM_Eins = 0;
int TM_Zehn = 0;
int TM_Hundert = 0;
int TM_Tausend = 0;

int CurrentGame;
/*
  Game 0 = Menü
  Game 1 = Snake
  Game 2 = Flappy Bird
  Game 3 = Crane Simulator
  Game 4 = Star Wars
  Game 5 = Pong 2 Player
  Game 6 = Sokoban Puzzle
  Game 7 = SpaceDefender
  Game 8 = Display Test
  Game 9 = TicTacToe
  Game 10 = Hole Io
*/

int upButton = 12;
int downButton = 11;
int selectButton = 3;
int menu = 1;

int reset1 = 12;
int reset2 = 11;
int reset_val = 0;
unsigned long previousMillis = 0;
const long interval = 5000;

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 64 // OLED display height, in pixels
#define OLED_RESET 4
Adafruit_SH1106 display(OLED_RESET);

int waiting1 = 0;
int waiting2 = 0;
int waiting3 = 0;
int waiting4 = 0;
int waiting5 = 0;
int waiting6 = 0;
int waiting7 = 0;
int waiting8 = 0;
int waiting9 = 0;
int waiting10 = 0;

U8GLIB_SSD1306_128X64 u8g(U8G_I2C_OPT_DEV_0 | U8G_I2C_OPT_NO_ACK | U8G_I2C_OPT_FAST); // Fast I2C / TWI

// 'Joystick', 128x64px
const unsigned char epd_bitmap_Joystick [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xff, 0xff, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xff, 0xff, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xff, 0xff, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x78, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x80, 0x00, 0xfc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0xc0, 0x01, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x01, 0xff, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xff, 0xc0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x01, 0xff, 0xff, 0xff, 0xc0, 0x01, 0xff, 0xff, 0xff, 0xc0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0xc0, 0x01, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x80, 0x00, 0xfc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x78, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// 'Button', 128x64px
const unsigned char epd_bitmap_Button [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0xfc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x83, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x8f, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xbf, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1e, 0xfe, 0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0xf8, 0x01, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f, 0xe0, 0x03, 0xfc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x07, 0xff, 0xff, 0xff, 0x80, 0x03, 0xff, 0xff, 0xff, 0xc0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x07, 0xff, 0xff, 0xff, 0x80, 0x03, 0xff, 0xff, 0xff, 0xc0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f, 0x80, 0x03, 0xfc, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x00, 0x01, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// 'Potentiometer', 128x64px
const unsigned char epd_bitmap_Potentiometer [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x0e, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x0e, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x0f, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x1f, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6c, 0x1b, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x01, 0xe0, 0x00, 0x00, 0x6c, 0x1b, 0x0d, 0x80, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xf0, 0x00, 0x00, 0x6e, 0x33, 0x0d, 0x80, 0x00, 0x00, 0x1f, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x07, 0xf8, 0x00, 0x00, 0xc6, 0x31, 0x99, 0x80, 0x00, 0x00, 0x3f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x07, 0xff, 0xff, 0xff, 0xc6, 0x71, 0x99, 0x87, 0xff, 0xff, 0xff, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x07, 0xff, 0xff, 0xff, 0x86, 0x61, 0x99, 0xcf, 0xff, 0xff, 0xff, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x07, 0xf8, 0x00, 0x00, 0x06, 0x61, 0xb0, 0xcc, 0x00, 0x00, 0x3f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xf0, 0x00, 0x00, 0x06, 0xc1, 0xb0, 0xd8, 0x00, 0x00, 0x1f, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x01, 0xe0, 0x00, 0x00, 0x06, 0xc0, 0xf0, 0xd8, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xc0, 0xf0, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x80, 0xe0, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x80, 0xe0, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0xe0, 0x60, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// 'Joystick + Button', 128x64px
const unsigned char epd_bitmap_Joystick___Button [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x01, 0xc7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x03, 0x83, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x03, 0x03, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x03, 0x03, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x03, 0x03, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x03, 0x83, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x01, 0xc7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xff, 0xe0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xc0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x06, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x1f, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x7f, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0xff, 0xff, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0d, 0xfc, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0xff, 0xff, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0xf0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0xff, 0xff, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0xc0, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xfc, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x01, 0xe0, 0x00, 0x0f, 0x00, 0x00, 0x00, 0x00, 0xf7, 0xf0, 0x07, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xf0, 0x00, 0x1f, 0x80, 0x00, 0x00, 0x01, 0xff, 0xc0, 0x0f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x07, 0xf8, 0x00, 0x3f, 0xc0, 0x00, 0x00, 0x03, 0xff, 0x00, 0x1f, 0xe0, 0x00, 0x00,
  0x3f, 0xff, 0xff, 0xf8, 0x00, 0x3f, 0xff, 0xff, 0xff, 0xff, 0xfc, 0x00, 0x1f, 0xff, 0xff, 0xfe,
  0x3f, 0xff, 0xff, 0xf8, 0x00, 0x3f, 0xff, 0xff, 0xff, 0xff, 0xfc, 0x00, 0x1f, 0xff, 0xff, 0xfe,
  0x00, 0x00, 0x07, 0xf8, 0x00, 0x3f, 0xc0, 0x00, 0x00, 0x03, 0xfc, 0x00, 0x1f, 0xe0, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xf0, 0x00, 0x1f, 0x80, 0x00, 0x00, 0x01, 0xf8, 0x00, 0x0f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x01, 0xe0, 0x00, 0x0f, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x00, 0x07, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// 'Potentiometer + Button', 128x64px
const unsigned char epd_bitmap_Potentiometer___Button [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xff, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xff, 0x80, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x38, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x40, 0x40, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x78, 0x00, 0x00,
  0x00, 0x00, 0x00, 0xe0, 0xe1, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1b, 0xf8, 0x00, 0x00,
  0x00, 0x00, 0x00, 0xe0, 0xe1, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0xe0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0xf0, 0xf1, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0xf1, 0xf3, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfe, 0x00, 0x00, 0x00,
  0x78, 0x00, 0x01, 0xf1, 0xb3, 0xe0, 0x00, 0x00, 0x78, 0x00, 0x00, 0x79, 0xf8, 0x1c, 0x00, 0x00,
  0xfc, 0x00, 0x01, 0xf3, 0xb3, 0xe0, 0x00, 0x00, 0xfc, 0x00, 0x00, 0xff, 0xe0, 0x3e, 0x00, 0x00,
  0xfe, 0x00, 0x03, 0xf3, 0xbb, 0x60, 0x00, 0x01, 0xfe, 0x00, 0x01, 0xff, 0x80, 0x7f, 0x00, 0x00,
  0xff, 0xff, 0xff, 0x37, 0xbb, 0x63, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff,
  0xff, 0xff, 0xfe, 0x37, 0x3b, 0x77, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xfe, 0x00, 0xff, 0xff, 0xff,
  0xfe, 0x00, 0x00, 0x37, 0x3e, 0x36, 0x00, 0x01, 0xfe, 0x00, 0x01, 0xfe, 0x00, 0x7f, 0x00, 0x00,
  0xfc, 0x00, 0x00, 0x36, 0x3e, 0x3e, 0x00, 0x00, 0xfc, 0x00, 0x00, 0xfc, 0x00, 0x3e, 0x00, 0x00,
  0x78, 0x00, 0x00, 0x3e, 0x1e, 0x3e, 0x00, 0x00, 0x78, 0x00, 0x00, 0x78, 0x00, 0x1c, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x3e, 0x1e, 0x3e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x1c, 0x1c, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x18, 0x1c, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xfe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x01, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

//////////
// Logo //
//////////

// 'Neues Projekt (5)', 128x64px
const unsigned char epd_bitmap_Neues_Projekt__5_ [] PROGMEM = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x10, 0x80, 0x00, 0x00, 0x00, 0x00, 0x60, 0xf0, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x10, 0x80, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x98, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x19, 0x8e, 0x39, 0xc4, 0xf1, 0xe0, 0xa1, 0xb8, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x09, 0x11, 0x21, 0x04, 0x99, 0x30, 0x21, 0x28, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x09, 0x13, 0x21, 0x84, 0x89, 0x10, 0x21, 0x48, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x0f, 0x10, 0x20, 0x64, 0x89, 0x10, 0x21, 0xc8, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x06, 0x10, 0x20, 0x24, 0x99, 0x10, 0x20, 0x98, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x06, 0x0e, 0x21, 0xc4, 0x71, 0x10, 0x24, 0x70, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x01, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00, 0x7f, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00, 0x7f, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x00, 0x07, 0xf1, 0xff, 0xc1, 0xfc, 0x60, 0x38, 0xfe, 0x1f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x00, 0x07, 0xf9, 0xff, 0xe3, 0xfe, 0x60, 0x19, 0xff, 0x3f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x3f, 0x80, 0x19, 0x8e, 0x73, 0x06, 0x60, 0x19, 0x83, 0x30, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x3f, 0xcf, 0xd9, 0x86, 0x32, 0x06, 0x60, 0x19, 0x03, 0x30, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x00, 0xcf, 0xd9, 0x86, 0x32, 0x7e, 0x60, 0x19, 0x3f, 0x30, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x00, 0xd8, 0x19, 0x86, 0x32, 0x7c, 0x60, 0x39, 0x3e, 0x30, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x01, 0xd8, 0x19, 0x86, 0x33, 0x00, 0x60, 0x71, 0x80, 0x30, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0xff, 0xcf, 0xf9, 0x86, 0x33, 0xf0, 0x7f, 0xf1, 0xf8, 0x3f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x01, 0xff, 0x87, 0xf1, 0x86, 0x31, 0xf0, 0x7f, 0xc0, 0xf8, 0x1f, 0xc0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x01, 0xe0, 0x00, 0xf8, 0x00, 0x00, 0x02, 0x10, 0x02, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x01, 0x20, 0x00, 0x80, 0x00, 0x00, 0x02, 0x10, 0x02, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x01, 0x22, 0x20, 0x81, 0xe3, 0xc7, 0x02, 0x10, 0xc2, 0x47, 0xb8, 0xe3, 0xcb, 0x00, 0x00,
  0x00, 0x01, 0x22, 0x20, 0xc1, 0x22, 0x4c, 0x83, 0x11, 0x22, 0x46, 0xc8, 0x22, 0x4c, 0x80, 0x00,
  0x00, 0x01, 0x31, 0x60, 0xc1, 0x22, 0x48, 0x83, 0x13, 0x22, 0x44, 0x48, 0x22, 0x48, 0x80, 0x00,
  0x00, 0x01, 0x11, 0x40, 0x81, 0x22, 0x48, 0x82, 0x13, 0x02, 0x44, 0x49, 0xa2, 0x48, 0x80, 0x00,
  0x00, 0x01, 0x11, 0xc0, 0x81, 0x22, 0x4c, 0x82, 0x13, 0x02, 0x64, 0x49, 0x22, 0x48, 0x80, 0x00,
  0x00, 0x01, 0xe0, 0x80, 0xf9, 0x22, 0x47, 0x82, 0x11, 0xe3, 0x24, 0x49, 0xf2, 0x48, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x01, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

int progress = 0;
bool InMainMenu;

void setup()
{
  display.clearDisplay();
  u8g.setFont(u8g_font_tpssb);
  u8g.setColorIndex(1);

  while (progress != 126) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Neues_Projekt__5_);
      u8g.drawFrame(2, 59, 126, 5);
      u8g.drawBox(2, 59, progress, 5);
    } while ( u8g.nextPage() );
    if (progress < 126) {
      progress++;
    }
  }

  Serial.begin(115200);
  tm.init();
  tm.set(5);
  display.begin(SH1106_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.clearDisplay();
  display.display();

  pinMode(buttonPin, INPUT);

  pinMode(RESET_BUTTON, INPUT_PULLUP); //SOKOBAN

  pinMode(3, INPUT_PULLUP);
  pinMode(12, INPUT_PULLUP);
  pinMode(11, INPUT_PULLUP);

  pinMode(VRx, INPUT);
  pinMode(VRy, INPUT);
  pinMode(2, INPUT_PULLUP);

  pinMode(upButton, INPUT_PULLUP);
  pinMode(downButton, INPUT_PULLUP);
  pinMode(selectButton, INPUT_PULLUP);

  pinMode(reset1, INPUT_PULLUP);
  pinMode(reset2, INPUT_PULLUP);
  reset_val = 0;

  pinMode(PIN_BUTTON, INPUT);

  pinMode(Enter, INPUT_PULLUP);

  pinMode(JoyStick_IO_X, INPUT);
  pinMode(JoyStick_IO_Y, INPUT);
  pinMode(Button_Hole, INPUT_PULLUP);
  Game = 0;
  Score_Hole = 0;

  ReturnToMenu();
}

int metx = 0;
int mety = 0;
int postoji = 0;
int nep = 8;
int smjer = 0;
int go = 0;
int rx = 95;
int ry = 0;
int rx2 = 95;
int ry2 = 0;
int rx3 = 95;
int ry3 = 0;
int bodovi = 0;

int brzina = 3; //speed of bullet
int bkugle = 1;
int najmanja = 600;
int najveca = 1200;
int promjer = 10;

int rx4 = 95;
int ry4 = 0;
int zivoti = 5;
int poc = 0;
int ispaljeno = 0;
int nivo = 1;
int centar = 95;
unsigned long pocetno = 0;
unsigned long odabrano = 0;
unsigned long trenutno = 0;
unsigned long nivovrije = 0;
int poz = 30;

//Sokoban//

void load_level(byte l)
{
  in_menu = false;
  // show level loading screen
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(26, 26);
  display.println(String("LEVEL " + String(l + 1)));
  display.display();

  // load level definition from program memory to ram
  LVL lvl;
  memcpy_P(&lvl, &levels[l], sizeof(LVL));

  // load level map from progmem to ram
  memcpy_P(&level, &level_maps[lvl.l * 16], 16);

  // set-up player
  pl_x = lvl.px * 8;
  pl_y = lvl.py * 8;
  pm_x = pm_y = 0;
  // set-up boxes & targets
  memcpy(boxes, lvl.bxs, MAX_BOXES * sizeof(BOX));
  memcpy(targets, lvl.tgs, MAX_BOXES * sizeof(TRG));

  // give player time to read what level is loading
  delay(1000);
}
//Sokoban//

void loop() {
  unsigned long Time_Hole = millis();

  if (CurrentGame == 0) {
    InMainMenu = 1;
  } else {
    InMainMenu = 0;
  }

  unsigned long currentMillis2 = millis();
  if (reset_val == 0) {
    if (!digitalRead(reset1) && !digitalRead(reset2)) {
      previousMillis = currentMillis2;
      Serial.print("Prev:");
      Serial.println(previousMillis);
      Serial.print("Curr:");
      Serial.println(currentMillis);

      reset_val = 1;
    }
  }
  if (reset_val == 1) {
    if (currentMillis2 - previousMillis >= interval) {
      if (!digitalRead(reset1) && !digitalRead(reset2)) {
        Serial.println("Reset!");
        Serial.println(InMainMenu);
        ReturnToMenu();

        int metx = 0;
        int mety = 0;
        int postoji = 0;
        int nep = 8;
        int smjer = 0;
        int go = 0;
        int rx = 95;
        int ry = 0;
        int rx2 = 95;
        int ry2 = 0;
        int rx3 = 95;
        int ry3 = 0;
        int bodovi = 0;

        int brzina = 3; //speed of bullet
        int bkugle = 1;
        int najmanja = 600;
        int najveca = 1200;
        int promjer = 10;

        int rx4 = 95;
        int ry4 = 0;
        int zivoti = 5;
        int poc = 0;
        int ispaljeno = 0;
        int nivo = 1;
        int centar = 95;
        unsigned long pocetno = 0;
        unsigned long odabrano = 0;
        unsigned long trenutno = 0;
        unsigned long nivovrije = 0;
        int poz = 30;

        reset_val = 0;
      } else {
        reset_val = 0;
        previousMillis = currentMillis2;
      }
    }
  }


  if (CurrentGame == 0) {
    if (!digitalRead(downButton)) {
      menu++;
      updateMenu();
      delay(100);
      while (!digitalRead(downButton));
    }
    if (!digitalRead(upButton)) {
      menu--;
      updateMenu();
      delay(100);
      while (!digitalRead(upButton));
    }
    if (!digitalRead(selectButton)) {
      executeAction();
      updateMenu();
      delay(100);
      while (!digitalRead(selectButton));
    }
  }

  if (CurrentGame == 1) {

    Serial.print("Score:");
    Serial.println(TM_Score);
    Serial.print("snakeLength:");
    Serial.println(snakeLength);
    generateFood();    // if there is no food, generate one
    scanJoystick();    // watches joystick movements & blinks with food
    calculateSnake();  // calculates snake parameters
    handleGameStates();

    TM_Score = snakeLength;

    if ((TM_Score - 3) < 10) {
      TM_Eins = TM_Score - 3;
      tm.display(3, TM_Eins);
      tm.display(2, 0);
      tm.display(1, 0);
      tm.display(0, 0);
    }
    if ((TM_Score - 3) >= 10 && (TM_Score - 3) < 20) {
      TM_Eins = TM_Score - 13;
      tm.display(3, TM_Eins);
      tm.display(2, 1);
    }
    if ((TM_Score - 3) >= 20 && (TM_Score - 3) < 30) {
      TM_Eins = TM_Score - 23;
      tm.display(3, TM_Eins);
      tm.display(2, 2);
    }
    if ((TM_Score - 3) >= 30 && (TM_Score - 3) < 40) {
      TM_Eins = TM_Score - 33;
      tm.display(3, TM_Eins);
      tm.display(2, 3);
    }
    if ((TM_Score - 3) >= 40 && (TM_Score - 3) < 50) {
      TM_Eins = TM_Score - 43;
      tm.display(3, TM_Eins);
      tm.display(2, 4);
    }
    if ((TM_Score - 3) >= 50 && (TM_Score - 3) < 60) {
      TM_Eins = TM_Score - 53;
      tm.display(3, TM_Eins);
      tm.display(2, 5);
    }
    if ((TM_Score - 3) >= 60 && (TM_Score - 3) < 70) {
      TM_Eins = TM_Score - 63;
      tm.display(3, TM_Eins);
      tm.display(2, 6);
    }
  }



  if (CurrentGame == 2) {
    switch (gameState) {
      case GAME_STATE_RUNNING:
        for (byte row = 0; row < FIELD_WIDTH; row++) {
          if (row == 2) {
            ledMatrix.setRow(ADDR, row, obstacles[row] | birdPos);
          } else {
            ledMatrix.setRow(ADDR, row, obstacles[row]);
          }
        }
        if (birdPos <= 0 || birdPos >= 255) {
          endGame();
          break;
        }
        currentMillis = millis();
        processObstacles();
        if (currentMillis - lastBirdAction > BIRD_SPEED) {
          setBirdPos(true);
        }
        if (isButtonPressed()) {
          setBirdPos(false);
        }
        break;
      case GAME_STATE_END:
        if (isButtonPressed()) {
          initGame();
        }
        break;
    }
    if (gameScore < 10) {
      TM_Eins = gameScore;
      tm.display(3, TM_Eins);
      tm.display(2, 0);
      tm.display(1, 0);
      tm.display(0, 0);
    }
    if (gameScore >= 10 && gameScore < 20) {
      TM_Eins = gameScore - 10;
      tm.display(3, TM_Eins);
      tm.display(2, 1);
    }
    if (gameScore >= 20 && gameScore < 30) {
      TM_Eins = gameScore - 20;
      tm.display(3, TM_Eins);
      tm.display(2, 2);
    }
    if (gameScore >= 30 && gameScore < 40) {
      TM_Eins = gameScore - 30;
      tm.display(3, TM_Eins);
      tm.display(2, 3);
    }
    if (gameScore >= 40 && gameScore < 50) {
      TM_Eins = gameScore - 40;
      tm.display(3, TM_Eins);
      tm.display(2, 4);
    }
    if (gameScore >= 50 && gameScore < 60) {
      TM_Eins = TM_Score - 50;
      tm.display(3, TM_Eins);
      tm.display(2, 5);
    }
    if (gameScore >= 60 && gameScore < 70) {
      TM_Eins = gameScore - 60;
      tm.display(3, TM_Eins);
      tm.display(2, 6);
    }
  }
  if (CurrentGame == 3) {
    display.clearDisplay();

    if (pas <= 5) display.drawBitmap(98, 59, pas1, 29, 4, WHITE); else display.drawBitmap(98, 59, pas2, 29, 4, WHITE);
    pas = pas + 1;

    if (pas >= 10) pas = 0;

    // Joystick
    xPosition = analogRead(VRy); //recht,links invertiert
    yPosition = analogRead(VRx); //links,rechts invertiert
    SW_state = digitalRead(SW);

    if ((xPosition <= 500) && (x > hrychlost + 7))     x = x - hrychlost; // DOLEVA / links
    if ((xPosition >= 522) && (x < 128 - hrychlost - 8)) {
      x = x + hrychlost; // DOPRAVA / transport?
      if ((x >= 93) && (y > 46)) y = 46; // zvedne kdyz je nizko / wenn kran unten, nimmt auf
    }
    if ((yPosition >= 500) && (y > 22 + vrychlost))    y = y - vrychlost; // NAHORU / hoch
    if ((yPosition <= 522) && (y < 64 - vrychlost - 13) && (x <= 93)) y = y + vrychlost; // DOLU pred pasem / unten
    if ((yPosition <= 522) && (y < 64 - vrychlost - 17) && (x >= 94)) y = y + vrychlost; // DOLU za pasem / unten

    //debounce
    if ( (millis() - lastDebounceTime) > debounceDelay) {
      if (SW_state == LOW) {
        lastDebounceTime = millis();
        crane = !crane;                            // UPNUTI/ODEPNUTI TLACITKEM / KLEMMEN bzw. ENTRIEGELN MIT TASTE
        if (hold == true) hold = false;
      }
      else if (SW_state == LOW) {
        lastDebounceTime = millis();
        crane == false;
      }
    }

    display.setCursor(10, 0); display.print("CRANE SIMULATOR V3");
    display.drawFastHLine(0, 63, 128, WHITE);     // podlaha  ___________
    display.drawFastHLine(0, 11, 128, WHITE);     // vedeni jerabu
    display.drawBitmap(x - 7, 10, jerab, 15, 10, WHITE); // jerab
    display.drawLine(x, 20, x, y, WHITE);        // Lano

    display.drawTriangle(102, 40 + v, 108, 40 + v, 105, 45 + v, flipflop); // TRIANGLE
    flipflop = !flipflop;
    v = v + 1;
    if (v == 5) v = -v;

    if (crane == false) display.drawBitmap(x - 3, y, cr0, 7, 6, WHITE); // Crane odepnuta;
    if (crane == true)  display.drawBitmap(x - 3, y, cr1, 7, 6, WHITE); // Crane upnuta;

    if ((crane == false) && (x >= xbox) && (x <= xbox + 7) && (y + 6 + 1 >= ybox))  i = i + 1;
    else i = i - 1;
    if (i == -1) i = 0;
    if ((crane == true) && (x >= xbox) && (x <= xbox + 7) && (y + 6 + 1 >= ybox) && (i >= 1))  hold = true;
    if (i == 10) i = 0;

    if ((hold == true) && (crane == true)) {
      xbox = x - 3;   // kdyz je upnuto pohybuje se bedna s lanem
      ybox = y + 6;
    }
    if ((hold == false) && (ybox < 56) && (xbox < 94)) ybox = ybox + 1; //  z je odepnute padani bedny dolu, rychlost padani
    if ((hold == false) && (ybox <= 52) && (xbox >= 94)) ybox = ybox + 1; //  z je odepnute padani bedny dolu, rychlost padani
    if ((hold == false) && (ybox >= 52) && (xbox >= 94))  {
      xbox = xbox + 1; // posuv doprava
      if (xbox == 150) {
        xbox = 10;
        ybox = 56;
      }
    }

    display.drawBitmap(xbox, ybox, box, 7, 7, WHITE); // bedna

    display.display();
  }

  if (CurrentGame == 4) {
    if (go == 0) {
      display.clearDisplay();

      display.drawPixel(50, 30, 1);
      display.drawPixel(30, 17, 1);
      display.drawPixel(60, 18, 1);
      display.drawPixel(55, 16, 1);
      display.drawPixel(25, 43, 1);
      display.drawPixel(100, 43, 1);
      display.drawPixel(117, 52, 1);
      display.drawPixel(14, 49, 1);
      display.drawPixel(24, 24, 1);
      display.drawPixel(78, 36, 1);
      display.drawPixel(80, 57, 1);
      display.drawPixel(107, 11, 1);
      display.drawPixel(150, 11, 1);
      display.drawPixel(5, 5, 1);
      display.drawPixel(8, 7, 1);
      display.drawPixel(70, 12, 1);
      display.drawPixel(10, 56, 1);
      display.drawPixel(70, 25, 1);



      if (poc == 0) {
        pocetno = millis();
        odabrano = random(400, 1200);
        poc = 1;
      }
      trenutno = millis();


      //nivoi

      if ((trenutno - nivovrije) > 50000)
      {
        nivovrije = trenutno;
        nivo = nivo + 1;

        brzina = brzina + 1; //brizna neprijateljevog metka
        if ( nivo % 2 == 0 )
        {
          bkugle = bkugle + 1;
          promjer = promjer - 1;
        }
        najmanja = najmanja - 50;
        najveca = najveca - 50;

      }



      if ((odabrano + pocetno) < trenutno)
      {
        poc = 0;
        ispaljeno = ispaljeno + 1;
        if (ispaljeno == 1)
        { rx = 95;
          ry = nep;
        }
        if (ispaljeno == 2) {
          rx2 = 95;
          ry2 = nep;
        }
        if (ispaljeno == 3)
        {
          rx3 = 95;
          ry3 = nep;
        }


        if (ispaljeno == 4) {
          rx4 = 95;
          ry4 = nep;

        }



      }


      if (ispaljeno > 0)
      {
        display.drawCircle(rx, ry, 2, 1);
        rx = rx - brzina;
      }

      if (ispaljeno > 1)
      {
        display.drawCircle(rx2, ry2, 1, 1);
        rx2 = rx2 - brzina;
      }

      if (ispaljeno > 2)
      {
        display.drawCircle(rx3, ry3, 4, 1);
        rx3 = rx3 - brzina;
      }

      if (ispaljeno > 3)
      {
        display.drawCircle(rx4, ry4, 2, 1);
        rx4 = rx4 - brzina;
      }

      if (digitalRead(12) == 0 && poz >= 2) {
        poz = poz - 2;
      }

      if (digitalRead(11) == 0 && poz <= 46) {
        poz = poz + 2;
      }


      if (digitalRead(3) == 0 && postoji == 0)
      {
        postoji = 1;
        metx = 6;
        mety = poz + 8;
        tone(BEEPER, 1200, 20);


      }
      if (postoji == 1)

      {
        metx = metx + 8 ;

        display.drawLine(metx, mety, metx + 4, mety, 1);
      }

      display.drawBitmap(4, poz, dioda16, 16, 16, 1);
      display.fillCircle(centar, nep, promjer, 1);
      display.fillCircle(centar + 2, nep + 3, promjer / 3, 0);

      display.setTextSize(1);
      display.setTextColor(WHITE);
      display.setCursor(33, 57);
      display.println("score:");
      display.setCursor(68, 57);
      display.println(bodovi);

      display.setCursor(33, 0);
      display.println("lives:");
      display.setCursor(68, 0);
      display.println(zivoti);

      display.setCursor(110, 0);
      display.println("L:");

      display.setCursor(122, 0);
      display.println(nivo);

      display.setCursor(108, 57);
      display.println(trenutno / 1000);
      display.display();

      if (metx > 128)postoji = 0;



      if (smjer == 0) {
        nep = nep + bkugle;
      }
      else
      {
        nep = nep - bkugle;
      }

      if (nep >= (64 - promjer))
        smjer = 1;
      if (nep <= promjer)
        smjer = 0;

      if (mety >= nep - promjer && mety <= nep + promjer)
        if (metx > (centar - promjer) && metx < (centar + promjer))
        {
          metx = -20;
          tone(BEEPER, 500, 20);
          bodovi = bodovi + 1;
          postoji = 0;
        }

      int pozicija = poz + 8;
      if (ry >= pozicija - 8 && ry <= pozicija + 8)
        if (rx < 12 && rx > 4)
        {
          rx = 95;
          ry = -50;
          tone(BEEPER, 100, 100);
          zivoti = zivoti - 1;
        }

      if (ry2 >= pozicija - 8 && ry2 <= pozicija + 8)
        if (rx2 < 12 && rx2 > 4)
        {
          rx2 = -50;
          ry2 = -50;
          tone(BEEPER, 100, 100);
          zivoti = zivoti - 1;
        }

      if (ry3 >= pozicija - 8 && ry3 <= pozicija + 8)
        if (rx3 < 12 && rx3 > 4)
        {
          rx3 = -50;
          ry3 = -50;
          tone(BEEPER, 100, 100);
          zivoti = zivoti - 1;
        }

      if (ry4 >= pozicija - 8 && ry4 <= pozicija + 8)
        if (rx4 < 12 && rx4 > 4)
        {
          rx4 = 200;
          ry4 = -50;
          ispaljeno = 0;
          tone(BEEPER, 100, 100);
          zivoti = zivoti - 1;
        }

      if (rx4 < 1) {
        ispaljeno = 0;
        rx4 = 200;
      }

      if (zivoti == 0)
        go = 1;
    }

    if (go == 1)
    {
      if (zivoti == 0) {
        tone(BEEPER, 200, 300);
        delay(300);
        tone(BEEPER, 250, 200);
        delay(200);
        tone(BEEPER, 300, 300);
        delay(300);
        zivoti = 5;
      }
      display.clearDisplay();
      display.setFont();
      display.setTextSize(2);
      display.setTextColor(WHITE);
      display.setCursor(7, 10);
      display.println("GAME OVER!");
      display.setTextSize(1);
      display.setCursor(7, 30);
      display.println("score:");
      display.setCursor(44, 30);
      display.println(bodovi);
      display.setCursor(7, 40);
      display.println("level:");
      display.setCursor(44, 40);
      display.println(nivo);
      display.setCursor(7, 50);
      display.println("time(s):");
      display.setCursor(60, 50);

      display.println(trenutno / 1000);
      display.display();

      if (digitalRead(3) == 0)
      {
        tone(BEEPER, 280, 300);
        delay(300);
        tone(BEEPER, 250, 200);
        delay(200);
        tone(BEEPER, 370, 300);
        delay(300);
        ponovo();
      }
    }
  }

  if (CurrentGame == 5) {
    calculateMovement();
    draw();
  }

  if (CurrentGame == 6) {
    if (in_menu) {
      menu_loop();
    } else {
      game_loop();
    }
  }

  if (CurrentGame == 7) {
    //                x,  y,  width, height, color
    display.fillRect( 0,  0,  128,     64,     BLACK); // make the screen black

    buttonState_SpaceDefender = digitalRead(buttonPin); // read the switch button
    i3 = map(analogRead(Potentiometer), 0, 1023, -1, 129);  // map potentiometer for the screen width
    win_SpaceDefender();
    gameover(); // see gameover function below
    levels_SpaceDefender();

    if (count >= a2) //speed of the blocks falling down
    {
      yy1++; // speed of square 1
      yy2++; // speed of square 2
      yy3++; // speed of square 3
      if ((fullcount >= 1000) && (fullcount <= 1999)) { // enter into LEVEL 2
        yy4++; // falling speed of circle
        a2 = 30;
      } // NEW SPEED
      if ((fullcount >= 2000) && (fullcount <= 2999)) { // enter into LEVEL 3
        yy5++; // falling speed of triangle
        a2 = 25;
      } // NEW SPEED
      if ((fullcount >= 3000) && (fullcount <= 3999)) { // enter into LEVEL 4
        yy5 = yy5 + 2; // New falling speed of triangle
        a2 = 20;
      } // NEW SPEED
      if ((fullcount >= 4000) && (fullcount <= 4999)) { // enter into LEVEL 5
        yy4 = yy4 + 2;
        yy5 = yy5 + 3; // New falling speed of triangle
        a2 = 20;
      } // NEW SPEED
      if (fullcount >= 5000) { // enter into LEVEL 6
        yy4 = yy4 + 3;
        yy5 = yy5 + 4; // New falling speed of triangle
        a2 = 20;
      } // NEW SPEED
      count = 0;
    } // if count


    if (buttonState_SpaceDefender == LOW) { // if button is pressed then do below
      //               x1, y1, x6, y2, color
      display.drawLine( i3, 25,   i3,  0, WHITE);
      if ((i3 >= x1) && (i3 <= x1 + 8)) { // if square one is hit
        yy1 = -6;
        x1 = random(-1, 123);
        hit++;
      }
      if ((i3 >= x6) && (i3 <= x6 + 8)) { // if square two is hit
        yy2 = -6;
        x6 = random(-1, 123);
        hit++;
      }
      if ((i3 >= x3) && (i3 <= x3 + 8)) { // if square three is hit
        yy3 = -6;
        x3 = random(-1, 123);
        hit++;
      }
      if ((i3 >= x4 - 4) && (i3 <= x4 + 4)) { // if circle is hit
        yy4 = -6;
        x4 = random(-1, 123);
        hit++;
      }
      if ((i3 >= x5 - 3) && (i3 <= x5 + 3)) { // if triangle is hit
        yy5 = -6;
        x5 = random(-1, 123);
        hit++;
      }
    }

    // text display score
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println(hit);  /// display the score
    //                x,  y,  width, height, color
    display.fillRect( x1,  yy1,     8,     5,     WHITE); // display square one
    //                x,  y,  width, height, color
    display.fillRect( x6,  yy2,     8,     5,     WHITE); // display square two
    //                x,  y,  width, height, color
    display.fillRect( x3,  yy3,     8,     5,     WHITE); // display square three
    //LEVEL 2
    //                    x,  y,   radius, color
    display.fillCircle( x4,  yy4,     4, WHITE);  // display circle
    // LEVEL 3
    //                         x1, y1,     x6,   y2,    x3,   y3,  color
    display.fillTriangle(  x5,  yy5,  x5 - 3, yy5 - 3,  x5 + 3, yy5 - 3,  WHITE); // display triangle

    //                    x1, y1,    x6, y2,    x3, y3, color
    display.fillTriangle(  i3,  25,     i3 - 5, 32,    i3 + 5, 32,  WHITE); // display MY SHIP
    display.display();
    delay(5); // refresh rate of the screen
    fullcount++;   // counts to release CIRCLE AND TRIANGLE
    count++;       // counts for the FALLING SPEED
  }

  if (CurrentGame == 8) {
    display.clearDisplay();
    delay(1000);
    testdrawline();
    display.display();
    delay(2000);
    display.clearDisplay();

    // draw rectangles
    testdrawrect();
    display.display();
    delay(2000);
    display.clearDisplay();

    // draw multiple rectangles
    testfillrect();
    display.display();
    delay(2000);
    display.clearDisplay();

    // draw mulitple circles
    testdrawcircle();
    display.display();
    delay(2000);
    display.clearDisplay();

    // draw a white circle, 10 pixel radius
    display.fillCircle(display.width() / 2, display.height() / 2, 10, WHITE);
    display.display();
    delay(2000);
    display.clearDisplay();

    testdrawroundrect();
    delay(2000);
    display.clearDisplay();

    testfillroundrect();
    delay(2000);
    display.clearDisplay();

    testdrawtriangle();
    delay(2000);
    display.clearDisplay();

    testfilltriangle();
    delay(2000);
    display.clearDisplay();

    // draw the first ~12 characters in the font
    testdrawchar();
    display.display();
    delay(2000);
    display.clearDisplay();

    // draw scrolling text
    /* testscrolltext();
      delay(2000);
      display.clearDisplay();*/

    // text display tests
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Hello, world!");
    display.setTextColor(BLACK, WHITE); // 'inverted' text
    display.println(3.141592);
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.print("0x"); display.println(0xDEADBEEF, HEX);
    display.display();
    delay(2000);

    // miniature bitmap display
    display.clearDisplay();
    display.drawBitmap(30, 16,  logo16_glcd_bmp, 16, 16, 1);
    display.display();

    // invert the display
    display.invertDisplay(true);
    delay(1000);
    display.invertDisplay(false);
    delay(1000);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    CurrentGame = 0;
  }

  if (CurrentGame == 9) {
    if (Global_Winner != 0) {
      if (Pull_Up_Time >= 20) {
        if (!digitalRead(Enter)) {
          init_tic_tac_toe();
        }
      }
    }

    if (Global_Winner == 0) {
      display.drawRect(32, 0, 64, 64, WHITE);

      display.drawLine(53, 0, 53, 64, WHITE);
      display.drawLine(74, 0, 74, 64, WHITE);

      display.drawLine(32, 21, 95, 21, WHITE);
      display.drawLine(32, 42, 95, 42, WHITE);

      display.display();


      Pos_x = (analogRead(Joystick_Y) - 512) / 100;
      if (Pos_x > 0) { //Right
        column = column + 1;
      }
      if (Pos_x < 0) { //Left
        column = column - 1;
      }

      Pos_y = (analogRead(Joystick_X) - 512) / 100;
      if (Pos_y < 0) { //Up
        row = row + 1;
      }

      if (Pos_y > 0) { //Down
        row = row - 1;
      }


      if (row > 3) {
        row = 1;
      }
      if (row < 1) {
        row = 3;
      }

      if (column > 3) {
        column = 1;
      }
      if (column < 1) {
        column = 3;
      }


      if (row == 1 && column == 1) {
        display.drawRect(33, 1, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r1c1 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(33, 1, 20, 20, BLACK);
        display.display();
      }

      if (row == 1 && column == 2) {
        display.drawRect(54, 1, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r1c2 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(54, 1, 20, 20, BLACK);
        display.display();
      }

      if (row == 1 && column == 3) {
        display.drawRect(75, 1, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r1c3 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(75, 1, 20, 20, BLACK);
        display.display();
      }

      if (row == 2 && column == 1) {
        display.drawRect(33, 22, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r2c1 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(33, 22, 20, 20, BLACK);
        display.display();
      }

      if (row == 2 && column == 2) {
        display.drawRect(54, 22, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r2c2 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(54, 22, 20, 20, BLACK);
        display.display();
      }

      if (row == 2 && column == 3) {
        display.drawRect(75, 22, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r2c3 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(75, 22, 20, 20, BLACK);
        display.display();
      }

      if (row == 3 && column == 1) {
        display.drawRect(33, 43, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r3c1 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(33, 43, 20, 20, BLACK);
        display.display();
      }

      if (row == 3 && column == 2) {
        display.drawRect(54, 43, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r3c2 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(54, 43, 20, 20, BLACK);
        display.display();
      }

      if (row == 3 && column == 3) {
        display.drawRect(75, 43, 20, 20, WHITE);
        display.display();

        if (!digitalRead(Enter)) {
          Place();
          if (r3c2 == 1) {
            if (CurrentPlayer == 1) {
              CurrentPlayer = 2;
            } else if (CurrentPlayer == 2) {
              CurrentPlayer = 1;
            }
          }
        }

      } else {
        display.drawRect(75, 43, 20, 20, BLACK);
        display.display();
      }

      Scan_Grid();
    }
  }

  if (CurrentGame == 10) {

    if (Game == 0) {
      display.clearDisplay();
      display.setCursor(22, 0);
      display.setTextSize(2);
      display.println("Hole.io");
      display.fillRect(20, 20, 86, 1, WHITE);
      display.setCursor(0, 32);
      display.setTextSize(1);
      display.println("Press Button");
      display.setCursor(0, 42);
      display.println("To Start");

      if (!digitalRead(Button_Hole)) {
        display.clearDisplay();
        Time_Hole = StartTime_Hole;
        Game = 1;
      }
      display.display();
    }

    if (Game == 2) {
      display.clearDisplay();
      display.setCursor(22, 0);
      display.setTextSize(2);
      display.println("Hole.io");
      display.fillRect(20, 20, 86, 1, WHITE);
      display.setTextSize(4);
      display.setCursor(5, 29);
      display.print(PlayTime_Hole / 1000);
      display.setTextSize(2);
      display.println("s");
      display.display();

      if (!digitalRead(Button_Hole)) {
        Time_Hole = StartTime_Hole;
        Game = 1;
        Score_Hole = 0;
        display.clearDisplay();
      }
    }

    if (Game == 1) {
      Movement_Hole();
      Food_Generation();
      Handle_Score_Hole();
      Display_Score_Hole();
      display.display();
    }

    if (Score_Hole == 599) {
      PlayTime_Hole = Time_Hole - StartTime_Hole;
      Score_Hole = 600;
      Game = 2;

    }
  }
}


// --------------------------------------------------------------------- //
// -------------------- supporting variables Snake --------------------- //
// ----------------------------------------------------------------------//

LedControl matrix(Pin::DIN, Pin::CLK, Pin::CS, 1);

struct Point {
  int row = 0, col = 0;
  Point(int row = 0, int col = 0): row(row), col(col) {}
};

struct Coordinate {
  int x = 0, y = 0;
  Coordinate(int x = 0, int y = 0): x(x), y(y) {}
};

bool win = false;
bool gameOver = false;

// primary snake head coordinates (snake head), it will be randomly generated
Point snake;

// food is not anywhere yet
Point food(-1, -1);

// construct with default values in case the user turns off the calibration
Coordinate joystickHome(500, 500);

// snake parameters
//int snakeLength = initialSnakeLength; // choosed by the user in the config section
int snakeSpeed = 1; // will be set according to potentiometer value, cannot be 0
int snakeDirection = 0; // if it is 0, the snake does not move

// direction constants
const short up     = 1;
const short right  = 2;
const short down   = 3; // 'down - 2' must be 'up'
const short left   = 4; // 'left - 2' must be 'right'

// threshold where movement of the joystick will be accepted
const int joystickThreshold = 160;

// artificial logarithmity (steepness) of the potentiometer (-1 = linear, 1 = natural, bigger = steeper (recommended 0...1))
const float logarithmity = 0.4;

// snake body segments storage
int gameboard[8][8] = {};




// --------------------------------------------------------------------- //
// -------------------------- functions Snake -------------------------- //
// --------------------------------------------------------------------- //


// if there is no food, generate one, also check for victory
void generateFood() {
  if (food.row == -1 || food.col == -1) {
    // self-explanatory
    if (snakeLength >= 64) {
      win = true;
      return; // prevent the food generator from running, in this case it would run forever, because it will not be able to find a pixel without a snake
    }

    // generate food until it is in the right position
    do {
      food.col = random(8);
      food.row = random(8);
    } while (gameboard[food.row][food.col] > 0);
  }
}


// watches joystick movements & blinks with food
void scanJoystick() {
  int previousDirection = snakeDirection; // save the last direction
  long timestamp = millis();

  while (millis() < timestamp + snakeSpeed) {
    // calculate snake speed exponentially (10...1000ms)
    float raw = mapf(analogRead(Pin::potentiometer), 0, 1023, 0, 1);
    snakeSpeed = mapf(pow(raw, 3.5), 0, 1, 10, 1000); // change the speed exponentially
    if (snakeSpeed == 0) snakeSpeed = 1; // safety: speed can not be 0

    // determine the direction of the snake
    analogRead(Pin::joystickY) < joystickHome.y - joystickThreshold ? snakeDirection = up    : 0;
    analogRead(Pin::joystickY) > joystickHome.y + joystickThreshold ? snakeDirection = down  : 0;
    analogRead(Pin::joystickX) < joystickHome.x - joystickThreshold ? snakeDirection = left  : 0;
    analogRead(Pin::joystickX) > joystickHome.x + joystickThreshold ? snakeDirection = right : 0;

    // ignore directional change by 180 degrees (no effect for non-moving snake)
    snakeDirection + 2 == previousDirection && previousDirection != 0 ? snakeDirection = previousDirection : 0;
    snakeDirection - 2 == previousDirection && previousDirection != 0 ? snakeDirection = previousDirection : 0;

    // intelligently blink with the food
    matrix.setLed(0, food.row, food.col, millis() % 100 < 50 ? 1 : 0);
  }
}


// calculate snake movement data
void calculateSnake() {
  switch (snakeDirection) {
    case up:
      snake.row--;
      fixEdge();
      matrix.setLed(0, snake.row, snake.col, 1);
      break;

    case right:
      snake.col++;
      fixEdge();
      matrix.setLed(0, snake.row, snake.col, 1);
      break;

    case down:
      snake.row++;
      fixEdge();
      matrix.setLed(0, snake.row, snake.col, 1);
      break;

    case left:
      snake.col--;
      fixEdge();
      matrix.setLed(0, snake.row, snake.col, 1);
      break;

    default: // if the snake is not moving, exit
      return;
  }

  // if there is a snake body segment, this will cause the end of the game (snake must be moving)
  if (gameboard[snake.row][snake.col] > 1 && snakeDirection != 0) {
    gameOver = true;
    return;
  }

  // check if the food was eaten
  if (snake.row == food.row && snake.col == food.col) {
    tone(BEEPER, 500, 20);
    food.row = -1; // reset food
    food.col = -1;

    // increment snake length
    snakeLength++;

    // increment all the snake body segments
    for (int row = 0; row < 8; row++) {
      for (int col = 0; col < 8; col++) {
        if (gameboard[row][col] > 0 ) {
          gameboard[row][col]++;
        }
      }
    }
  }

  // add new segment at the snake head location
  gameboard[snake.row][snake.col] = snakeLength + 1; // will be decremented in a moment

  // decrement all the snake body segments, if segment is 0, turn the corresponding led off
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      // if there is a body segment, decrement it's value
      if (gameboard[row][col] > 0 ) {
        gameboard[row][col]--;
      }

      // display the current pixel
      matrix.setLed(0, row, col, gameboard[row][col] == 0 ? 0 : 1);
    }
  }
}


// causes the snake to appear on the other side of the screen if it gets out of the edge
void fixEdge() {
  snake.col < 0 ? snake.col += 8 : 0;
  snake.col > 7 ? snake.col -= 8 : 0;
  snake.row < 0 ? snake.row += 8 : 0;
  snake.row > 7 ? snake.row -= 8 : 0;
}


void handleGameStates() {
  if (gameOver) {
    tone(BEEPER, 280, 300);
    delay(300);
    tone(BEEPER, 250, 200);
    delay(200);
    tone(BEEPER, 370, 300);
    delay(300);
    unrollSnake();

    // re-init the game
    TM_Score = 0;
    win = false;
    gameOver = false;
    snake.row = random(8);
    snake.col = random(8);
    food.row = -1;
    food.col = -1;
    snakeLength = initialSnakeLength;
    snakeDirection = 0;
    memset(gameboard, 0, sizeof(gameboard[0][0]) * 8 * 8);
    matrix.clearDisplay(0);
  }
}


void unrollSnake() {
  // switch off the food LED
  matrix.setLed(0, food.row, food.col, 0);

  delay(800);

  // flash the screen 5 times
  for (int i = 0; i < 5; i++) {
    // invert the screen
    for (int row = 0; row < 8; row++) {
      for (int col = 0; col < 8; col++) {
        matrix.setLed(0, row, col, gameboard[row][col] == 0 ? 1 : 0);
      }
    }

    delay(20);

    // invert it back
    for (int row = 0; row < 8; row++) {
      for (int col = 0; col < 8; col++) {
        matrix.setLed(0, row, col, gameboard[row][col] == 0 ? 0 : 1);
      }
    }

    delay(50);

  }

  delay(600);

  for (int i = 1; i <= snakeLength; i++) {
    for (int row = 0; row < 8; row++) {
      for (int col = 0; col < 8; col++) {
        if (gameboard[row][col] == i) {
          matrix.setLed(0, row, col, 0);
          delay(100);
        }
      }
    }
  }
}


// calibrate the joystick home for 10 times
void calibrateJoystick() {
  Coordinate values;

  for (int i = 0; i < 10; i++) {
    values.x += analogRead(Pin::joystickX);
    values.y += analogRead(Pin::joystickY);
  }

  joystickHome.x = values.x / 10;
  joystickHome.y = values.y / 10;
}


void initialize() {
  pinMode(Pin::joystickVCC, OUTPUT);
  digitalWrite(Pin::joystickVCC, HIGH);

  pinMode(Pin::joystickGND, OUTPUT);
  digitalWrite(Pin::joystickGND, LOW);

  matrix.shutdown(0, false);
  matrix.setIntensity(0, intensity);
  matrix.clearDisplay(0);

  randomSeed(analogRead(A5));
  snake.row = random(8);
  snake.col = random(8);
}


void dumpGameBoard() {
  String buff = "\n\n\n";
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 8; col++) {
      if (gameboard[row][col] < 10) buff += " ";
      if (gameboard[row][col] != 0) buff += gameboard[row][col];
      else if (col == food.col && row == food.row) buff += "@";
      else buff += "-";
      buff += " ";
    }
    buff += "\n";
  }
  Serial.println(buff);
}


// --------------------------------------------------------------- //
// -------------------------- messages --------------------------- //
// --------------------------------------------------------------- //

// standard map function, but with floats
float mapf(float x, float in_min, float in_max, float out_min, float out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// --------------------------------------------------------------------------- //
// -------------------------- functions Flappy Bird -------------------------- //
// --------------------------------------------------------------------------- //

void initGame()
{
  buttonState = false;
  lastBirdAction = millis();
  lastLevelAction = millis();
  levelSpeed = 500;
  birdPos = B00001000;
  nextObstacle = 1;
  gameState = GAME_STATE_RUNNING;
  gameScore = 0;
  ledMatrix.clearDisplay(ADDR);
  for (byte i = 0; i < 8; i++) {
    obstacles[i] = B00000000;
  }
}

void endGame()
{
  gameState = GAME_STATE_END;
  tone(BEEPER, 280, 300);
  delay(300);
  tone(BEEPER, 250, 200);
  delay(200);
  tone(BEEPER, 370, 300);
  delay(300);
  Serial.println("Game over! You score = " + String(gameScore));
  for (byte row = 0; row < 8; row++) {
    ledMatrix.setRow(ADDR, row, endScreen[row]);
  }
  delay(1000);
}

void setBirdPos(bool leftShift)
{
  if (leftShift) {
    birdPos <<= 1;
  } else {
    birdPos >>= 1;
  }
  for (byte i = 0; i < 8; i++) {
    if (bitRead(birdPos, i) == 1 && bitRead(obstacles[2], i) == 1) {
      endGame();
      return;
    }
  }
  lastBirdAction = currentMillis;
}

void processObstacles()
{
  if (currentMillis - lastLevelAction <= levelSpeed) {
    return;
  }
  for (byte i = 1; i < FIELD_WIDTH; i++) {
    obstacles[i - 1] = obstacles[i];
  }
  if (nextObstacle <= 0) {
    obstacles[FIELD_WIDTH - 1] = obstacleTypes[random(sizeof(obstacleTypes))];
    nextObstacle = 3;
    if (levelSpeed > 50) {
      levelSpeed -= 20;
    }
  } else {
    obstacles[FIELD_WIDTH - 1] = B00000000;
    nextObstacle--;
  }

  if (bitRead(obstacles[2], 0) == 0 && bitRead(obstacles[1], 0) == 1) {
    gameScore++;
  }

  lastLevelAction = currentMillis;
}

bool isButtonPressed()
{
  if (!buttonState) {
    if (digitalRead(PIN_BUTTON) == LOW) {
      buttonState = true;
      return true;
    }
  } else {
    if (digitalRead(PIN_BUTTON) == HIGH) {
      buttonState = false;
    }
  }
  return false;
}

// ------------------------------------------------------------------------------- //
// -------------------------- functions StarWars --------------------------------- //
// ------------------------------------------------------------------------------- //


void ponovo()
{
  metx = 0;
  mety = 0;
  postoji = 0;
  nep = 8;
  smjer = 0;
  go = 0;
  rx = 95;
  ry = 0;
  rx2 = 95;
  ry2 = 0;
  rx3 = 95;
  ry3 = 0;
  bodovi = 0;

  brzina = 3; //brizna neprijateljevog metka
  bkugle = 1;
  najmanja = 600;
  najveca = 1200;
  promjer = 12;

  rx4 = 95;
  ry4 = 0;
  zivoti = 5;
  poc = 0;
  ispaljeno = 0;
  nivo = 1;
  pocetno = 0;
  odabrano = 0;
  trenutno = 0;
  nivovrije = 0;




}

long readVcc() {
  // Read 1.1V reference against AVcc
  // set the reference to Vcc and the measurement to the internal 1.1V reference
#if defined(__AVR_ATmega32U4__) || defined(__AVR_ATmega1280__) || defined(__AVR_ATmega2560__)
  ADMUX = _BV(REFS0) | _BV(MUX4) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
#elif defined (__AVR_ATtiny24__) || defined(__AVR_ATtiny44__) || defined(__AVR_ATtiny84__)
  ADMUX = _BV(MUX5) | _BV(MUX0);
#elif defined (__AVR_ATtiny25__) || defined(__AVR_ATtiny45__) || defined(__AVR_ATtiny85__)
  ADMUX = _BV(MUX3) | _BV(MUX2);
#else
  ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
#endif

  delay(2); // Wait for Vref to settle
  ADCSRA |= _BV(ADSC); // Start conversion
  while (bit_is_set(ADCSRA, ADSC)); // measuring

  uint8_t low  = ADCL; // must read ADCL first - it then locks ADCH
  uint8_t high = ADCH; // unlocks both

  long result = (high << 8) | low;

  result = 1125300L / result; // Calculate Vcc (in mV); 1125300 = 1.1*1023*1000
  return result; // Vcc in millivolts
}


void beep(int note, int duration)
{
  //Play tone on buzzerPin
  tone(BEEPER, note, duration);



  delay(duration);



  noTone(BEEPER);

  delay(50);
}

// ----------------------------------------------------------------------------------- //
// -------------------------- functions Pong 2Player --------------------------------- //
// ----------------------------------------------------------------------------------- //

void calculateMovement()
{
  int controlA = analogRead(CONTROL_A);
  int controlB = analogRead(CONTROL_B);

  paddleLocationA = map(controlA, 0, 1023, 0, SCREEN_HEIGHT - PADDLE_HEIGHT);
  paddleLocationB = map(controlB, 0, 1023, 0, SCREEN_HEIGHT - PADDLE_HEIGHT);

  int paddleSpeedA = paddleLocationA - lastPaddleLocationA;
  int paddleSpeedB = paddleLocationB - lastPaddleLocationB;

  ballX += ballSpeedX;
  ballY += ballSpeedY;

  //bounce from top and bottom
  if (ballY >= SCREEN_HEIGHT - BALL_SIZE || ballY <= 0) {
    ballSpeedY *= -1;
    soundBounce();
  }

  //bounce from paddle A
  if (ballX >= PADDLE_PADDING && ballX <= PADDLE_PADDING + BALL_SIZE && ballSpeedX < 0) {
    if (ballY > paddleLocationA - BALL_SIZE && ballY < paddleLocationA + PADDLE_HEIGHT) {
      soundBounce();
      ballSpeedX *= -1;

      addEffect(paddleSpeedA);
    }

  }

  //bounce from paddle B
  if (ballX >= SCREEN_WIDTH - PADDLE_WIDTH - PADDLE_PADDING - BALL_SIZE && ballX <= SCREEN_WIDTH - PADDLE_PADDING - BALL_SIZE && ballSpeedX > 0) {
    if (ballY > paddleLocationB - BALL_SIZE && ballY < paddleLocationB + PADDLE_HEIGHT) {
      soundBounce();
      ballSpeedX *= -1;

      addEffect(paddleSpeedB);
    }

  }

  //score points if ball hits wall behind paddle
  if (ballX >= SCREEN_WIDTH - BALL_SIZE || ballX <= 0) {
    if (ballSpeedX > 0) {
      scoreA++;
      ballX = SCREEN_WIDTH / 4;
    }
    if (ballSpeedX < 0) {
      scoreB++;
      ballX = SCREEN_WIDTH / 4 * 3;
    }

    soundPoint();
  }

  //set last paddle locations
  lastPaddleLocationA = paddleLocationA;
  lastPaddleLocationB = paddleLocationB;
}

void draw()
{
  display.clearDisplay();

  //draw paddle A
  display.fillRect(PADDLE_PADDING, paddleLocationA, PADDLE_WIDTH, PADDLE_HEIGHT, WHITE);

  //draw paddle B
  display.fillRect(SCREEN_WIDTH - PADDLE_WIDTH - PADDLE_PADDING, paddleLocationB, PADDLE_WIDTH, PADDLE_HEIGHT, WHITE);

  //draw center line
  for (int i = 0; i < SCREEN_HEIGHT; i += 4) {
    display.drawFastVLine(SCREEN_WIDTH / 2, i, 2, WHITE);
  }

  //draw ball
  display.fillRect(ballX, ballY, BALL_SIZE, BALL_SIZE, WHITE);

  //print scores

  //backwards indent score A. This is dirty, but it works ... ;)
  int scoreAWidth = 5 * FONT_SIZE;
  if (scoreA > 9) scoreAWidth += 6 * FONT_SIZE;
  if (scoreA > 99) scoreAWidth += 6 * FONT_SIZE;
  if (scoreA > 999) scoreAWidth += 6 * FONT_SIZE;
  if (scoreA > 9999) scoreAWidth += 6 * FONT_SIZE;

  display.setCursor(SCREEN_WIDTH / 2 - SCORE_PADDING - scoreAWidth, 0);
  display.print(scoreA);

  display.setCursor(SCREEN_WIDTH / 2 + SCORE_PADDING + 1, 0); //+1 because of dotted line.
  display.print(scoreB);

  display.display();
}

void addEffect(int paddleSpeed)
{
  float oldBallSpeedY = ballSpeedY;

  //add effect to ball when paddle is moving while bouncing.
  //for every pixel of paddle movement, add or substact EFFECT_SPEED to ballspeed.
  for (int effect = 0; effect < abs(paddleSpeed); effect++) {
    if (paddleSpeed > 0) {
      ballSpeedY += EFFECT_SPEED;
    } else {
      ballSpeedY -= EFFECT_SPEED;
    }
  }

  //limit to minimum speed
  if (ballSpeedY < MIN_Y_SPEED && ballSpeedY > -MIN_Y_SPEED) {
    if (ballSpeedY > 0) ballSpeedY = MIN_Y_SPEED;
    if (ballSpeedY < 0) ballSpeedY = -MIN_Y_SPEED;
    if (ballSpeedY == 0) ballSpeedY = oldBallSpeedY;
  }

  //limit to maximum speed
  if (ballSpeedY > MAX_Y_SPEED) ballSpeedY = MAX_Y_SPEED;
  if (ballSpeedY < -MAX_Y_SPEED) ballSpeedY = -MAX_Y_SPEED;
}

void soundStart()
{
  tone(BEEPER, 250);
  delay(100);
  tone(BEEPER, 500);
  delay(100);
  tone(BEEPER, 1000);
  delay(100);
  noTone(BEEPER);
}

void soundBounce()
{
  tone(BEEPER, 500, 50);
}

void soundPoint()
{
  tone(BEEPER, 150, 150);
}

void centerPrint(char *text, int y, int size)
{
  display.setTextSize(size);
  display.setCursor(SCREEN_WIDTH / 2 - ((strlen(text)) * 6 * size) / 2, y);
  display.print(text);
}


// ------------------------------------------------------------------------------ //
// -------------------------- functions Sokoban --------------------------------- //
// ------------------------------------------------------------------------------ //


void menu_loop()
{
  joy_x = (analogRead(JOY_ANALOG_X) - 512) / 100;

  if (joy_x > 0 && menu_pos == menu_lev * 48) {
    if (menu_lev < END_GAME_LEVEL - 1) menu_lev++;
  }
  if (joy_x < 0 && menu_pos == menu_lev * 48) {
    if (menu_lev > 0) menu_lev--;
  }

  if (menu_pos > menu_lev * 48) {
    menu_pos -= 8;
    if (menu_pos < menu_lev * 48) menu_pos = menu_lev * 48;
  }
  if (menu_pos < menu_lev * 48) {
    menu_pos += 8;
    if (menu_pos > menu_lev * 48) menu_pos = menu_lev * 48;
  }

  display.clearDisplay();

  display.fillRect(0, 0, 128, 11, WHITE);
  display.setTextSize(1);
  display.setTextColor(BLACK);
  display.setCursor(30, 2);
  display.print(String("SELECT LEVEL"));

  display.setTextSize(3);
  display.setTextColor(WHITE);
  display.setTextWrap(false);

  for (i2 = 0; i2 < END_GAME_LEVEL; i2++) { // END_GAME_LEVEL
    int x = 64 - ( i2 + 1 < 10 ? 7 : 16 ) - menu_pos + i2 * 48;
    if ( x < - 24 || x > 152 ) continue;
    display.setCursor(x, 30);
    display.print(String(i2 + 1));
  }

  display.drawRoundRect(64 - 24, 24, 48, 33, 4, WHITE);

  display.display();

  if (!digitalRead(RESET_BUTTON)) {
    cur_level = menu_lev;
    load_level(menu_lev);
  }
}

void game_loop()
{
  // check if level is finished
  if ( level_finished() ) {
    well_done();
    cur_level++;
    if (cur_level == END_GAME_LEVEL) {
      end_game();
    } else {
      load_level( cur_level );
    }
  }

  // update player
  player_movement();

  // clear display
  display.clearDisplay();

  // draw map (level, boxes & targets)
  draw_level();
  draw_boxes();

  // draw player
  draw_player();

  // handle level reset button
  if (!digitalRead(RESET_BUTTON)) {
    load_level( cur_level );
  }

  // flush buffer to display
  display.display();
}

// end game screen
void end_game()
{
  well_done();
  cur_level = END_GAME_LEVEL - 1;
  menu_lev = END_GAME_LEVEL - 1;
  in_menu = true;
  display.fillRect(0, 16, 128, 32, WHITE);
  display.setTextSize(2);
  display.setTextColor(BLACK);
  display.setCursor(7, 25);
  display.println(String("GAME OVER!"));
  display.display();
  while (digitalRead(RESET_BUTTON)) {
    delay(16);
  }
  delay(1000);
}

// end level screen
void well_done()
{
  display.fillRect(0, 16, 128, 32, WHITE);
  display.setTextSize(2);
  display.setTextColor(BLACK);
  display.setCursor(7, 25);
  display.println(String("WELL DONE!"));
  display.display();

  for (int thisNote = 0; thisNote < 8; thisNote++) {
    int noteDuration = 1000 / noteDurations[thisNote];
    tone(BEEPER, melody[thisNote], noteDuration);
    int pauseBetweenNotes = noteDuration * 1.30;
    delay(pauseBetweenNotes);
    noTone(BEEPER);
  }
  delay(1000);
}

// get input and move player/box if possible
void player_movement()
{
  joy_x = (analogRead(JOY_ANALOG_Y) - 512) / 100;
  joy_y = -(analogRead(JOY_ANALOG_X) - 512) / 100;

  if (pm_x == 0 && pm_y == 0) {
    if (joy_x > 0) {
      pm_x = 1;
    } else if (joy_x < 0) {
      pm_x = -1;
    } else if (joy_y > 0) {
      pm_y = 1;
    } else if (joy_y < 0) {
      pm_y = -1;
    }

    // check if colliding with box and move it
    char i = have_box(pl_x / 8 + pm_x, pl_y / 8 + pm_y);
    if ( i >= 0 ) {
      // check if box can be moved
      if (can_go(boxes[i].x + pm_x, boxes[i].y + pm_y)) {
        // move box
        boxes[i].x += pm_x;
        boxes[i].y += pm_y;
        // start box animation
        boxes[i].mx = - pm_x * 8;
        boxes[i].my = - pm_y * 8;
      }
    }

    // check if player can move
    if (!can_go(pl_x / 8 + pm_x, pl_y / 8 + pm_y)) {
      // if not disable his movement
      pm_x = 0;
      pm_y = 0;
    }
  }
}

// draw all boxes and targets to scene
void draw_boxes()
{
  for (i2 = 0; i2 < MAX_BOXES; i2++) {
    if (boxes[i2].a > 0) {
      if ( boxes[i2].mx > 0 ) boxes[i2].mx--;
      if ( boxes[i2].mx < 0 ) boxes[i2].mx++;
      if ( boxes[i2].my > 0 ) boxes[i2].my--;
      if ( boxes[i2].my < 0 ) boxes[i2].my++;
      display.drawBitmap(boxes[i2].x * 8 + boxes[i2].mx, boxes[i2].y * 8 + boxes[i2].my, box_bmp, 8, 8, 1);
    }
    if (targets[i2].a > 0) {
      display.drawBitmap(targets[i2].x * 8, targets[i2].y * 8, target_bmp, 8, 8, 1);
    }
  }
}

// draw & animata player character
void draw_player()
{
  if ( pm_x != 0 ) {
    pl_x += pm_x;
    if (pl_x % 8 == 0) pm_x = 0;
  }
  if ( pm_y != 0 ) {
    pl_y += pm_y;
    if (pl_y % 8 == 0) pm_y = 0;
  }
  display.drawBitmap(pl_x, pl_y, knight_bmp, 8, 8, 1);
}

// check if all boxes are laying on targets
bool level_finished()
{
  byte box_cnt = 0;
  byte box_fin = 0;
  for (byte i = 0; i < MAX_BOXES; i++) {
    if (boxes[i].a > 0) {
      box_cnt++;
      if (have_target(boxes[i].x, boxes[i].y)) box_fin++;
    }
  }

  return (box_fin == box_cnt);
}

// check if there is target on given position, return true/false
bool have_target(unsigned char x, unsigned char y)
{
  for (byte i = 0; i < MAX_BOXES; i++) {
    if (targets[i].a > 0 && targets[i].x == x && targets[i].y == y) {
      return true;
    }
  }
  return false;
}

// check if there is box on given position, if yes, it's id is returned, if no -1 is returned
char have_box(unsigned char x, unsigned char y)
{
  for (i2 = 0; i2 < MAX_BOXES; i2++) {
    if (boxes[i2].a > 0 && boxes[i2].x == x && boxes[i2].y == y) {
      return i2;
    }
  }
  return -1;
}

// chech if player can go to position (boxes and walls both blocks players movement)
bool can_go(unsigned char x, unsigned char y)
{
  if ( have_box(x, y) >= 0 ) return false;

  i2 = level[x] & (0x01 << y);
  return (i2 == 0);
}

// draw level walls from bitmap (16 bytes, each contains whole vertical column information)
void draw_level()
{
  for (x2 = 0; x2 < 16; x2++) {
    for (y2 = 0; y2 < 8; y2++) {
      i2 = level[x2] & (0x01 << y2);
      if ( i2 > 0 ) display.drawBitmap(x2 * 8, y2 * 8, wall_bmp, 8, 8, 1);
    }
  }
}


// ---------------------------------------------------------------------------------- //
// -------------------------- functions SpaceDefender --------------------------------- //
// ---------------------------------------------------------------------------------- //

void levels_SpaceDefender() {
  if (fullcount == 1000) { // level 2
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Level 2");
    display.display();
    delay(1000);
    display.clearDisplay();
  }
  if (fullcount == 2000) { // level 3
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Level 3");
    display.display();
    delay(1000);
    display.clearDisplay();
  }
  if (fullcount == 3000) { // level 4
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Level 4");
    display.display();
    delay(1000);
    display.clearDisplay();
  }
  if (fullcount == 4000) { // level 5
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Level 5");
    display.display();
    delay(1000);
    display.clearDisplay();
  }
  if (fullcount == 5000) { // level 6
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Level 6");
    display.display();
    delay(1000);
    display.clearDisplay();
  }
}
void win_SpaceDefender() {
  if (hit >= 500) {
    display.fillRect( 0,  0,  128,     32,     BLACK);
    display.display();
    delay(500);
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(5, 9);
    display.println("YOU WIN!");
    display.display();
    delay(500);
    display.fillRect( 0,  0,  128,     32,     BLACK);
    display.display();
    delay(500);
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(5, 9);
    display.println("YOU WIN!");
    display.display();
    delay(500);
    display.fillRect( 0,  0,  128,     32,     BLACK);
    display.display();
    delay(500);
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(5, 9);
    display.println("YOU WIN!");
    display.display();
    delay(500);
    yy1 = -6; // restart height of square one
    yy2 = -6; // restart height of square
    yy3 = -6; // restart height of square
    yy4 = -6; // restart height of circle
    yy5 = -8; // restart height of triangle
    hit = 0; // restart of the score
    fullcount = 0; // restart of the SPEED
  }
}

void gameover() {
  if ((yy1 >= 32) || (yy2 >= 32) || (yy3 >= 32) || (yy4 >= 32) || (yy5 >= 32))  { // or
    display.fillRect( 0,  0,  128,     32,     BLACK);
    display.display();
    delay(500);
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Game Over!");
    display.display();
    delay(500);
    display.fillRect( 0,  0,  128,     32,     BLACK);
    display.display();
    delay(500);
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Game Over!");
    display.display();
    delay(500);
    display.fillRect( 0,  0,  128,     32,     BLACK);
    display.display();
    delay(500);
    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(0, 0);
    display.println("Game Over!");
    display.display();
    delay(500);
    yy1 = -6; // restart height of square one
    yy2 = -6; // restart height of square
    yy3 = -6; // restart height of square
    yy4 = -6; // restart height of circle
    yy5 = -8; // restart height of triangle
    hit = 0; // restart of the score
    fullcount = 0; // restart of the SPEED
  } // if function
} // gameover function


// ----------------------------------------------------------------------------------- //
// -------------------------- functions Display Test --------------------------------- //
// ----------------------------------------------------------------------------------- //

void testdrawbitmap(const uint8_t *bitmap, uint8_t w, uint8_t h) {
  uint8_t icons[NUMFLAKES][3];

  // initialize
  for (uint8_t f = 0; f < NUMFLAKES; f++) {
    icons[f][XPOS] = random(display.width());
    icons[f][YPOS] = 0;
    icons[f][DELTAY] = random(5) + 1;

    Serial.print("x: ");
    Serial.print(icons[f][XPOS], DEC);
    Serial.print(" y: ");
    Serial.print(icons[f][YPOS], DEC);
    Serial.print(" dy: ");
    Serial.println(icons[f][DELTAY], DEC);
  }

  while (1) {
    // draw each icon
    for (uint8_t f = 0; f < NUMFLAKES; f++) {
      display.drawBitmap(icons[f][XPOS], icons[f][YPOS], logo16_glcd_bmp, w, h, WHITE);
    }
    display.display();
    delay(200);

    // then erase it + move it
    for (uint8_t f = 0; f < NUMFLAKES; f++) {
      display.drawBitmap(icons[f][XPOS], icons[f][YPOS],  logo16_glcd_bmp, w, h, BLACK);
      // move it
      icons[f][YPOS] += icons[f][DELTAY];
      // if its gone, reinit
      if (icons[f][YPOS] > display.height()) {
        icons[f][XPOS] = random(display.width());
        icons[f][YPOS] = 0;
        icons[f][DELTAY] = random(5) + 1;
      }
    }
  }
}


void testdrawchar(void) {
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0, 0);

  for (uint8_t i = 0; i < 168; i++) {
    if (i == '\n') continue;
    display.write(i);
    if ((i > 0) && (i % 21 == 0))
      display.println();
  }
  display.display();
}

void testdrawcircle(void) {
  for (int16_t i = 0; i < display.height(); i += 2) {
    display.drawCircle(display.width() / 2, display.height() / 2, i, WHITE);
    display.display();
  }
}

void testfillrect(void) {
  uint8_t color = 1;
  for (int16_t i = 0; i < display.height() / 2; i += 3) {
    // alternate colors
    display.fillRect(i, i, display.width() - i * 2, display.height() - i * 2, color % 2);
    display.display();
    color++;
  }
}

void testdrawtriangle(void) {
  for (int16_t i = 0; i < min(display.width(), display.height()) / 2; i += 5) {
    display.drawTriangle(display.width() / 2, display.height() / 2 - i,
                         display.width() / 2 - i, display.height() / 2 + i,
                         display.width() / 2 + i, display.height() / 2 + i, WHITE);
    display.display();
  }
}

void testfilltriangle(void) {
  uint8_t color = WHITE;
  for (int16_t i = min(display.width(), display.height()) / 2; i > 0; i -= 5) {
    display.fillTriangle(display.width() / 2, display.height() / 2 - i,
                         display.width() / 2 - i, display.height() / 2 + i,
                         display.width() / 2 + i, display.height() / 2 + i, WHITE);
    if (color == WHITE) color = BLACK;
    else color = WHITE;
    display.display();
  }
}

void testdrawroundrect(void) {
  for (int16_t i = 0; i < display.height() / 2 - 2; i += 2) {
    display.drawRoundRect(i, i, display.width() - 2 * i, display.height() - 2 * i, display.height() / 4, WHITE);
    display.display();
  }
}

void testfillroundrect(void) {
  uint8_t color = WHITE;
  for (int16_t i = 0; i < display.height() / 2 - 2; i += 2) {
    display.fillRoundRect(i, i, display.width() - 2 * i, display.height() - 2 * i, display.height() / 4, color);
    if (color == WHITE) color = BLACK;
    else color = WHITE;
    display.display();
  }
}

void testdrawrect(void) {
  for (int16_t i = 0; i < display.height() / 2; i += 2) {
    display.drawRect(i, i, display.width() - 2 * i, display.height() - 2 * i, WHITE);
    display.display();
  }
}

void testdrawline() {
  for (int16_t i = 0; i < display.width(); i += 4) {
    display.drawLine(0, 0, i, display.height() - 1, WHITE);
    display.display();
  }
  for (int16_t i = 0; i < display.height(); i += 4) {
    display.drawLine(0, 0, display.width() - 1, i, WHITE);
    display.display();
  }
  delay(250);

  display.clearDisplay();
  for (int16_t i = 0; i < display.width(); i += 4) {
    display.drawLine(0, display.height() - 1, i, 0, WHITE);
    display.display();
  }
  for (int16_t i = display.height() - 1; i >= 0; i -= 4) {
    display.drawLine(0, display.height() - 1, display.width() - 1, i, WHITE);
    display.display();
  }
  delay(250);

  display.clearDisplay();
  for (int16_t i = display.width() - 1; i >= 0; i -= 4) {
    display.drawLine(display.width() - 1, display.height() - 1, i, 0, WHITE);
    display.display();
  }
  for (int16_t i = display.height() - 1; i >= 0; i -= 4) {
    display.drawLine(display.width() - 1, display.height() - 1, 0, i, WHITE);
    display.display();
  }
  delay(250);

  display.clearDisplay();
  for (int16_t i = 0; i < display.height(); i += 4) {
    display.drawLine(display.width() - 1, 0, 0, i, WHITE);
    display.display();
  }
  for (int16_t i = 0; i < display.width(); i += 4) {
    display.drawLine(display.width() - 1, 0, i, display.height() - 1, WHITE);
    display.display();
  }
  delay(250);
}


// --------------------------------------------------------------------------------- //
// -------------------------- functions TicTacToe --------------------------------- //
// --------------------------------------------------------------------------------- //

void Place() {
  if (row == 1 && column == 1 && r1c1 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(42, 10, 7, WHITE);
      display.display();
      r1c1 = 1;
      field_1 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(42, 10, 7, WHITE);
      display.display();
      r1c1 = 1;
      field_1 = 2;
    }
  }

  if (row == 1 && column == 2 && r1c2 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(63, 10, 7, WHITE);
      display.display();
      r1c2 = 1;
      field_2 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(63, 10, 7, WHITE);
      display.display();
      r1c2 = 1;
      field_2 = 2;
    }
  }

  if (row == 1 && column == 3 && r1c3 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(84, 10, 7, WHITE);
      display.display();
      r1c3 = 1;
      field_3 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(84, 10, 7, WHITE);
      display.display();
      r1c3 = 1;
      field_3 = 2;
    }
  }

  if (row == 2 && column == 1 && r2c1 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(42, 31, 7, WHITE);
      display.display();
      r2c1 = 1;
      field_4 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(42, 31, 7, WHITE);
      display.display();
      r2c1 = 1;
      field_4 = 2;
    }
  }

  if (row == 2 && column == 2 && r2c2 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(63, 31, 7, WHITE);
      display.display();
      r2c2 = 1;
      field_5 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(63, 31, 7, WHITE);
      display.display();
      r2c2 = 1;
      field_5 = 2;
    }
  }

  if (row == 2 && column == 3 && r2c3 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(84, 31, 7, WHITE);
      display.display();
      r2c3 = 1;
      field_6 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(84, 31, 7, WHITE);
      display.display();
      r2c3 = 1;
      field_6 = 2;
    }
  }

  if (row == 3 && column == 1 && r3c1 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(42, 52, 7, WHITE);
      display.display();
      r3c1 = 1;
      field_7 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(42, 52, 7, WHITE);
      display.display();
      r3c1 = 1;
      field_7 = 2;
    }
  }

  if (row == 3 && column == 2 && r3c2 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(63, 52, 7, WHITE);
      display.display();
      r3c2 = 1;
      field_8 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(63, 52, 7, WHITE);
      display.display();
      r3c2 = 1;
      field_8 = 1;
    }
  }

  if (row == 3 && column == 3 && r3c3 == 0) {
    if (CurrentPlayer == 1) {
      display.drawCircle(84, 52, 7, WHITE);
      display.display();
      r3c3 = 1;
      field_9 = 1;
    }
    if (CurrentPlayer == 2) {
      display.fillCircle(84, 52, 7, WHITE);
      display.display();
      r3c3 = 1;
      field_9 = 2;
    }
  }
}

void Scan_Grid() {
  if (field_1 == 1 && field_2 == 1 && field_3 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_1 == 2 && field_2 == 2 && field_3 == 2) {
    Global_Winner = 2;
    Global_Win();
  } else if (field_4 == 1 && field_5 == 1 && field_6 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_4 == 2 && field_5 == 2 && field_6 == 2) {
    Global_Winner = 2;
    Global_Win();
  } else if (field_7 == 1 && field_8 == 1 && field_9 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_7 == 2 && field_8 == 2 && field_9 == 2) {
    Global_Winner = 2;
    Global_Win();
  } else if (field_1 == 1 && field_4 == 1 && field_7 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_1 == 2 && field_4 == 2 && field_7 == 2) {
    Global_Winner = 2;
    Global_Win();
  } else if (field_2 == 2 && field_5 == 1 && field_8 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_2 == 2 && field_5 == 2 && field_8 == 2) {
    Global_Winner = 2;
    Global_Win();
  } else if (field_3 == 1 && field_6 == 1 && field_9 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_3 == 2 && field_6 == 2 && field_9 == 2) {
    Global_Winner = 2;
    Global_Win();
  } else if (field_3 == 1 && field_5 == 1 && field_7 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_3 == 2 && field_5 == 2 && field_7 == 2) {
    Global_Winner = 2;
    Global_Win();
  } else if (field_1 == 1 && field_5 == 1 && field_9 == 1) {
    Global_Winner = 1;
    Global_Win();
  } else if (field_1 == 2 && field_5 == 2 && field_9 == 2) {
    Global_Winner = 2;
    Global_Win();
  }
}

void Global_Win() {
  if (Global_Winner == 1) {
    Serial.println(Global_Winner);
    display.clearDisplay();
    display.invertDisplay(true);

    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(18, 5);
    display.println("Player 1");
    display.setCursor(42, 30);
    display.println("Win!");

    display.display();

    while (Pull_Up_Time <= 20)
      Pull_Up_Time++;
    delay(200);
  }

  if (Global_Winner == 2) {
    Serial.println(Global_Winner);
    display.clearDisplay();
    display.invertDisplay(true);

    display.setTextSize(2);
    display.setTextColor(WHITE);
    display.setCursor(18, 5);
    display.println("Player 2");
    display.setCursor(42, 30);
    display.println("Win!");

    display.display();

    while (Pull_Up_Time <= 20)
      Pull_Up_Time++;
    delay(200);
  }
}

void init_tic_tac_toe() {
  display.invertDisplay(false);
  display.clearDisplay();
  row = 2;
  column = 2;
  CurrentPlayer = 1;
  Global_Winner = 0;
  Pull_Up_Time = 0;

  r1c1 = 0;
  r1c2 = 0;
  r1c3 = 0;
  r2c1 = 0;
  r2c2 = 0;
  r2c3 = 0;
  r3c1 = 0;
  r3c2 = 0;
  r3c3 = 0;

  field_1 = 0;
  field_2 = 0;
  field_3 = 0;
  field_4 = 0;
  field_5 = 0;
  field_6 = 0;
  field_7 = 0;
  field_8 = 0;
  field_9 = 0;
}


// ------------------------------------------------------------------------------ //
// -------------------------- functions Hole Io --------------------------------- //
// ------------------------------------------------------------------------------ //

void Movement_Hole() {

  Hole_X = (analogRead(JoyStick_IO_Y) - 512) / 100;
  if (Hole_X > 0) { //Right
    Pos_Hole_X++;
  }
  if (Hole_X < 0) { //Left
    Pos_Hole_X--;
  }
  Hole_Y = (analogRead(JoyStick_IO_X) - 512) / 100;
  if (Hole_Y < 0) { //Up
    Pos_Hole_Y++;
  }
  if (Hole_Y > 0) { //Down
    Pos_Hole_Y--;
  }

  if (Pos_Hole_X < 0) {
    Pos_Hole_X++;
  }
  if (Pos_Hole_X > 128) {
    Pos_Hole_X--;
  }
  if (Pos_Hole_Y < 0) {
    Pos_Hole_Y++;
  }
  if (Pos_Hole_Y > 64) {
    Pos_Hole_Y--;
  }

  display.drawCircle(Prev_Pos_Hole_X, Prev_Pos_Hole_Y, Radius_Hole, BLACK);
  display.drawCircle(Pos_Hole_X, Pos_Hole_Y, Radius_Hole, WHITE);
  display.fillCircle(Pos_Hole_X, Pos_Hole_Y, Radius_Hole - 1, BLACK);
  Prev_Pos_Hole_X = Pos_Hole_X;
  Prev_Pos_Hole_Y = Pos_Hole_Y;
}

void Food_Generation() {
  if (Score_Hole < 599) {
    if (Food1 == false) {
      Pos_Food_X_1 = random(5, 123);
      Pos_Food_Y_1 = random(8, 59);
      Food1_SizeX = random(3, 10);
      Food1_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_1, Pos_Food_Y_1, Food1_SizeX, Food1_SizeY, WHITE);
      Food1 = true;
    }

    if (Pos_Hole_X - Pos_Food_X_1 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_1 <= Radius_Hole - 1 && Pos_Food_X_1 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_1 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_1, Pos_Food_Y_1, Food1_SizeX, Food1_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food1 = false;
    }
  }
  if (Score_Hole < 598) {
    if (Food2 == false) {
      Pos_Food_X_2 = random(5, 123);
      Pos_Food_Y_2 = random(8, 59);
      Food2_SizeX = random(3, 10);
      Food2_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_2, Pos_Food_Y_2, Food2_SizeX, Food2_SizeY, WHITE);
      Food2 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_2 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_2 <= Radius_Hole - 1 && Pos_Food_X_2 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_2 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_2, Pos_Food_Y_2, Food2_SizeX, Food2_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food2 = false;
    }
  }
  if (Score_Hole < 597) {
    if (Food3 == false) {
      Pos_Food_X_3 = random(5, 123);
      Pos_Food_Y_3 = random(8, 59);
      Food3_SizeX = random(3, 10);
      Food3_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_3, Pos_Food_Y_3, Food3_SizeX, Food3_SizeY, WHITE);
      Food3 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_3 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_3 <= Radius_Hole - 1 && Pos_Food_X_3 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_3 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_3, Pos_Food_Y_3, Food3_SizeX, Food3_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food3 = false;
    }
  }
  if (Score_Hole < 596) {
    if (Food4 == false) {
      Pos_Food_X_4 = random(5, 123);
      Pos_Food_Y_4 = random(8, 59);
      Food4_SizeX = random(3, 10);
      Food4_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_4, Pos_Food_Y_4, Food4_SizeX, Food4_SizeY, WHITE);
      Food4 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_4 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_4 <= Radius_Hole - 1 && Pos_Food_X_4 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_4 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_4, Pos_Food_Y_4, Food4_SizeX, Food4_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food4 = false;
    }
  }
  if (Score_Hole < 595) {
    if (Food5 == false) {

      Pos_Food_X_5 = random(5, 123);
      Pos_Food_Y_5 = random(8, 59);
      Food5_SizeX = random(3, 10);
      Food5_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_5, Pos_Food_Y_5, Food5_SizeX, Food5_SizeY, WHITE);
      Food5 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_5 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_5 <= Radius_Hole - 1 && Pos_Food_X_5 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_5 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_5, Pos_Food_Y_5, Food5_SizeX, Food5_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food5 = false;
    }
  }
  if (Score_Hole < 594) {
    if (Food6 == false) {

      Pos_Food_X_6 = random(5, 123);
      Pos_Food_Y_6 = random(8, 59);
      Food6_SizeX = random(3, 10);
      Food6_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_6, Pos_Food_Y_6, Food6_SizeX, Food6_SizeY, WHITE);
      Food6 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_6 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_6 <= Radius_Hole - 1 && Pos_Food_X_6 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_6 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_6, Pos_Food_Y_6, Food6_SizeX, Food6_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food6 = false;
    }
  }
  if (Score_Hole < 593) {
    if (Food7 == false) {
      Pos_Food_X_7 = random(5, 123);
      Pos_Food_Y_7 = random(8, 59);
      Food7_SizeX = random(3, 10);
      Food7_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_7, Pos_Food_Y_7, Food7_SizeX, Food7_SizeY, WHITE);
      Food7 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_7 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_7 <= Radius_Hole - 1 && Pos_Food_X_7 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_7 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_7, Pos_Food_Y_7, Food7_SizeX, Food7_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food7 = false;
    }
  }
  if (Score_Hole < 592) {
    if (Food8 == false) {

      Pos_Food_X_8 = random(5, 123);
      Pos_Food_Y_8 = random(8, 59);
      Food8_SizeX = random(3, 10);
      Food8_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_8, Pos_Food_Y_8, Food8_SizeX, Food8_SizeY, WHITE);
      Food8 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_8 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_8 <= Radius_Hole - 1 && Pos_Food_X_8 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_8 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_8, Pos_Food_Y_8, Food8_SizeX, Food8_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food8 = false;
    }
  }
  if (Score_Hole < 591) {
    if (Food9 == false) {

      Pos_Food_X_9 = random(5, 123);
      Pos_Food_Y_9 = random(8, 59);
      Food9_SizeX = random(3, 10);
      Food9_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_9, Pos_Food_Y_9, Food9_SizeX, Food9_SizeY, WHITE);
      Food9 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_9 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_9 <= Radius_Hole - 1 && Pos_Food_X_9 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_9 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_9, Pos_Food_Y_9, Food9_SizeX, Food9_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food9 = false;
    }
  }
  if (Score_Hole < 590) {
    if (Food10 == false) {
      Pos_Food_X_10 = random(5, 123);
      Pos_Food_Y_10 = random(8, 59);
      Food10_SizeX = random(3, 10);
      Food10_SizeY = random(3, 10);
      display.fillRect(Pos_Food_X_10, Pos_Food_Y_10, Food10_SizeX, Food10_SizeY, WHITE);
      Food10 = true;
    }
    if (Pos_Hole_X - Pos_Food_X_10 <= Radius_Hole - 1 && Pos_Hole_Y - Pos_Food_Y_10 <= Radius_Hole - 1 && Pos_Food_X_10 - Pos_Hole_X <= Radius_Hole - 1 && Pos_Food_Y_10 - Pos_Hole_Y <= Radius_Hole - 1) {
      display.fillRect(Pos_Food_X_10, Pos_Food_Y_10, Food10_SizeX, Food10_SizeY, BLACK);
      Score_Hole++;
      Size_Progress++;
      Food10 = false;
    }
  }
}

void Handle_Score_Hole() {

  if (Score_Hole < 15) {
    Radius_Hole = 4;
  }
  if (Score_Hole >= 15 && Score_Hole < 30) {
    Radius_Hole = 5;
  }
  if (Score_Hole >= 30 && Score_Hole < 45) {
    Radius_Hole = 6;
  }
  if (Score_Hole >= 45 && Score_Hole < 60) {
    Radius_Hole = 7;
  }
  if (Score_Hole >= 60 && Score_Hole < 75) {
    Radius_Hole = 8;
  }
  if (Score_Hole >= 75 && Score_Hole < 90) {
    Radius_Hole = 9;
  }
  if (Score_Hole >= 90 && Score_Hole < 105) {
    Radius_Hole = 10;
  }
  if (Score_Hole >= 105 && Score_Hole < 120) {
    Radius_Hole = 11;
  }
  if (Score_Hole >= 120 && Score_Hole < 135) {
    Radius_Hole = 12;
  }
  if (Score_Hole >= 135 && Score_Hole < 150) {
    Radius_Hole = 13;
  }
  if (Score_Hole >= 150 && Score_Hole < 165) {
    Radius_Hole = 14;
  }
  if (Score_Hole >= 165 && Score_Hole < 180) {
    Radius_Hole = 15;
  }
  if (Score_Hole >= 180 && Score_Hole < 195) {
    Radius_Hole = 16;
  }
  if (Score_Hole >= 195 && Score_Hole < 210) {
    Radius_Hole = 17;
  }
  if (Score_Hole >= 210 && Score_Hole < 225) {
    Radius_Hole = 18;
  }
  if (Score_Hole >= 225 && Score_Hole < 240) {
    Radius_Hole = 19;
  }
  if (Score_Hole >= 240 && Score_Hole < 255) {
    Radius_Hole = 20;
  }
  if (Score_Hole >= 255 && Score_Hole < 270) {
    Radius_Hole = 21;
  }
  if (Score_Hole >= 270 && Score_Hole < 285) {
    Radius_Hole = 22;
  }
  if (Score_Hole >= 285 && Score_Hole < 300) {
    Radius_Hole = 23;
  }
  if (Score_Hole >= 300 && Score_Hole < 315) {
    Radius_Hole = 24;
  }
  if (Score_Hole >= 315 && Score_Hole < 330) {
    Radius_Hole = 25;
  }
  if (Score_Hole >= 330 && Score_Hole < 345) {
    Radius_Hole = 26;
  }
  if (Score_Hole >= 345 && Score_Hole < 360) {
    Radius_Hole = 27;
  }
  if (Score_Hole >= 360 && Score_Hole < 375) {
    Radius_Hole = 28;
  }
  if (Score_Hole >= 375 && Score_Hole < 390) {
    Radius_Hole = 29;
  }
  if (Score_Hole >= 390 && Score_Hole < 405) {
    Radius_Hole = 30;
  }
  if (Score_Hole >= 405 && Score_Hole < 420) {
    Radius_Hole = 31;
  }
  if (Score_Hole >= 435 && Score_Hole < 450) {
    Radius_Hole = 32;
  }
  if (Score_Hole >= 450 && Score_Hole < 465) {
    Radius_Hole = 33;
  }
  if (Score_Hole >= 465 && Score_Hole < 480) {
    Radius_Hole = 34;
  }
  if (Score_Hole >= 480 && Score_Hole < 495) {
    Radius_Hole = 35;
  }
  if (Score_Hole >= 495 && Score_Hole < 510) {
    Radius_Hole = 36;
  }
  if (Score_Hole >= 510 && Score_Hole < 525) {
    Radius_Hole = 37;
  }
  if (Score_Hole >= 525 && Score_Hole < 540) {
    Radius_Hole = 38;
  }
  if (Score_Hole >= 540 && Score_Hole < 555) {
    Radius_Hole = 39;
  }
  if (Score_Hole >= 555 && Score_Hole < 570) {
    Radius_Hole = 40;
  }
  if (Score_Hole >= 570 && Score_Hole < 585) {
    Radius_Hole = 41;
  }
  if (Score_Hole >= 585 && Score_Hole < 600) {
    Radius_Hole = 42;
  }

}
void Display_Score_Hole() {

  if (Size_Progress >= 15) {
    Size_Progress = 0;
    display.fillRect(0, 0, 105, 7, BLACK);
  }

  display.drawRect(0, 0, 105, 7, WHITE);
  display.fillRect(0, 0, Size_Progress * 7, 7, WHITE);
  display.fillRect(110, 0, 18, 7, BLACK);
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(110, 0);
  display.println(Score_Hole);
}


// --------------------------------------------------------------------------- //
// -------------------------- functions Menu --------------------------------- //
// --------------------------------------------------------------------------- //


void updateMenu() {
  switch (menu) {
    case 0:
      menu = 1;
      break;
    case 1:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(">Snake");
      display.setCursor(0, 10);
      display.println(" Flappy Bird");
      display.setCursor(0, 20);
      display.println(" Crane Simulator");
      display.setCursor(0, 30);
      display.println(" Star Wars");
      display.setCursor(0, 40);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 50);
      display.println(" Sokoban Puzzle");
      display.display();
      break;
    case 2:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Snake");
      display.setCursor(0, 10);
      display.println(">Flappy Bird");
      display.setCursor(0, 20);
      display.println(" Crane Simulator");
      display.setCursor(0, 30);
      display.println(" Star Wars");
      display.setCursor(0, 40);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 50);
      display.println(" Sokoban Puzzle");
      display.display();
      break;
    case 3:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Snake");
      display.setCursor(0, 10);
      display.println(" Flappy Bird");
      display.setCursor(0, 20);
      display.println(">Crane Simulator");
      display.setCursor(0, 30);
      display.println(" Star Wars");
      display.setCursor(0, 40);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 50);
      display.println(" Sokoban Puzzle");
      display.display();
      break;
    case 4:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Snake");
      display.setCursor(0, 10);
      display.println(" Flappy Bird");
      display.setCursor(0, 20);
      display.println(" Crane Simulator");
      display.setCursor(0, 30);
      display.println(">Star Wars");
      display.setCursor(0, 40);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 50);
      display.println(" Sokoban Puzzle");
      display.display();
      break;
    case 5:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Snake");
      display.setCursor(0, 10);
      display.println(" Flappy Bird");
      display.setCursor(0, 20);
      display.println(" Crane Simulator");
      display.setCursor(0, 30);
      display.println(" Star Wars");
      display.setCursor(0, 40);
      display.println(">Pong 2Pl.");
      display.setCursor(0, 50);
      display.println(" Sokoban Puzzle");
      display.display();
      break;
    case 6:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Snake");
      display.setCursor(0, 10);
      display.println(" Flappy Bird");
      display.setCursor(0, 20);
      display.println(" Crane Simulator");
      display.setCursor(0, 30);
      display.println(" Star Wars");
      display.setCursor(0, 40);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 50);
      display.println(">Sokoban Puzzle");
      display.display();
      break;
    case 7:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Flappy Bird");
      display.setCursor(0, 10);
      display.println(" Crane Simulator");
      display.setCursor(0, 20);
      display.println(" Star Wars");
      display.setCursor(0, 30);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 40);
      display.println(" Sokoban Puzzle");
      display.setCursor(0, 50);
      display.println(">Space Defender");
      display.display();
      break;
    case 8:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Crane Simulator");
      display.setCursor(0, 10);
      display.println(" Star Wars");
      display.setCursor(0, 20);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 30);
      display.println(" Sokoban Puzzle");
      display.setCursor(0, 40);
      display.println(" Space Defender");
      display.setCursor(0, 50);
      display.println(">Display-Test");
      display.display();
      break;
    case 9:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Star Wars");
      display.setCursor(0, 10);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 20);
      display.println(" Sokoban Puzzle");
      display.setCursor(0, 30);
      display.println(" Space Defender");
      display.setCursor(0, 40);
      display.println(" Display-Test");
      display.setCursor(0, 50);
      display.println(">Tic-Tac-Toe");
      display.display();
      break;
    case 10:
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println(" Pong 2Pl.");
      display.setCursor(0, 10);
      display.println(" Sokoban Puzzle");
      display.setCursor(0, 20);
      display.println(" Space Defender");
      display.setCursor(0, 30);
      display.println(" Display-Test");
      display.setCursor(0, 40);
      display.println(" Tic-Tac-Toe");
      display.setCursor(0, 50);
      display.println(">Hole Io");
      display.display();
      break;
    case 11:
      menu = 10;
      break;
  }
}

void executeAction() {
  switch (menu) {
    case 1:
      action1();
      break;
    case 2:
      action2();
      break;
    case 3:
      action3();
      break;
    case 4:
      action4();
      break;
    case 5:
      action5();
      break;
    case 6:
      action6();
      break;
    case 7:
      action7();
      break;
    case 8:
      action8();
      break;
    case 9:
      action9();
      break;
    case 10:
      action10();
      break;
  }
}

void action1() {
  while (waiting1 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Joystick);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting1, 10);
    } while ( u8g.nextPage() );
    if (waiting1 < 64) {
      if (!digitalRead(selectButton)) {
        waiting1 = 64;
      } else {
        waiting1++;
      }
    }
  }
  waiting1 = 0;

  CurrentGame = 1;
}

void action2() {
  while (waiting2 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Button);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting2, 10);
    } while ( u8g.nextPage() );
    if (waiting2 < 64) {
      if (!digitalRead(selectButton)) {
        waiting2 = 64;
      } else {
        waiting2++;
      }
    }
  }
  waiting2 = 0;

  CurrentGame = 2;
}

void action3() {
  while (waiting3 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Joystick___Button);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting3, 10);
    } while ( u8g.nextPage() );
    if (waiting3 < 64) {
      if (!digitalRead(selectButton)) {
        waiting3 = 64;
      } else {
        waiting3++;
      }
    }
  }
  waiting3 = 0;

  CurrentGame = 3;
}

void action4() {
  while (waiting4 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Button);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting4, 10);
    } while ( u8g.nextPage() );
    if (waiting4 < 64) {
      if (!digitalRead(selectButton)) {
        waiting4 = 64;
      } else {
        waiting4++;
      }
    }
  }
  waiting4 = 0;

  CurrentGame = 4;
}

void action5() {
  while (waiting5 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Potentiometer);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting5, 10);
    } while ( u8g.nextPage() );
    if (waiting5 < 64) {
      if (!digitalRead(selectButton)) {
        waiting5 = 64;
      } else {
        waiting5++;
      }

    }
  }
  waiting5 = 0;

  CurrentGame = 5;
}

void action6() {
  while (waiting6 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Joystick___Button);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting6, 10);
    } while ( u8g.nextPage() );
    if (waiting6 < 64) {
      if (!digitalRead(selectButton)) {
        waiting6 = 64;
      } else {
        waiting6++;
      }
    }
  }
  waiting6 = 0;

  CurrentGame = 6;
}

void action7() {
  while (waiting7 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Potentiometer___Button);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting7, 10);
    } while ( u8g.nextPage() );
    if (waiting7 < 64) {
      if (!digitalRead(selectButton)) {
        waiting7 = 64;
      } else {
        waiting7++;
      }
    }
  }
  waiting7 = 0;

  CurrentGame = 7;
}

void action8() {
  delay(500);
  CurrentGame = 8;
}

void action9() {
  while (waiting9 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Joystick___Button);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting9, 10);
    } while ( u8g.nextPage() );
    if (waiting9 < 64) {
      if (!digitalRead(selectButton)) {
        waiting9 = 64;
      } else {
        waiting9++;
      }
    }
  }
  waiting9 = 0;

  CurrentGame = 9;
  display.clearDisplay();
  display.display();
}

void action10() {
  while (waiting10 != 64) {
    u8g.firstPage();
    do {
      u8g.drawBitmapP(0, 0, 128 / 8, 64, epd_bitmap_Joystick);
      u8g.drawStr(70, 10, "Controls");
      u8g.drawFrame(0, 0, 64, 10);
      u8g.drawBox(0, 0, waiting10, 10);
    } while ( u8g.nextPage() );
    if (waiting10 < 64) {
      if (!digitalRead(selectButton)) {
        waiting10 = 64;
      } else {
        waiting10++;
      }
    }
  }
  waiting10 = 0;
  CurrentGame = 10;
}

void ReturnToMenu() {
  TM_Score = 0;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.clearDisplay();
  display.display();

  x1 = random(-2, 123); // sets random courdinate for the square
  x6 = random(-2, 123); // sets random courdinate for the square
  x3 = random(-2, 123); // sets random courdinate for the square
  x4 = random(-2, 123); // sets random courdinate for the circle
  x5 = random(-2, 123); // sets random courdinate for the triangle

  tm.init();
  tm.set(5);

  in_menu = true;

  initialize();         // initialize pins & LED matrix
  calibrateJoystick(); // calibrate the joystick home (do not touch it)

  randomSeed(analogRead(0));
  ledMatrix.shutdown(ADDR, false);
  ledMatrix.setIntensity(ADDR, 0);
  ledMatrix.clearDisplay(ADDR);
  initGame();

  init_tic_tac_toe();

  updateMenu();

  CurrentGame = 0;
  InMainMenu = true;
}
