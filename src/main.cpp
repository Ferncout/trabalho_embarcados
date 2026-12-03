#include <Arduino.h>

// Pinos de sinal do motor da base
// É o motor responsável por girar o canhão horizontalmente
# define IN1_BASE 18 // azul
# define IN2_BASE 19 // vermelho
# define IN3_BASE 21 // verde
# define IN4_BASE 22 // preto
// alimentação vcc (+5v):       -> verde  
// alimentação gnd (0v) : GND   -> preto

// Pinos de sinal do motor de inclinação
// É o motor responsável por girar o canhão verticalmente
# define IN1_INC 26 // azul
# define IN2_INC 25 // vermelho
# define IN3_INC 33 // verde
# define IN4_INC 32 // preto
// alimentação vcc (+5v):       -> verde  
// alimentação gnd (0v) : GND   -> preto

// Pinos de sinal do controle
# define LED 13 // azul
# define TX  34 // vermelho
// alimentação vcc (+5v):       -> verde  
// alimentação gnd (0v) : GND   -> preto

// Criando a estrutura do motor e inicializando ele com o vetor de estado 0000 ?????
struct EstadoMotor {
    bool IN1;
    bool IN2;
    bool IN3;
    bool IN4;
};

/*
SEQUENCIA DE ACIONAMENTO DO MOTOR NO MODO PASSO COMPLETO
ESTADO IN1 IN2 IN3 IN4
E1      1   1   0   0
E2      0   1   1   0
E3      0   0   1   1
E4      1   0   0   1
*/

// Criando uma variável constante do tipo EstadoMotor chamada "estado" que guarda todos os possíveis estados o motor
const EstadoMotor estado[4] = {
    {1, 1, 0, 0}, // E1 -> estado[0] -> IN1 = 1; IN2 = 1; IN3 = 0; IN4 = 0
    {0, 1, 1, 0}, // E2 -> estado[1] -> IN1 = 0; IN2 = 1; IN3 = 1; IN4 = 0
    {0, 0, 1, 1}, // E3 -> estado[2] -> IN1 = 0; IN2 = 0; IN3 = 1; IN4 = 0
    {1, 0, 0, 1}, // E4 -> estado[3] -> IN1 = 1; IN2 = 0; IN3 = 0; IN4 = 1
};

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
    pinMode(LED, INPUT);
    pinMode(TX,  INPUT);

}
