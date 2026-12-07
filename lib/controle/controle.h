#pragma once

#include "pinos.h"

#define RX_CTRL 34                          // Pino do RX do ESP
#define LED 13                              // Pino do LED

#define CENTRO 128                          // Posição central no joystick tanto pra x quanto pra y
#define ZONA_MORTA 16                       // Zona morta do joystick pros motores nao ficarem sambando com vento que bate no controle


struct DadosControle {
    uint8_t Ax = 128;   // Aprox. o meio do joystick pra 'x'
    uint8_t Ay = 128;   // Aprox. o meio do joystick pra 'y'
    
    uint16_t velocidade_x = 0;
    uint16_t velocidade_y = 0;

    bool X = false;
    bool Y = false;
    bool B = false;
    bool A = false;
    bool L = false;
    bool R = false;

    bool start = false;
    bool bt_jst = false;

    bool conectado = false;
};

bool ctrl_coletar_dados_controle(DadosControle *controle);
void ctrl_verificar_movimento(DadosControle *controle, bool *movimentando);
void ctrl_visualizar_controle(DadosControle *controle);
void ctrl_coletar_velocidades(DadosControle *controle);