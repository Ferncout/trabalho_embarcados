# pragma once

# include "../include/pinos.h"

/* TEM QUE ATUALIZAR essa EXPLICAÇÃO
    Um motor de passo anda um passo a cada comando. A velocidade é definida pelo intervalo entre comandos.
    Um timer de Hardware "bate" a cada 1ms e soma 1 em msTimer
    Cada motor gaurda o instante do último passo e o INTERVALO entre passos
    A cada volta do loop(), o MOT_atualizar olha se já passou o intervalo
    Se já, realiza um passo.
    Quanto menor o intervalo, mais rápido o motor gira

*/

///////////////////////
/*  DEFINIÇÃO DE PASSOS DE UMA VOLTA PARA O MODO DO MOTOR    */
# define MOT_PASSOS_VOLTA       2048 // Quantos passos necessários para dar uma volta completa no modo de volta completa


///////////////////////
/*  TEMPORIZADORES  */
# define MOT_TIMEOUT_BOBINAS_MS 1000 // Tempo limite de resposta para o movimento (se parado por 1s, desliga as bobinas)
# define MOT_INTERVALO_AUTO_MS     4 // Define um intervalo de 4ms para os movimentos automáticos (não gerados diretamente pelo joystick)
# define MOT_PRECISAO_FATOR        5 // Para o modo de precisão, multiplicamos o intervalo por 5, o que mantem a velocida em 20% da original 


///////////////////////
/*  LIMITES DE POSIÇÃO    */
/*  Provisoriamente, temos um giro máximo de 180°: 
    MOT_INC:  +90 para cima,    -90 para baixo
    MOT_BASE: +90 pra esquerda, -90 pra direita
    OBS.: 512 passos -> 90° de giro
*/
# define MOT_BASE_MIN         (-512)
# define MOT_BASE_MAX         ( 512)
# define MOT_INC_MIN          (-512)
# define MOT_INC_MAX          ( 512)


///////////////////////
/*  ESTRUTURAS NECESSÁRIAS PARA A MANIPULAÇÃO DOS MOTORES   */
// Representa um estado Ex conforme a tabela:
/*
    SEQUENCIA DE ACIONAMENTO DO MOTOR NO MODO PASSO COMPLETO
    ESTADO IN1 IN2 IN3 IN4
    E1      1   1   0   0
    E2      0   1   1   0
    E3      0   0   1   1
    E4      1   0   0   1
*/
struct EstadoMotor {
    bool IN1;
    bool IN2;
    bool IN3;
    bool IN4;
};

// Cria uma espécie de "objeto motor" que pode ser reutilizado tanto pro de inclinação quanto pro da base
// É responsável por guardar todas as informações úteis do motor
struct Motor {
    const int* pinos;     // Guarda a posição de memória do vetor de pinos do motor
    int32_t limMin;       // Limite inferior em passos
    int32_t limMax;       // Limite superior em passos

    volatile int32_t posicao;      // Indica quantos passos foram dados desde a referência
    volatile uint8_t estado;       // Indica em qual estado o motor está
    volatile int8_t dir;           // Indica qual a direção do movimento (+1 ou -1)

    volatile int32_t alvo;         // Para qual ponto o canhão deve ir em caso de movimento automático
    volatile uint32_t ultimoPasso; // Qual o instante (em ms) do último passo
    volatile uint16_t intervalo;   // Tempo (em ms) entre um passo e outro. Quanto menor, mais rápido

    volatile bool indoParaAlvo;    // Informa se o motor está em movimento automático
    volatile bool bobinasLigadas;  // Indica o estado de energia das bobinas

    // O uso do volatile é melhor explicado no arquivo .cpp do motor
};

// Salva as informações de posição 
struct PosicaoSalva {
    int32_t base; // Posição do motor da base (em passos)
    int32_t inc;  // Posição do motor de inclinação (em passos)
    bool  valida; // Diz se já houve uma posição gravada antes
    /*
        Sobre bool valida:
        Diferencia a situação "posição 0,0 gravada" da situação "nada nunca foi gravado"
        Nesse contexto, apertar X faria o botão ir para o centro mesmo sem ter nada salvo antes
        Essa variável impossibilita o funcionamento do botão X caso nada tenha sido gravado ainda

        Sobre o tipo das variaveis base e inc:
        Como são passos acumulados, eles podem adquirir valores negativous ou positivos e o seu somatório
        pode ultrapassar os limites de um int8_t ou int16_t
    */
};

///////////////////////
/*  DECLARAÇÃO DOS MOTORES   */
/*
    - Aqui apenas fazemos uma declaração, e não a definição propriamente dita dos motores
    - É como a declaração das funções no .h que serão usadas no .cpp, mas para variáveis 
    - Neste caso, estamos criando structs Motor que serão/poderão ser usadas na main sem a 
    necessidade de declarar e definir elas na main, porque elas já terão sido declaradas e 
    definidas no .h e no .cpp, respectivamente
*/
extern Motor motorBase;
extern Motor motorInc;


///////////////////////
/*  DECLARAÇÃO DAS FUNÇÕES  */
// Inicialização e encerramento                                       ///////////////
void MOT_iniciar();                                                   // - Inicializa o canhão
void MOT_parar();                                                     // - Encerra o canhão parando com o movimento e desligando as bobinas

// Efetivação dos passos                                              ///////////////
//void MOT_atualizar();                                                 // - Efetiva os passos que estiverem
void MOT_mover(Motor &m, int8_t velocidade, bool precisao);           // - Prepara o motor com as informações que vem do joystick

// Referentes ao movimento automático                                 ///////////////
void MOT_salvarPosicao(PosicaoSalva &slot);                           // - Coloca na struct os passos para base e inclinação
void MOT_irParaPosicaoSalva(const PosicaoSalva &slot);                // - Leva os eixos para a posição que está na struct PosicaoSalva
void MOT_retornarCentro();                                            // - Função do botão B, de voltar o canhão para o meio

// Funções auxiliares para o movimento automático                     ///////////////
void MOT_moverEixosJuntos(int32_t alvoBase, int32_t alvoInc);         // - Realiza o movimento de ambos os eixos simultaneamente
void MOT_moverUmEixo(Motor &m, int32_t alvo, uint16_t intervalo);     // - Move somente um eixo por vez

// Consulta de alguns status do motor                                 ///////////////
bool MOT_chegou(const Motor &m);                                      // - Se torna true quando o motor já não está mais em movimento automático (quer dizer que chegou em seu destino)
float MOT_graus(const  Motor &m);                                      // - Retorna a posição em graus em relação a seu estado inicial
/*
    - Algumas dessas funções passam variáveis "por referência" (usando o &), para que sejam lidos e/ou alterados
    seus próprios valores originais, e não uma variável local nova criada pela função
*/



/* FUNÇÕES ANTIGAS  */
// void MOT_aplicarEstado(const int pino[4], const EstadoMotor estado);
// void MOT_desligarBobinas(const int pino[4]);
// void MOT_darPasso(const int pino[4], uint8_t &fase, int8_t dir);
