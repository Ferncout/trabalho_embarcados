#pragma once

#include <Arduino.h>

// Pinos de sinal do motor da base
// É o motor responsável por girar o canhão horizontalmente
# define IN1_BASE 18 // azul
# define IN2_BASE 19 // vermelho
# define IN3_BASE 21 // verde
# define IN4_BASE 22 // preto
// alimentação vcc (+5v):       -> verde  
// alimentação gnd (0v) : GND   -> preto
const int pinos_base[4] = {IN1_BASE, IN2_BASE, IN3_BASE, IN4_BASE};

// Pinos de sinal do motor de inclinação
// É o motor responsável por girar o canhão verticalmente
# define IN1_INC 26 // azul
# define IN2_INC 25 // vermelho
# define IN3_INC 33 // verde
# define IN4_INC 32 // preto
// alimentação vcc (+5v):       -> verde  
// alimentação gnd (0v) : GND   -> preto
const int pinos_inc[4] = {IN1_INC, IN2_INC, IN3_INC, IN4_INC};

// Pinos de sinal do controle
# define LED          13 // azul
# define TX_CONTROLE  34 // vermelho
// alimentação vcc (+5v):       -> verde  
// alimentação gnd (0v) : GND   -> preto