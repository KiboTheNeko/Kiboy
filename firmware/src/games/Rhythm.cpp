#include "../Game.h"
#include "../Display.h"
#include "../Input.h"
#include "../Mic.h"
#include "../Pins.h"
#include "../Sound.h"

// Press the direction when its note reaches the line: you play the melody.
// Wide notes are played with A, or by blowing or clapping into the microphone.

enum { WIDE = 4 }; // lanes 0-3 are LEFT, DOWN, UP, RIGHT
static const uint8_t HIT_Y = 54, PERFECT = 3, GOOD = 8;
static const uint8_t MAX_HEALTH = 20, NOTES = 8;
static const uint8_t LANE_X = 35, LANE_W = 16; // arrows line up with the 8 pixel display tiles

// A note is pitch * 8 + length: pitch in semitones above C5, length in eighths (1-7). 0 ends a song.
#define N(pitch, length) (pitch) * 8 + (length)
enum { C = 0, D = 2, E = 4, F_ = 5, G = 7, A_ = 9, B_ = 11, C6 = 12 };
static const uint8_t ODE_TO_JOY[] PROGMEM = {
  N(E,2), N(E,2), N(F_,2), N(G,2), N(G,2), N(F_,2), N(E,2), N(D,2), N(C,2), N(C,2), N(D,2), N(E,2), N(E,3), N(D,1), N(D,4),
  N(E,2), N(E,2), N(F_,2), N(G,2), N(G,2), N(F_,2), N(E,2), N(D,2), N(C,2), N(C,2), N(D,2), N(E,2), N(D,3), N(C,1), N(C,4),
  N(D,2), N(D,2), N(E,2), N(C,2), N(D,2), N(E,1), N(F_,1), N(E,2), N(C,2), N(D,2), N(E,1), N(F_,1), N(E,2), N(D,2), N(C,2), N(D,2), N(G,4),
  N(E,2), N(E,2), N(F_,2), N(G,2), N(G,2), N(F_,2), N(E,2), N(D,2), N(C,2), N(C,2), N(D,2), N(E,2), N(D,3), N(C,1), N(C,4), 0 };
static const uint8_t TWINKLE[] PROGMEM = {
  N(C,2), N(C,2), N(G,2), N(G,2), N(A_,2), N(A_,2), N(G,4), N(F_,2), N(F_,2), N(E,2), N(E,2), N(D,2), N(D,2), N(C,4),
  N(G,2), N(G,2), N(F_,2), N(F_,2), N(E,2), N(E,2), N(D,4), N(G,2), N(G,2), N(F_,2), N(F_,2), N(E,2), N(E,2), N(D,4),
  N(C,2), N(C,2), N(G,2), N(G,2), N(A_,2), N(A_,2), N(G,4), N(F_,2), N(F_,2), N(E,2), N(E,2), N(D,2), N(D,2), N(C,4), 0 };
static const uint8_t KOROBEINIKI[] PROGMEM = {
  N(16,2), N(B_,1), N(C6,1), N(14,2), N(C6,1), N(B_,1), N(A_,2), N(A_,1), N(C6,1), N(16,2), N(14,1), N(C6,1),
  N(B_,3), N(C6,1), N(14,2), N(16,2), N(C6,2), N(A_,2), N(A_,4),
  N(14,3), N(17,1), N(21,2), N(19,1), N(17,1), N(16,3), N(C6,1), N(16,2), N(14,1), N(C6,1),
  N(B_,2), N(B_,1), N(C6,1), N(14,2), N(16,2), N(C6,2), N(A_,2), N(A_,4), 0 };
#undef N
static const uint8_t* const SONGS[] PROGMEM = { ODE_TO_JOY, TWINKLE, KOROBEINIKI };
static const uint8_t SONG_COUNT = 3;

static const uint16_t FREQUENCIES[] PROGMEM = {
  523, 554, 587, 622, 659, 698, 740, 784, 831, 880, 932, 988,
  1047, 1109, 1175, 1245, 1319, 1397, 1480, 1568, 1661, 1760
};

namespace {
struct Note { uint8_t y, lane, pitch; }; // y = 0: not in use
struct State {
  Note notes[NOTES];
  const uint8_t* next;   // flash
  uint8_t wait;          // frames until the next note appears
  uint8_t song, health, combo;
  uint8_t verdict, verdictTime; // 0 miss, 1 good, 2 perfect
};
}
static State& s = gameState<State>();

static void startSong() {
  s.next = (const uint8_t*)pgm_read_ptr(&SONGS[s.song % SONG_COUNT]);
  s.wait = 100;
}

static void r_init() {
  s.health = 12;
  Mic::begin();
  startSong();
}

