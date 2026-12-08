# include "MOT.h"

//////////////////////////////////////
/*  DEFINIÇÃO DA TABELA DE ESTADOS  */
/*  EXPLICAÇÃO: 
    Criamos um vetor chamado tabelaEstados. 
    Esse vetor possui 4 posições, em que cada posição abriga um estado e
    cada estado é uma estrutura composta por IN1, IN2, IN3, IN4, preenchidos com os valores
    que representam os respectivos estados que o motor pode assumir

    Foi utilizado o static aqui porque essa tabela será usada SOMENTE neste arquivo e não será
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
    - IRAM_ATTR coloca a função na RAM interna (e não na flash), porque funções chamadas por uma interrupção precisam estar
    sempre acessíveis. O mesmo vale para o DRAM_ATTR usado na tabela de estados, que também é lida dentro da interrupção
    - O compilador só enxerga alterações feitas dentro do fluxo normal do código, e ignora o que ocorre
    pelas interrupções (ele não sabe que a função roda sozinha). Por isso, os campos do Motor que são alterados por um lado
    e lidos pelo outro (o loop() escreve dir, alvo e intervalo; a interrupção escreve posicao e indoParaAlvo) são volatile:
    avisamos ao compilador que esses valores podem mudar por fora e devem ser relidos sempre
    - msTimer é alterado e lido apenas pela interrupção, e conta os ms passados desde que o timer foi ligado */


static volatile uint32_t msTimer = 0;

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
        m.estado guarda o índice do estado na tabela: 0 = E1, 1 = E2, 2 = E3 e 3 = E4
        Direção positiva:
            Ao fazermos m.estado + 1, estamos avançando nos estados. Entretanto, somar indefinidamente dessa forma
            faz com que os valores passem de 4. Para tornar cíclico, fazemos um % 4, que retorna o resto da divisão por 4
            Quando estamos no E4 (índice 3), 3 + 1 = 4 e 4 % 4 = 0, voltando ao E1. Continuando, temos que 5 % 4 = 1 (E2) e por aí vai
        Direção negativa:
            Não podemos fazer m.estado - 1 quando estamos no E1, porque isso daria -1 (como estado é uint8_t, viraria 255), que não é um índice válido na tabela.
            Portanto somamos + 3, pois nesse caminhar cíclico, andar uma casa para trás é o mesmo que andar 3 para frente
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
static void IRAM_ATTR MOT_isr() {
    msTimer++;
    atualizarMotor(motorBase);
    atualizarMotor(motorInc);
}


/**/


///////////////////////////////////
/*  INICIALIZAÇÃO DO CANHÃO     */
// 1. Inicialização de ambos os motores com as bobinas desligadas (chamar no setup) com inicialização do timer incluso
void MOT_iniciar(){
    for (int i = 0; i < 4; i++){
        // Define os pinos de base e inclinação como saída
        pinMode(pinos_base[i], OUTPUT); 
        pinMode(pinos_inc[i],  OUTPUT); 
        // Inicializa os pinos de base e inclinação desligados
        digitalWrite(pinos_base[i], LOW);
        digitalWrite(pinos_inc[i], LOW);
    }

    /* EXPLICAÇÃO:
        Ao que tudo indica, a API que lida com o timer mudou entre as versões 2.x e 3.x
        Como não tenho certeza de qual versão estamos usando atualmente, embora aparenta ser o 2.x
        de acordo com as referências que a Thais colocou no arquivo, deixo reservado
        essas duas condicionais que, antes mesmo da compilação, escolhe qual versão utilizar
        logo após verificar qual a versão utilizada

        O #if verifica se a versão está definida e se esta versão é maior ou igual a versão 3
        - Neste bloco condicional, criamos um timer de harware que conta numa frequencia de 1MHz
        (o equivalente a 1 ciclo a cada 1 microssegundo). Nesse ponto apenas definimos a "velocidade do clock"
        - Depois ligamos esse timer a nossa função MOT_isr, então sempre que o alarme for disparado, 
        o processador pausa seja lá o que for que esteja fazendo e executa essa função imediatamente
        - Por fim definimos o temporizador, onde assim que o contador atingir 1000 microssegundos (1ms),
        disparamos o alarme. O "true" indica que é pra reiniciar a contagem sozinho (autoreload) e o 0
        define que não há limite de repetições
        
        No #else temos como isso era feito nas versões anteriores da API do esp
        - Pra definir o timer, fazemos o timer begin selecionando o temporizador 0 e dividindo o clock
        de base do esp32 (80MHz) por 80 para obtermos a mesma frequência de antes, 1MHz. O true indica
        que a contagem segue me ordem crescente
        - Depois linkamos nossa função a esse timer pelo timerAttachInterrupt. O true aqui serve pra indicar
        o disparo por borda (edge)
        - O timerAlarmWrite tem quase o mesmo efeito do timerAlarm, configurando o disparo para 1 ms com autoreload
        - Por fim ativamos o timer com o timerAlarmEnable       */
    #if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
        hw_timer_t *timer = timerBegin(1000000);        // contador a 1 MHz (1 us por contagem)
        timerAttachInterrupt(timer, &MOT_isr);
        timerAlarm(timer, 1000, true, 0);               // 1000 us = 1 ms, recarrega sozinho
    #else
        hw_timer_t *timer = timerBegin(0, 80, true);    // 80 MHz / 80 = 1 MHz (1 us por contagem)
        timerAttachInterrupt(timer, &MOT_isr, true);
        timerAlarmWrite(timer, 1000, true);             // 1000 us = 1 ms, recarrega sozinho
        timerAlarmEnable(timer);
    #endif
}


