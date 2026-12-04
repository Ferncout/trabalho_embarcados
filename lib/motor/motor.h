#pragma once

#include "../include/pinos.h"

// Criando a estrutura do motor e inicializando ele com o vetor de estado 0000 ?????
struct EstadoMotor {
    bool IN1;
    bool IN2;
    bool IN3;
    bool IN4;
};

// Criando uma variável constante do tipo EstadoMotor chamada "estado" que guarda todos os possíveis estados o motor
extern const EstadoMotor estado[4];

void aplicarEstado(const int pino[4], const EstadoMotor estado);

void desligarBobinas(const int pino[4]);

void darPasso(const int pino[4], uint8_t &fase, int8_t dir);