static void judge(uint8_t verdict) {
  s.verdict = verdict;
  s.verdictTime = 25;
  digitalWrite(Pins::RED_LED, !verdict);
  digitalWrite(Pins::BLUE_LED, verdict);
  if (verdict) {
    if (s.combo < 255) s.combo++;
    Play::score(verdict * (1 + min(s.combo / 10, 3)));
    if (s.health < MAX_HEALTH) s.health++;
  } else {
    s.combo = 0;
    if (s.health) s.health--;
    Sound::beep(120, 60);
  }
}

static void hit(uint8_t lane) {
  Note* closest = nullptr;
  bool playing = false;
  for (Note& n : s.notes) {
    if (!n.y) continue;
    playing = true;
    if (n.lane == lane && (!closest || n.y > closest->y)) closest = &n;
  }
  if (!playing) return; // nothing to miss between songs
  uint8_t distance = closest ? abs(closest->y - HIT_Y) : 255;
  if (distance > GOOD) return judge(0);
  Sound::beep(pgm_read_word(&FREQUENCIES[closest->pitch]), 180);
  closest->y = 0;
  judge(distance <= PERFECT ? 2 : 1);
}

static bool wideNoteClose() {
  for (const Note& n : s.notes)
    if (n.y >= HIT_Y - GOOD && n.lane == WIDE) return true;
  return false;
}

static void spawnNote() {
  if (--s.wait) return;
  uint8_t code = pgm_read_byte(s.next);
  if (!code) {
    // song finished; every full round of songs is faster
    s.song++;
    Play::score(20);
    Sound::play(Sound::WIN);
    return startSong();
  }
  s.next++;
  uint8_t pitch = code / 8, length = code % 8;
  uint8_t eighth = 16 - min(s.song / SONG_COUNT * 2, 6);
  s.wait = pgm_read_byte(s.next) ? length * eighth : 120; // let the last note arrive
  for (Note& n : s.notes) {
    if (n.y) continue;
    n.y = 1;
    n.pitch = pitch;
    n.lane = length == 4 ? (uint8_t)WIDE : (pitch * 7 + 6) / 12 % 4; // neighbouring notes get neighbouring lanes
    return;
  }
}

static void r_update() {
  if (s.verdictTime && --s.verdictTime == 15) {
    digitalWrite(Pins::RED_LED, LOW);
    digitalWrite(Pins::BLUE_LED, LOW);
  }

  for (Note& n : s.notes)
    if (n.y && ++n.y > HIT_Y + GOOD) {
      n.y = 0;
      judge(0);
    }

  if (Input::pressed(Input::Button::LEFT)) hit(0);
  if (Input::pressed(Input::Button::DOWN)) hit(1);
  if (Input::pressed(Input::Button::UP)) hit(2);
  if (Input::pressed(Input::Button::RIGHT)) hit(3);
  bool blow = Mic::blow(); // must run every step
  if (Input::pressed(Input::Button::A) || (blow && wideNoteClose())) hit(WIDE);

  spawnNote();
  if (!s.health) Play::over();
}

static void r_draw() {
  static const uint8_t ARROWS[4][7] PROGMEM = {
    { 0x08, 0x1C, 0x3E, 0x7F, 0x1C, 0x1C, 0x1C }, // left
    { 0x08, 0x18, 0x3F, 0x7F, 0x3F, 0x18, 0x08 }, // down
    { 0x08, 0x0C, 0x7E, 0x7F, 0x7E, 0x0C, 0x08 }, // up
    { 0x1C, 0x1C, 0x1C, 0x7F, 0x3E, 0x1C, 0x08 }, // right
  };
  for (uint8_t i = 0; i <= 4; i++) Display::box(LANE_X + i*LANE_W, 0, 1, 64);
  Display::box(LANE_X, HIT_Y - 5, 4*LANE_W, 1);
  Display::box(LANE_X, HIT_Y + 5, 4*LANE_W, 1);
  for (const Note& n : s.notes) {
    if (!n.y) continue;
    if (n.lane == WIDE) Display::box(LANE_X + 3, n.y - 1, 4*LANE_W - 5, 3);
    else Display::sprite(LANE_X + 5 + n.lane*LANE_W, n.y - 3, ARROWS[n.lane], 7);
  }

  Display::number(0, 0, Play::points());
  Display::text(0, 2, F("COMBO"));
  Display::number(0, 3, s.combo);
  if (s.verdictTime) Display::text(0, 6, s.verdict == 2 ? F("WOW!") : s.verdict ? F("GOOD") : F("MISS"));
  Display::text(102, 0, F("SONG"));
  Display::number(102, 1, s.song + 1);
  Display::frame(110, 21, 8, 2*MAX_HEALTH + 3);
  Display::box(112, 22 + 2*(MAX_HEALTH - s.health), 4, 2*s.health);
}

extern const Game GAME_RHYTHM PROGMEM = { "Rhythm", r_init, r_update, r_draw };