///////////////////////////////////
/*  MOVIMENTO MANUAL DO CANHÃO   */
// 1. Preenche os atributos de movimento do motor selecionado
void MOT_mover(Motor &m, int8_t velocidade, bool precisao){
    /*  IDEIA:
        Se quando a função for chamada a velocidade for nula, não há movimento no canhão,
        então ele não aponta para nenhuma direção e nem está indo para lugar nenhum
        */
    if (velocidade == 0){
        m.dir = 0;
        m.indoParaAlvo = false;
        return;
    }

    /*  IDEIA:
        - Criamos uma variável local chamada faixa para armazenar o módulo da velocidade
        - Como a nossa tabela INTERVALO_FAIXA só varia de 0 a 7 (sem sinal), utilizamos
        o operador ternário para colocar no vetor apenas valores positivos (se for negativo,
        colocamos -velocidade, que fica positivo; se velocidade for positivo, entra como está)
        - Se o modo de precisão estiver selecionado, aplicamos o fator que reduz a velocidade 
        para 20% da original
        - Por fim, preenchemos os atributos do motor conforme o necessário, com o intervalo 
        (o inverso da intensidade da velocidade) e o dir (para qual lado gira)
        */
    int8_t faixa = (velocidade < 0) ? -velocidade : velocidade;
    if (faixa > 7) faixa = 7;   // protege o índice do vetor INTERVALO_FAIXA
    uint16_t intervalo = INTERVALO_FAIXA[faixa];
    if (precisao) intervalo *= MOT_PRECISAO_FATOR;

    m.intervalo = intervalo;
    m.indoParaAlvo = false;
    // dir por ÚLTIMO: é ele que põe o motor em movimento, então a interrupção nunca enxerga o movimento "pela metade"
    m.dir = (velocidade > 0) ? 1 : -1;
}


///////////////////////////////////////
/*  MOVIMENTO AUTOMÁTICO DO CANHÃO   */
// 1. Segurança para limites estabelecidos
/* EXPLICAÇÃO:
    No movimento automático, o destino é um número específico de passos a partir da referencia. Antes de mandar
    o motor para esse ponto, é necessário verificar se esse ponto se encontra em uma faixa que não deteriore a
    maquete. Ou seja verificamos se o destino passa da faixa de segurança estabelecida. Se passar, limitamos para
    o valor máximo/mínimo estabelecido
    */
static int32_t limitar(const Motor &m, int32_t p){
    if (p < m.limMin) return m.limMin;
    if (p > m.limMax) return m.limMax;
    return p;
}

// 2. Unidade fundamental de movimento para a confecção da próxima função
/*  EXPLICAÇÃO:
    Primeiro, fazemos a limitação de acordo com a função anterior.
    Depois verificamos se o canhão já está na posição alvo. Se sim, interrompemos o movimento e a função
    Caso contrário, avaliamos o sentido do movimento com base na posição do alvo
        Se ele estiver depois da posição atual, temos sentido +1. Se estiver atrás, sentido -1
        A partir disso, preenchemos os atributos do motor com base na ação atual
    */
