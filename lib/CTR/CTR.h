#pragma once

#include "pinos.h"

#define CENTRO 128                          // Posição central no joystick tanto pra x quanto pra y
#define ZONA_MORTA 16                       // Zona morta do joystick pros motores nao ficarem sambando com vento que bate no controle


struct DadosControle {
    uint8_t Ax = 128;   // Aprox. o meio do joystick pra 'x'
    uint8_t Ay = 128;   // Aprox. o meio do joystick pra 'y'
    
    int8_t velocidade_x = 0;
    int8_t velocidade_y = 0;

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

extern DadosControle controle;
extern bool movimentando;
extern uint32_t pacotesValidos = 0;            // Quantos pacotes completos foram recebidos
extern uint32_t bytesDescartados = 0;          // Quantos bytes foram descartados na leitura


bool CTR_coletar_dados_controle(DadosControle &controle);
void CTR_verificar_movimento(DadosControle &controle, bool &movimentando);
void CTR_visualizar_controle(DadosControle &controle);
void CTR_coletar_velocidades(DadosControle &controle);

void CRT_iniciar_controle();