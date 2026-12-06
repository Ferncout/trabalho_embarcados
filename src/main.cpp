#include <Arduino.h>
#include "MOT.h" // Biblioteca autoral responsável pela manipulação do motor
#include "controle.h" // Biblioteca autoral responsável pela manipulação do controle

// ============================================================
// TESTE TEMPORÁRIO (sem bloqueio) - substituir por timer + velocidade
// ============================================================
// Gira os dois motores bem devagar, sem delay(), e mostra a fase no monitor serial.
// Serve só para conferir a sequência de acionamento e o sentido de giro.

const uint32_t INTERVALO_TESTE_MS = 500; // 1 passo a cada 500 ms (lento, para observar)

uint8_t fase_base = 0;
uint8_t fase_inc  = 0;
uint32_t ultimoPasso = 0;

DadosControle controle;
bool movimentando = false;

void setup(){

    // Definição de Pinos do Motor da Base
    // for (int i = 0; i < 4; i++) pinMode(pinos_base[i], OUTPUT);
    pinMode(IN1_BASE, OUTPUT);
    pinMode(IN2_BASE, OUTPUT);
    pinMode(IN3_BASE, OUTPUT);
    pinMode(IN4_BASE, OUTPUT);
    
    // Definição de Pinos do Motor de Inclinação
    // for (int i = 0; i < 4; i++) pinMode(pinos_inc[i], OUTPUT);
    pinMode(IN1_INC, OUTPUT);
    pinMode(IN2_INC, OUTPUT);
    pinMode(IN3_INC, OUTPUT);
    pinMode(IN4_INC, OUTPUT);

    // Definição de pinos do controle
    pinMode(LED, OUTPUT);
    pinMode(TX_CONTROLE,  INPUT);

    // Inicialização das bobinas desligadas
    MOT_desligarBobinas(pinos_base);
    MOT_desligarBobinas(pinos_inc);

    // Iniciando o serial
    Serial.begin(115200);
}

void loop() {

    ctrl_coletar_dados_controle(&controle);
    ctrl_verificar_movimento(&controle, &movimentando);

    uint32_t agora = millis();

    if (!controle.conectado) {
        // Faz nada e desliga os motores
        MOT_desligarBobinas(pinos_base);
        MOT_desligarBobinas(pinos_inc);
    }
    
    else {
        // Faz as coisas

        uint32_t agora = millis();

        if (agora - ultimoPasso >= INTERVALO_TESTE_MS) {
            ultimoPasso = agora;

            MOT_darPasso(pinos_base, fase_base, +1);
            MOT_darPasso(pinos_inc,  fase_inc,  +1);

            Serial.printf("Base: E%d | Inclinacao: E%d\n", fase_base + 1, fase_inc + 1);
        }

        
        
    }

}
