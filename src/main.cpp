#include <Arduino.h>
#include "motor.h"
#include "pinos.h"

// ============================================================
// TESTE TEMPORÁRIO (sem bloqueio) - substituir por timer + velocidade
// ============================================================
// Gira os dois motores bem devagar, sem delay(), e mostra a fase no monitor serial.
// Serve só para conferir a sequência de acionamento e o sentido de giro.

const uint32_t INTERVALO_TESTE_MS = 500; // 1 passo a cada 500 ms (lento, para observar)

uint8_t fase_base = 0;
uint8_t fase_inc  = 0;
uint32_t ultimoPasso = 0;


void setup(){
    // Definição de Pinos do Motor da Base
    pinMode(IN1_BASE, OUTPUT);
    pinMode(IN2_BASE, OUTPUT);
    pinMode(IN3_BASE, OUTPUT);
    pinMode(IN4_BASE, OUTPUT);

    // Definição de Pinos do Motor de Inclinação
    pinMode(IN1_INC, OUTPUT);
    pinMode(IN2_INC, OUTPUT);
    pinMode(IN3_INC, OUTPUT);
    pinMode(IN4_INC, OUTPUT);

    // Definição de pinos do controle
    pinMode(LED, OUTPUT);
    pinMode(TX_CONTROLE,  INPUT);

    // Inicialização das bobinas desligadas
    desligarBobinas(pinos_base);
    desligarBobinas(pinos_inc);

    // Iniciando o serial
    Serial.begin(115200);
}

void loop() {
    uint32_t agora = millis();

    if (agora - ultimoPasso >= INTERVALO_TESTE_MS) {
        ultimoPasso = agora;

        darPasso(pinos_base, fase_base, +1);
        darPasso(pinos_inc,  fase_inc,  +1);

        Serial.printf("Base: E%d | Inclinacao: E%d\n", fase_base + 1, fase_inc + 1);
    }
}