void MOT_moverUmEixo(Motor &m, int32_t alvo, uint16_t intervalo){
    alvo = limitar(m, alvo);

    if (alvo == m.posicao){
        m.dir = 0;
        m.indoParaAlvo = false;
        return;
    }

    // Para o motor antes de alterar os outros campos (se ele já estava andando, a interrupção
    // poderia dar um passo com dados misturados)
    m.dir = 0;

    int8_t sentido = (alvo > m.posicao) ? 1 : -1;
    m.alvo = alvo;
    m.intervalo = intervalo;
    m.indoParaAlvo = true;
    // dir por ÚLTIMO: é ele que põe o motor em movimento
    m.dir = sentido;
}

// 3. Faz com que se leve ambos os eixos à posição de interesse simultaneamente
/*  EXPLICAÇÃO
    - Primeiramente limitamos o movimento, como na função anterior.
    - Depois, verificamos qual a distância em relação a posição alvo é maior: inclinação ou base?
        * É necessário realizar essa verificação porque ambos os eixos precisam chegar juntos no alvo
        * Assim, determinados que aquele possui a maior distância anda com o intervalo normal de movimento auto,
        enquanto o outro anda mais devagar, mas na mesma proporção
        * Para calcular esse intervalo que dita a velocidade da distancia menor, fazemos
            intervalo_do_menor = intervalo_normal * (distancia_maior / distancia_menor)
        * Por exemplo, se a base precisa de 400 passos, mas a inclinação precisa de 100, a inclinação terá um intervalo 4x
        maior, resultando em uma velocidade menor
    */
void MOT_moverEixosJuntos(int32_t alvoBase, int32_t alvoInc) {
    alvoBase = limitar(motorBase, alvoBase);
    alvoInc  = limitar(motorInc,  alvoInc);

    int32_t distBase = abs(alvoBase - motorBase.posicao);
    int32_t distInc  = abs(alvoInc  - motorInc.posicao);
    int32_t distMaior = (distBase > distInc) ? distBase : distInc;

    /*  SOBRE A DIVISÃO POR 2   
        - Em C++, a divisão de números inteiros descarta a parte decimal, então a conta do intervalo sempre arredondaria 
        para baixo, deixando o eixo mais rápido do que o planejado e fazendo ele chegar antes do outro
        - Para evitar isso, somamos metade do divisor (dist / 2) ao numerador antes de dividir, o que faz o resultado 
        arredondar para o inteiro mais próximo em vez de ser truncado.
        - Assim, o intervalo de cada eixo fica o mais fiel possível à proporção desejada e os dois chegam ao destino 
        praticamente juntos.
        */
    // Se um eixo já está no destino (dist = 0), o MOT_moverUmEixo apenas garante que ele pare
    if (distBase > 0) {
        MOT_moverUmEixo(motorBase, alvoBase, (MOT_INTERVALO_AUTO_MS * distMaior + distBase / 2) / distBase);
    } else {
        MOT_moverUmEixo(motorBase, alvoBase, 0);
    }
    if (distInc > 0) {
        MOT_moverUmEixo(motorInc, alvoInc, (MOT_INTERVALO_AUTO_MS * distMaior + distInc / 2) / distInc);
    } else {
        MOT_moverUmEixo(motorInc, alvoInc, 0);
    }
}

// 4. Autoexplicativo, leva o canhão para a considerada posição central
void MOT_retornarCentro() {
    MOT_moverEixosJuntos(0, 0);
}

// 5. Guarda a posição alvo na struct
void MOT_salvarPosicao(PosicaoSalva &slot) {
    slot.base = motorBase.posicao;
    slot.inc = motorInc.posicao;
    slot.valida = true;
}

// 6. Utiliza de funções anteriores para enfim realizar o movimento de ir para a posição alvo
void MOT_irParaPosicaoSalva(const PosicaoSalva &slot) {
    if (slot.valida) MOT_moverEixosJuntos(slot.base, slot.inc);
}


//////////////////////////////////
/*      FUNÇÃO DE PARADA       */
// Primeiro encerra todo e qualquer movimento do motor, para então desligar as bobinas com segurança
void MOT_parar() {
    motorBase.dir = 0;                              
    motorBase.indoParaAlvo = false;
    desligarBobinas(motorBase);

    motorInc.dir = 0;
    motorInc.indoParaAlvo = false;
    desligarBobinas(motorInc);
}


///////////////////////////////////////
/*      FUNÇÕES PARA CONSULTAS       */
// 1. Um booleano que indica se já chegou no alvo
bool MOT_chegou(const Motor &m) {
    return !m.indoParaAlvo;
}

// 2. Retorna os graus do movimento
float MOT_graus(const Motor &m) {
    return (float)m.posicao * 360.0f / MOT_PASSOS_VOLTA;
}