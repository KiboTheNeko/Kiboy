// Runs the real firmware.elf on a simulated ATmega328P with a simulated SSD1306, plays with random
// button presses, and checks frame rate, stack use and that the panel shows what the game drew.
// Usage: kibosim firmware.elf <renderTask addr> <drawGame addr> <buffer addr> <menu index> <seconds>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sim_avr.h"
#include "sim_elf.h"
#include "avr_adc.h"
#include "avr_ioport.h"
#include "avr_twi.h"
#include "ssd1306_virt.h"

#define MS 16000ULL
enum { UP, DOWN, LEFT, RIGHT, A, B };

static avr_t *avr;
static ssd1306_t oled;
static uint32_t frameAddr, drawAddr, bufAddr;
static uint16_t minSp = 0xffff;
static long frames;
static avr_cycle_count_t lastFrame, worstFrame;
static uint8_t drawn[1024];
static avr_cycle_count_t drawStart, drawWorst;
static int stale, worstStale; // frames in a row in which the panel lagged behind the game

static uint16_t sp(void) { return avr->data[R_SPL] | avr->data[R_SPH] << 8; }
static void button(int b, int v) { avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('D'), 2 + b), v); }
static void mic(int mv) { avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_ADC_GETIRQ, 0), mv); }
static void noSleep(avr_t *a, avr_cycle_count_t n) {}

static void step(void) {
  static uint32_t lastPc;
  static uint16_t drawSp; // set while draw() is running
  int s = avr_run(avr);
  if (s == cpu_Done || s == cpu_Crashed) { printf("CRASHED at %x\n", avr->pc); exit(1); }
  if (avr->cycle > 20 * MS && sp() < minSp) minSp = sp();
  if (avr->pc == lastPc) return;
  lastPc = avr->pc;
  if (drawSp && sp() > drawSp) { // draw() returned: remember the picture
    memcpy(drawn, avr->data + bufAddr, 1024);
    if (avr->cycle - drawStart > drawWorst) drawWorst = avr->cycle - drawStart;
    drawSp = 0;
  }
  if (avr->pc == frameAddr) {
    if (lastFrame && avr->cycle - lastFrame > worstFrame) worstFrame = avr->cycle - lastFrame;
    lastFrame = avr->cycle;
    stale = frames && memcmp(drawn, oled.vram, 1024) ? stale + 1 : 0;
    if (stale > worstStale) worstStale = stale;
    frames++;
  }
  if (avr->pc == drawAddr) {
    drawSp = sp();
    drawStart = avr->cycle;
  }
}

static void run(uint64_t ms) { for (avr_cycle_count_t end = avr->cycle + ms * MS; avr->cycle < end;) step(); }
static void tap(int b) { button(b, 1); run(40); button(b, 0); run(40); }

static void show(void) {
  for (int y = 0; y < 64; y += 2) {
    for (int x = 0; x < 128; x++) {
      int two = oled.vram[y / 8][x] >> (y % 8) & 3;
      fputs(two == 3 ? "█" : two == 1 ? "▀" : two == 2 ? "▄" : " ", stdout);
    }
    puts("|");
  }
}

int main(int argc, char **argv) {
  if (argc != 7) { puts("see run.sh"); return 1; }
  freopen("/dev/null", "w", stderr);
  static elf_firmware_t fw;
  if (elf_read_firmware(argv[1], &fw)) { puts("cannot read firmware"); return 1; }
  frameAddr = strtoul(argv[2], 0, 16);
  drawAddr = strtoul(argv[3], 0, 16);
  bufAddr = strtoul(argv[4], 0, 16) & 0xffff;
  int game = atoi(argv[5]), seconds = atoi(argv[6]);

  avr = avr_make_mcu_by_name("atmega328p");
  avr_init(avr);
  avr->frequency = 16000000;
  avr_load_firmware(avr, &fw);
  avr->sleep = noSleep;
  avr->vcc = avr->avcc = avr->aref = 5000;
  ssd1306_init(avr, &oled, 128, 64);
  ssd1306_wiring_t wiring = { .reset = { .port = 'B', .pin = 5 } };
  if (!getenv("NO_DISPLAY")) ssd1306_connect_twi(&oled, &wiring);
  mic(1000);
  for (int i = 0; i < 6; i++) button(i, 0);
  run(400);

  // Menu latency: from pressing DOWN to the first changed pixel
  static uint8_t before[1024];
  double sum = 0, worst = 0;
  for (int i = 0; i < game; i++) {
    run(80 + i * 7);
    memcpy(before, oled.vram, 1024);
    avr_cycle_count_t t = avr->cycle;
    button(DOWN, 1);
    for (int n = 0; avr->cycle - t < 200 * MS; ) { step(); if (++n % 64 == 0 && memcmp(before, oled.vram, 1024)) break; }
    double ms = (avr->cycle - t) / (double)MS;
    sum += ms; if (ms > worst) worst = ms;
    run(40); button(DOWN, 0); run(40);
  }

  button(A, 1); run(100); button(A, 0); run(100); // enter the game, let the screen change settle
  frames = 0; drawWorst = 0; lastFrame = worstFrame = 0; worstStale = 0;
  avr_cycle_count_t t0 = avr->cycle;
  srand(1);
  while (avr->cycle - t0 < seconds * 1000 * MS) {
    int b = rand() % 5;
    button(b, 1); run(40 + rand() % 200);
    button(b, 0); run(30 + rand() % 60);
    mic(rand() % 2 ? 4500 : 1000);
  }
  double fps = frames / ((avr->cycle - t0) / 16e6);
  int stack = 0x8ff - minSp;
  int ok = fps > 60 && worstStale <= 3;
  printf("%-4s %5.1f fps, worst frame %4.1f ms, panel behind for %d frames at most, drawn in %.1f ms at most, stack %d B, menu latency %4.1f ms (worst %4.1f)\n",
         ok ? "ok" : "FAIL", fps, worstFrame / (double)MS, worstStale, drawWorst / (double)MS, stack, game ? sum / game : 0, worst);
  if (getenv("SHOW")) show();
  tap(B);
  return !ok;
}
