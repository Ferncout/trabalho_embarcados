// # include "MOT.h"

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

// void MOT_aplicarEstado(const int pino[4], const EstadoMotor estado){
//     digitalWrite(pino[0], estado.IN1);
//     digitalWrite(pino[1], estado.IN2);
//     digitalWrite(pino[2], estado.IN3);
//     digitalWrite(pino[3], estado.IN4);
// }

// void MOT_desligarBobinas(const int pino[4]){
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

// void MOT_darPasso(const int pino[4], uint8_t &fase, int8_t dir) {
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
//     MOT_aplicarEstado(pino, estado[fase]);
// }