// =============================================================================
//  controle_sim.h  -  EMULADOR DO CONTROLE PARA O WOKWI
//
//  A propria ESP32 "finge" ser o controle: le 2 sliders + 8 botoes do diagrama,
//  monta o pacote de 4 bytes do protocolo e transmite pela UART (9600 8N1) no
//  GPIO17. No diagram.json esse pino esta ligado por fio ao GPIO34, que e o RX
//  do seu firmware. Ou seja: o seu codigo recebe bytes reais pela UART real.
//
//  USO
//    1) Adicione este arquivo ao projeto do Wokwi (aba "+" > New file).
//    2) No seu sketch:   #include "controle_sim.h"
//    3) No FIM do setup():   simControleInit();
//
//  ENTREGA: remova o include e a chamada (ou apague o arquivo) antes de subir
//  o codigo no AVA. Este arquivo e so ferramenta de teste.
// =============================================================================
#pragma once
#include <Arduino.h>

// ---- Configuracao ------------------------------------------------------------
#define SIM_SERIAL            Serial1  // UART do emulador. Se o SEU codigo usa Serial1, troque para Serial2.
#define SIM_TX_PIN            17       // ligado ao GPIO34 no diagram.json
#define SIM_PERIODO_MS        20       // intervalo entre pacotes (minimo ~5 ms a 9600 baud)
#define SIM_BOTAO_ATIVO_ALTO  1        // 1: botao apertado vira bit 1. CONFIRME NO CONTROLE REAL!
#define SIM_INVERTER_AX       0        // 1: espelha o eixo (255 - Ax)
#define SIM_INVERTER_AY       0        // 1: espelha o eixo (255 - Ay)
#define SIM_COMANDOS_SERIAL   1        // 1: aceita comandos digitados no monitor serial (d, g, i, p)

// ---- Pinos (iguais aos do diagram.json) ----------------------------------------
#define SIM_PIN_AX     36   // slider horizontal (VP)
#define SIM_PIN_AY     39   // slider vertical   (VN)
#define SIM_PIN_X       4
#define SIM_PIN_Y      16
#define SIM_PIN_B      23
#define SIM_PIN_A       5
#define SIM_PIN_L      14
#define SIM_PIN_R      27
#define SIM_PIN_START  15
#define SIM_PIN_BT      2

// ---- Internos ------------------------------------------------------------------
static uint8_t simBtn(uint8_t pino) {
  bool apertado = (digitalRead(pino) == LOW);  // INPUT_PULLUP: apertado = LOW
  return (apertado == (SIM_BOTAO_ATIVO_ALTO != 0)) ? 1 : 0;
}

static void simLeEixos(uint8_t &ax, uint8_t &ay) {
  ax = analogRead(SIM_PIN_AX) >> 4;  // ADC de 12 bits (0..4095) -> 8 bits (0..255)
  ay = analogRead(SIM_PIN_AY) >> 4;
  if (SIM_INVERTER_AX) ax = 255 - ax;
  if (SIM_INVERTER_AY) ay = 255 - ay;
}

// Formato conforme a Tabela 4 do enunciado:
//   byte 1: 00 X Y B A L R
//   byte 2: 01 start bt Ax[7:4]
//   byte 3: 10 Ax[3:0] Ay[7:6]
//   byte 4: 11 Ay[5:0]
static void simMontaPacote(uint8_t p[4]) {
  uint8_t ax, ay;
  simLeEixos(ax, ay);
  p[0] = (simBtn(SIM_PIN_X) << 5) | (simBtn(SIM_PIN_Y) << 4) | (simBtn(SIM_PIN_B) << 3) |
         (simBtn(SIM_PIN_A) << 2) | (simBtn(SIM_PIN_L) << 1) |  simBtn(SIM_PIN_R);
  p[1] = 0x40 | (simBtn(SIM_PIN_START) << 5) | (simBtn(SIM_PIN_BT) << 4) | (ax >> 4);
  p[2] = 0x80 | ((ax & 0x0F) << 2) | (ay >> 6);
  p[3] = 0xC0 | (ay & 0x3F);
}

static void simTask(void *) {
  bool conectado = true;
  uint8_t pkt[4];
  for (;;) {
#if SIM_COMANDOS_SERIAL
    while (Serial.available()) {
      char c = Serial.read();
      if (c == 'd') {            // liga/desliga o envio (testa os 300 ms de seguranca)
        conectado = !conectado;
        Serial.println(conectado ? "[SIM] controle CONECTADO"
                                 : "[SIM] controle DESCONECTADO (parou de enviar)");
      } else if (c == 'g') {     // byte solto, fora de ordem (testa descarte)
        SIM_SERIAL.write((uint8_t)0xC5);
        Serial.println("[SIM] enviei 1 byte solto (lixo)");
      } else if (c == 'i') {     // pacote incompleto (testa ressincronizacao)
        simMontaPacote(pkt);
        SIM_SERIAL.write(pkt, 2);
        Serial.println("[SIM] enviei pacote incompleto (2 de 4 bytes)");
      } else if (c == 'p') {     // mostra os valores atuais dos eixos
        uint8_t ax, ay;
        simLeEixos(ax, ay);
        Serial.printf("[SIM] Ax=%u Ay=%u\n", ax, ay);
      }
    }
#endif
    if (conectado) {
      simMontaPacote(pkt);
      SIM_SERIAL.write(pkt, 4);
    }
    vTaskDelay(pdMS_TO_TICKS(SIM_PERIODO_MS));
  }
}

// ---- API publica -----------------------------------------------------------------
static void simControleInit() {
  const uint8_t entradas[] = { SIM_PIN_X, SIM_PIN_Y, SIM_PIN_B, SIM_PIN_A,
                               SIM_PIN_L, SIM_PIN_R, SIM_PIN_START, SIM_PIN_BT };
  for (uint8_t i = 0; i < sizeof(entradas); i++) pinMode(entradas[i], INPUT_PULLUP);
  SIM_SERIAL.begin(9600, SERIAL_8N1, -1, SIM_TX_PIN);  // so TX; RX = -1 (nao usado)
  xTaskCreatePinnedToCore(simTask, "simControle", 4096, NULL, 1, NULL, 0);
}
