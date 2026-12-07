# include "MOT.h"

//////////////////////////////////////
/*  DEFINIÇÃO DA TABELA DE ESTADOS  */
/*  EXPLICAÇÃO: 
    Criamos um vetor chamado tabelaEstados. 
    Esse vetor possui 4 posições, em que cada posição abriga um estado e
    cada estado é uma estrutura composta por IN1, IN2, IN3, IN4, preenchidos com os valores
    que representam os respectivos estados que o motor pode assumir

    Foi utilizado o static aqui porque essa variável de intervalo será usada SOMENTE neste arquivo e não será
    necessária a sua presença explícita na main.cpp

    O mesmo vale para todo o resto com static também */
static const EstadoMotor tabelaEstados[4] = {
    {  1,   1,   0,   0}, // E1
    {  0,   1,   1,   0}, // E2
    {  0,   0,   1,   1}, // E3
    {  1,   0,   0,   1}, // E4
 // {IN1, IN2, IN3, IN4}, respectivamente
};

////////////////////////////////
/*  DEFINIÇÃO DA VELOCIDADE   */
/*  EXPLICAÇÃO:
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
    velocidade (p/s):   83  111  143  200  250  333  500    */

static const uint8_t INTERVALO_FAIXA[8] = {0, 12, 9, 7, 5, 4, 3, 2}; 

///////////////////////////////
/*  DEFINIÇÃO DOS MOTORES   */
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

///////////////////////////
/*  FUNÇÕES IRAM_ATTR   */
/*  EXPLICAÇÃO:
    - Quem está alterando a variável msTimer é a interrupção e quem lê vai ser o loop() na main
    - O compilador só enxerga alterações feitas dentro do próprio código, e ignora o que ocorre 
    pelas interrupções (no caso, o compilador não sabe que a função roda sozinha). Como o msTimer 
    é alterado por uma interrupção, o compilador não vê essa alteração, salva num registrador que 
    msTimer = 0 e nunca mais a atualiza
    - Então utilizamos o volatile para avisar ao compilador de que essa informação deve ser constantemente checada, porque ela ESTÁ  sendo alterada, só não pelo código principal

    - Temos portanto uma função de interrupção que tem por objetivo contas os ms passados desde que o esp ligou */




// 1. Função que altera o estado, mudando diretamente como os pinos do motor são energizados
static void IRAM_ATTR aplicarEstado(const int pino[4], const EstadoMotor estado){
    digitalWrite(pino[0], estado.IN1);
    digitalWrite(pino[1], estado.IN2);
    digitalWrite(pino[2], estado.IN3);
    digitalWrite(pino[3], estado.IN4);
}

// 2. Encerra o funcionamento do motor tirando a alimentação das bobinas
static void IRAM_ATTR desligarBobinas(Motor &m){
    for (int i = 0; i < 4; i++) digitalWrite(m.pinos[i], LOW);
    m.bobinasLigadas = false;
}

// 3. Faz o motor realizar um passo positivo ou negativo a partir da troca entre estados e anota a posição do canhão 
static void IRAM_ATTR darPasso(Motor &m){
    /* LÓGICA DOS PASSOS
        EXPLICAÇÃO:
        m.estado representa os estados E1, E2, E3 e E4
        Direção positiva:
            Ao fazermos m.estado + 1, estamos avançando nos estados. Entretanto, somar indefinidamente dessa forma
            faz com que os valores passem de 4. Para tornar cíclico, fazemos um % 4, que retorna o resto da divisão por 4
            Quando o somatório chega em 5 (que seria o E1 do novo ciclo), temos que 5 % 4 = 1. Continuando, temos que 6 % 4 = 2 e por aí vai
        Direção negativa:
            Não podemos fazer m.estado - 1 quando estamos no E1, porque isso retornaria -1, que não é um valor válido na tabela e também
            faz com que -1 % 4 dê erro. Portanto somamos + 3, pois nesse caminhar cíclico, andar uma casa para trás é o mesmo que andar 3 para frente
            Então se estou no Estado E1, ao somar 3, vou para o E4. Se estou no E4 e faço +3, vou para o E3 e por aí vai.
            A lógica de dividir por 4 é a mesma da direção positiva         */
    if   (m.dir > 0)  m.estado = (m.estado + 1) % 4;
    else              m.estado = (m.estado + 3) % 4;

    /*  LÓGICA DA POSIÇÃO
        EXPLICAÇÃO:
        - Somamos a direção na posição. Se vamos para frente, pegamos a posição atual e fazemos +1. Se vamos para trás, fazemos -1
        - Depois de determinar a posição, aplicamos o estado ligando as bobinas para o respectivo estado e anotamos que as bobinas estão ligadas
        - O bobinasLigadas serve para que no código possamos saber quando desligar a bobina, já que a partir de 1s de inatividade, devemos
        desligar elas pra evitar desgaste do motor          */
    m.posicao += m.dir;
    aplicarEstado(m.pinos, tabelaEstados[m.estado]);
    m.bobinasLigadas = true;
    m.ultimoPasso = msTimer;
}

// 4. Verifica as condições de parada e de movimento do motor
static void IRAM_ATTR atualizarMotor(Motor &m){
    uint32_t agora = msTimer;   // Recebe o valor guardado em msTimer em que a interrupção MOT_isr tem guardado o tempo

    /*  IDEIA:
        O canhão estará na posição de limite se cumprir os seguintes requisitos:
        1. No contexto em que se move pra frente, se a posição atual for maior ou igual ao limite superior
        2. No contexto em que se move para trás, se a posição atual for menor ou igual o limite inferior    */
    bool noLimite = (m.dir > 0 && m.posicao >= m.limMax) || 
                    (m.dir < 0 && m.posicao <= m.limMin);
    
    /*  IDEIA:
        Objetivo:
            Verificar as condições de parada e de movimento do canhão
        Descrição dos ifs:
            1. Se a direção for diferente de 0 (está em movimento) e não estiver no limite, verificamos
            se o tempo entre o agora e o último passo é maior ou igual ao intervalo atual (no caso, 
            averiguamos se já é o momento de dar o próximo passo)
                a) Se sim, damos um passo. Dentro desse mesmo contexto,
                    I) Se estiver em movimento automático e chegarmos na posição alvo, paramos o movimento
            2. Já no contexto em que o canhão esteja parado ou no limite de movimento,
                a) Se o canhão estiver com as bobinas ligadas e o tempo desde o último passo for maior ou 
                igual ao timeout (definido como 1s de inatividade), desligamos as bobinas       */
    if (m.dir != 0 && !noLimite){
        if (agora - m.ultimoPasso >= m.intervalo){
            darPasso(m);
            if (m.indoParaAlvo && m.posicao == m.alvo) {
                m.dir = 0;
                m.indoParaAlvo = false;
            }
        }
    }
    else if (m.bobinasLigadas && agora - m.ultimoPasso >= MOT_TIMEOUT_BOBINAS_MS){
        desligarBobinas(m);
    }
}

// 5. Contador de ms (como um millis) e executor da atualização do motor
static volatile uint32_t msTimer = 0;
static void IRAM_ATTR MOT_isr() {
    msTimer++;
    atualizarMotor(motorBase);
    atualizarMotor(motorInc);
}

///////////////////////////////////
/*  MOVIMENTO MANUAL DO CANHÃO   */


