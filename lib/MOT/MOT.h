# pragma once

# include "../include/pinos.h"

/*  FUNCIONAMENTO
    Um motor de passo anda um passo a cada comando. A velocidade é definida pelo intervalo (em ms) entre passos:
    quanto menor o intervalo, mais rápido o motor gira.
    Um timer de hardware dispara uma interrupção a cada 1 ms. A cada disparo, ela soma 1 em msTimer e, para cada
    motor, confere se já passou o intervalo desde o último passo. Se já, realiza um passo.
    Cada motor guarda o instante do último passo (ultimoPasso) e o intervalo entre passos (intervalo).
    O loop() não dá passos: ele só PREPARA o movimento (dir, intervalo, alvo) por meio das funções MOT_*,
    e quem executa é a interrupção.
    Mais detalhes no arquivo .cpp.
*/

///////////////////////
/*  DEFINIÇÃO DE PASSOS DE UMA VOLTA PARA O MODO DO MOTOR    */
# define MOT_PASSOS_VOLTA       2048 // Quantos passos necessários para dar uma volta completa no modo passo completo


///////////////////////
/*  TEMPORIZADORES  */
# define MOT_TIMEOUT_BOBINAS_MS 1000 // Tempo parado até desligar as bobinas (se parado por 1s, desliga para não esquentar)
# define MOT_INTERVALO_AUTO_MS     4 // Define um intervalo de 4ms para os movimentos automáticos (não gerados diretamente pelo joystick)
# define MOT_PRECISAO_FATOR        5 // Para o modo de precisão, multiplicamos o intervalo por 5, o que mantém a velocidade em 20% da original 


///////////////////////
/*  LIMITES DE POSIÇÃO    */
/*  IDEIA:
    Provisoriamente, temos um giro máximo de 180°: 
    MOT_INC:  +90 para cima,    -90 para baixo
    MOT_BASE: +90 pra esquerda, -90 pra direita
    OBS.: 512 passos -> 90° de giro     */
# define MOT_BASE_MIN         (-512)
# define MOT_BASE_MAX         ( 512)
# define MOT_INC_MIN          (-512)
# define MOT_INC_MAX          ( 512)


///////////////////////
/*  ESTRUTURAS NECESSÁRIAS PARA A MANIPULAÇÃO DOS MOTORES   */
// Representa um estado Ex conforme a tabela:
/*  TABELA
    SEQUENCIA DE ACIONAMENTO DO MOTOR NO MODO PASSO COMPLETO
    ESTADO IN1 IN2 IN3 IN4
    E1      1   1   0   0
    E2      0   1   1   0
    E3      0   0   1   1
    E4      1   0   0   1       */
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
    volatile int8_t dir;           // Indica a direção do movimento: +1, -1 ou 0 (parado)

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
    /*  EXPLICAÇÃO:
        Sobre bool valida:
        Diferencia a situação "posição 0,0 gravada" da situação "nada nunca foi gravado"
        Nesse contexto, apertar X faria o botão ir para o centro mesmo sem ter nada salvo antes
        Essa variável impossibilita o funcionamento do botão X caso nada tenha sido gravado ainda

        Sobre o tipo das variaveis base e inc:
        Como são passos acumulados, eles podem adquirir valores negativos ou positivos e o seu somatório
        pode ultrapassar os limites de um int8_t ou int16_t     */
};

///////////////////////
/*  DECLARAÇÃO DOS MOTORES   */
/*  EXPLICAÇÃO
    - Aqui apenas fazemos uma declaração, e não a definição propriamente dita dos motores
    - É como a declaração das funções no .h que serão usadas no .cpp, mas para variáveis 
    - Neste caso, motorBase e motorInc são declarados aqui (com extern) e definidos no .cpp. Assim, a main
    só precisa incluir este .h para usá-los, sem declará-los nem defini-los de novo      */
extern Motor motorBase;
extern Motor motorInc;


///////////////////////
/*  DECLARAÇÃO DAS FUNÇÕES  */
// Inicialização e encerramento                                       ///////////////
void MOT_iniciar();                                                   // - Inicializa o canhão. Deve ser chamado no setup
void MOT_parar();                                                     // - Encerra o canhão parando com o movimento e desligando as bobinas

// Movimento manual (joystick)                                        ///////////////
void MOT_mover(Motor &m, int8_t velocidade, bool precisao);           // - Prepara o motor com as informações que vêm do joystick

// Referentes ao movimento automático                                 ///////////////
void MOT_salvarPosicao(PosicaoSalva &slot);                           // - Coloca na struct os passos para base e inclinação
void MOT_irParaPosicaoSalva(const PosicaoSalva &slot);                // - Leva os eixos para a posição que está na struct PosicaoSalva
void MOT_retornarCentro();                                            // - Função do botão B, de voltar o canhão para o meio

// Funções auxiliares para o movimento automático                     ///////////////
void MOT_moverEixosJuntos(int32_t alvoBase, int32_t alvoInc);         // - Leva ambos os eixos ao destino ao mesmo tempo (chegam juntos)
void MOT_moverUmEixo(Motor &m, int32_t alvo, uint16_t intervalo);     // - Leva um único eixo até o alvo, com o intervalo dado

// Consulta de alguns status do motor                                 ///////////////
bool MOT_chegou(const Motor &m);                                      // - Se torna true quando o motor já não está mais em movimento automático (quer dizer que chegou em seu destino)
float MOT_graus(const  Motor &m);                                     // - Retorna a posição em graus em relação a seu estado inicial
/*
    - Algumas dessas funções passam variáveis "por referência" (usando o &), para que sejam lidos e/ou alterados
    seus próprios valores originais, e não uma variável local nova criada pela função
*/