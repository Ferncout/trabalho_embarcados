// #include <Arduino.h>

// // Pinos de sinal do motor da base
// // É o motor responsável por girar o canhão horizontalmente
// # define IN1_BASE 18 // azul
// # define IN2_BASE 19 // vermelho
// # define IN3_BASE 21 // verde
// # define IN4_BASE 22 // preto
// // alimentação vcc (+5v):       -> verde  
// // alimentação gnd (0v) : GND   -> preto
// const int pinos_base[4] = {IN1_BASE, IN2_BASE, IN3_BASE, IN4_BASE};

// // Pinos de sinal do motor de inclinação
// // É o motor responsável por girar o canhão verticalmente
// # define IN1_INC 26 // azul
// # define IN2_INC 25 // vermelho
// # define IN3_INC 33 // verde
// # define IN4_INC 32 // preto
// // alimentação vcc (+5v):       -> verde  
// // alimentação gnd (0v) : GND   -> preto
// const int pinos_inc[4] = {IN1_INC, IN2_INC, IN3_INC, IN4_INC};

// // Pinos de sinal do controle
// # define LED          13 // azul
// # define TX_CONTROLE  34 // vermelho
// // alimentação vcc (+5v):       -> verde  
// // alimentação gnd (0v) : GND   -> preto

// // Criando a estrutura do motor e inicializando ele com o vetor de estado 0000 ?????
// struct EstadoMotor {
//     bool IN1;
//     bool IN2;
//     bool IN3;
//     bool IN4;
// };

// /*
// SEQUENCIA DE ACIONAMENTO DO MOTOR NO MODO PASSO COMPLETO
// ESTADO IN1 IN2 IN3 IN4
// E1      1   1   0   0
// E2      0   1   1   0
// E3      0   0   1   1
// E4      1   0   0   1
// */

// // Criando uma variável constante do tipo EstadoMotor chamada "estado" que guarda todos os possíveis estados o motor
// const EstadoMotor estado[4] = {
//     {1, 1, 0, 0}, // E1 -> estado[0] -> IN1 = 1; IN2 = 1; IN3 = 0; IN4 = 0
//     {0, 1, 1, 0}, // E2 -> estado[1] -> IN1 = 0; IN2 = 1; IN3 = 1; IN4 = 0
//     {0, 0, 1, 1}, // E3 -> estado[2] -> IN1 = 0; IN2 = 0; IN3 = 1; IN4 = 0
//     {1, 0, 0, 1}, // E4 -> estado[3] -> IN1 = 1; IN2 = 0; IN3 = 0; IN4 = 1
// };

// void aplicarEstado(const int pino[4], const EstadoMotor estado){
//     digitalWrite(pino[0], estado.IN1);
//     digitalWrite(pino[1], estado.IN2);
//     digitalWrite(pino[2], estado.IN3);
//     digitalWrite(pino[3], estado.IN4);
// }

// void desligarBobinas(const int pino[4]){
//     for (int i = 0; i < 4; i++){
//         digitalWrite(pino[i], LOW);
//     }
// }

// /*
// O motor realiza 2048 passos por volta no modo de passo completo
// Então uma volta completa de 360° é divido pem 2048 passos
// Isso nos concede que cada passo possui um ângulo de deslocamento de 360/2048 = 0,176°

// Ir para frente ou para tras depende se fazemos E1 E2 E3... ou E3, E2, E1...
// Então além de definirmos os estados, definimos a direção do passo
// Podemos fazer um dir = +1 para ir no sentido horário e dir = -1 para o sentido antihorário, por exemplo. Por enquanto vai ser sentido A e B
// */

// // Variaveis pra guardar o último estado Ex do motor
// uint8_t fase_base = 0;
// uint8_t fase_inc  = 0;
// uint32_t ultimoPasso = 0;

// void darPasso(const int pino[4], uint8_t &fase, int8_t dir) {
//     if (dir > 0) {
//         // Para frente: E1 -> E2 -> E3 -> E4 -> E1
//         if (fase >= 3) {
//             fase = 0;      // depois de E4, volta para E1
//         } else {
//             fase++;
//         }
//     } else {
//         // Para trás: E4 -> E3 -> E2 -> E1 -> E4
//         if (fase == 0) {
//             fase = 3;      // antes de E1, vai para E4
//         } else {
//             fase--;
//         }
//     }
//     aplicarEstado(pino, estado[fase]);
// }

// void aplicarVoltaCompleta(const int pino[4]){
//     for (int i = 0; i < 2048; i++){
//         aplicarEstado(pino, estado[i % 4]);
//     }
//     // i % retorda or esto da divisão por 4
//     // se i = 0, sobra 0, se i = 1, resta 1 e por ai vai
//     // isso faz o estado ciclar entre 0 e 4
// }

// /*
// A velocidade do motor é definida pelo intervalo entre os comandos enviados pro motor
// Se rápido, o motor perde passos ou vibra sem girar
// */


// void setup(){
//     // Definição de Pinos do Motor da Base
//     pinMode(IN1_BASE, OUTPUT);
//     pinMode(IN2_BASE, OUTPUT);
//     pinMode(IN3_BASE, OUTPUT);
//     pinMode(IN4_BASE, OUTPUT);

//     // Definição de Pinos do Motor de Inclinação
//     pinMode(IN1_INC, OUTPUT);
//     pinMode(IN2_INC, OUTPUT);
//     pinMode(IN3_INC, OUTPUT);
//     pinMode(IN4_INC, OUTPUT);

//     // Definição de pinos do controle
//     pinMode(LED, OUTPUT);
//     pinMode(TX_CONTROLE,  INPUT);

//     // Inicialização das bobinas desligadas
//     desligarBobinas(pinos_base);
//     desligarBobinas(pinos_inc);

//     // Iniciando o serial
//     Serial.begin(115200);

// }
