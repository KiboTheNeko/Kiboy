#include "../Game.h"
#include "../Display.h"
#include "../Input.h"

// Reduced from 128 to 64 to comply with <128 byte static object limit
static const uint8_t W = 16, H = 8;
static uint8_t headX, headY;
static uint8_t tailLen;
static uint8_t tailX[64];
static uint8_t tailY[64];
static uint8_t dirX = 1, dirY = 0;
static uint8_t foodX, foodY;
static uint8_t wait;
static const uint8_t STEP = 8; // frames per move

static void placeFood() {
  foodX = (rand() % W);
  foodY = (rand() % H);
}

static void snake_init() {
  headX = W/2; headY = H/2;
  tailLen = 3;
  for (uint8_t i=0;i<tailLen;i++){ tailX[i]=headX-i-1; tailY[i]=headY;}
  dirX = 1; dirY = 0;
  wait = STEP;
  placeFood();
}

static void snake_update() {
  if (Input::pressed(Input::Button::UP)) { dirX=0; dirY=-1; }
  if (Input::pressed(Input::Button::DOWN)) { dirX=0; dirY=1; }
  if (Input::pressed(Input::Button::LEFT)) { dirX=-1; dirY=0; }
  if (Input::pressed(Input::Button::RIGHT)) { dirX=1; dirY=0; }
  
  if (--wait) return;
  wait = STEP;

  // shift tail
  for (int i=tailLen-1;i>0;i--) { tailX[i]=tailX[i-1]; tailY[i]=tailY[i-1]; }
  tailX[0]=headX; tailY[0]=headY;
  headX = (headX + (int8_t)dirX + W) % W;
  headY = (headY + (int8_t)dirY + H) % H;
  
  // eat
  if (headX==foodX && headY==foodY) { 
    if (tailLen < 60) tailLen++; // cap at 60 to stay under 64
    placeFood(); 
  }
}

static void snake_draw() {
  // grid scale 8
  Display::u8g2.drawBox(headX*8, headY*8, 8, 8);
  for (uint8_t i=0;i<tailLen;i++) Display::u8g2.drawBox(tailX[i]*8, tailY[i]*8, 8, 8);
  Display::u8g2.drawFrame(foodX*8, foodY*8, 8, 8);
}

Game GAME_SNAKE = { "Snake", snake_init, snake_update, snake_draw };
