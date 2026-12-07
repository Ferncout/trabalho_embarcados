# include "MOT.h"

static const EstadoMotor tabelaEstados[4] = {
    {1, 1, 0, 0}, // E1
    {0, 1, 1, 0}, // E2
    {0, 0, 1, 1}, // E3
    {1, 0, 0, 1}, // E4
};

/*  DEFINIÇÃO DA VELOCIDADE   */
/*
    TEORIA:
    - Como mencionado no arquivo .h, a velocidade se dá pelo intervalo (em ms) entre os passos
    - Menor intervalo -> mais rápido o motor gira
    - O controle entrega a velocidade em inteiros escalares de -7 a +7, onde o sinal indica o sentido
    e o módulo indica a intensidade da velocidade. Dessa forma temos 8 faixas de velocidade (contando com
    a zona morta) tanto para mais, quanto para menos
    - Foi estabelecido inicialmente uma velocidade máxima de 500 passos por segundo (p/s). Temos, portanto 1/500 = 2ms por passo
    - Os outros valores do intervalo foram deliberadamente definidos visando uma mudança mais suave na intensidade da velocidade

    Dessa forma,

    faixa:               1    2    3    4    5    6    7
    intervalo (ms):     12    9    7    5    4    3    2
    velocidade (p/s):   83  111  143  200  250  333  500
*/

static const uint8_t INTERVALO_FAIXA[8] = {0, 12, 9, 7, 5, 4, 3, 2}; 

Motor motorBase = {
    pinos_base,
    MOT_BASE_MIN,
    MOT_BASE_MAX,
    0, 0, 0, 0, 0, 0,
    false, false
};

Motor motorInc = {
    pinos_inc,
    MOT_INC_MIN,
    MOT_INC_MAX,
    0, 0, 0, 0, 0, 0,
    false, false
};