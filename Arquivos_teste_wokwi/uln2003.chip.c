// =============================================================================
//  uln2003.chip.c - modelo comportamental da placa driver ULN2003 + motor 28BYJ-48
//
//  Entradas IN1..IN4 vem da ESP32. Saidas A, B, C, D sao as quatro fases do
//  motor e vao para o motor de passo simulado do Wokwi (wokwi-stepper-motor):
//      A -> A+     B -> B+     C -> A-     D -> B-
//  (IN1 e IN3 sao as duas metades da bobina 1; IN2 e IN4, as da bobina 2.)
//
//  O Wokwi simula so a logica digital, nao a corrente. Por isso o chip modela o
//  que importa para o firmware: uma fase so e energizada se (a) a entrada
//  correspondente esta em nivel alto e (b) a placa esta alimentada (VCC em +5 V).
//  O visor do chip mostra os 4 LEDs da placa (A, B, C, D), como na placa real.
//
//  Mensagens de depuracao aparecem na aba "Chips Console".
// =============================================================================
#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECAR_VCC 1   // 1: sem +5 V no pino VCC o motor nao recebe nada. 0: ignora VCC.

#define LARG 64
#define ALT  16

typedef struct {
  int    id;
  pin_t  in[4];       // IN1..IN4
  pin_t  out[4];      // A, B, C, D
  pin_t  vcc;
  buffer_t fb;
  uint32_t w, h;
  int    alimentado;  // ultimo estado de VCC, so para imprimir mudancas
  uint8_t pix[LARG * ALT * 4];
} chip_state_t;

static void desenha(chip_state_t *c, const int on[4]) {
  uint32_t w = c->w, h = c->h;
  for (uint32_t y = 0; y < h; y++) {
    for (uint32_t x = 0; x < w; x++) {
      uint8_t r = 20, g = 90, b = 50;                 // fundo: cor da placa
      for (int i = 0; i < 4; i++) {                   // 4 LEDs
        int dx = (int)x - (8 + 16 * i);
        int dy = (int)y - 8;
        if (dx * dx + dy * dy <= 25) {
          if (on[i]) { r = 255; g = 50; b = 50; }     // aceso
          else       { r = 70;  g = 10; b = 10; }     // apagado
        }
      }
      uint32_t o = (y * w + x) * 4;
      c->pix[o] = r; c->pix[o + 1] = g; c->pix[o + 2] = b; c->pix[o + 3] = 255;
    }
  }
  buffer_write(c->fb, 0, c->pix, w * h * 4);
}

static void atualiza(chip_state_t *c) {
  int alimentado = CHECAR_VCC ? (pin_read(c->vcc) == HIGH) : 1;
  if (alimentado != c->alimentado) {
    c->alimentado = alimentado;
    printf("[ULN2003 #%d] %s\n", c->id, alimentado ? "alimentado (+5 V)" : "SEM ALIMENTACAO em VCC");
  }
  int on[4];
  for (int i = 0; i < 4; i++) {
    on[i] = alimentado && (pin_read(c->in[i]) == HIGH);
    pin_write(c->out[i], on[i] ? HIGH : LOW);
  }
  desenha(c, on);
}

static void pin_mudou(void *user_data, pin_t pin, uint32_t value) {
  (void)pin; (void)value;
  atualiza((chip_state_t *)user_data);
}

void chip_init(void) {
  static int contador = 0;
  chip_state_t *c = (chip_state_t *)malloc(sizeof(chip_state_t));
  c->id = ++contador;
  c->alimentado = -1;

  const char *nin[4]  = { "IN1", "IN2", "IN3", "IN4" };
  const char *nout[4] = { "A", "B", "C", "D" };
  const pin_watch_config_t cfg = { .edge = BOTH, .pin_change = pin_mudou, .user_data = c };

  for (int i = 0; i < 4; i++) {
    c->in[i]  = pin_init(nin[i], INPUT);
    c->out[i] = pin_init(nout[i], OUTPUT_LOW);
    pin_watch(c->in[i], &cfg);
  }
  c->vcc = pin_init("VCC", INPUT);
  pin_watch(c->vcc, &cfg);

  c->w = LARG; c->h = ALT;
  c->fb = framebuffer_init(&c->w, &c->h);
  if (c->w > LARG) c->w = LARG;
  if (c->h > ALT)  c->h = ALT;

  atualiza(c);
}
