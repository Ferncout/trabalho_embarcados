/*  INTEGRANTES
    - Augusto Lopes Zanotelli
    - Fernanda Coutinho Corrêa Calazans
    - Rafael Erick Azevedo Santos
*/

#include "MOT.h"
#include "CTR.h"

bool movimentando = false; // Definição exigida pelo extern do CTR.h (não é usada aqui)

PosicaoSalva slot1 = {0, 0, false}; // Memória do botão X
PosicaoSalva slot2 = {0, 0, false}; // Memória do botão Y

DadosControle anterior; // Estado dos botões no loop anterior (para detectar borda)

void setup()
{
    Serial.begin(115200);
    CRT_iniciar_controle();
    MOT_iniciar();

    pinMode(LED, OUTPUT);

    digitalWrite(LED, HIGH); // LED aceso enquanto não há controle conectado
}

void loop()
{
    CTR_coletar_dados_controle(controle);

    // CTR_visualizar_controle(controle);

    // CTR_visualizar_controle(controle); // só pra debug, pode ser removido depois
    // 1. Monitor serial (antes do return do automático, para mostrar os graus também durante B/X/Y)

    static float grausBase = 999;
    static float grausInc = 999;
    static unsigned long tGraus = 0, tStats = 0;
    if (millis() - tGraus >= 200)
    { // no máximo 5 vezes por segundo
        tGraus = millis();
        float gb = MOT_graus(motorBase);
        float gi = MOT_graus(motorInc);
        if (gb != grausBase || gi != grausInc)
        { // só quando muda
            grausBase = gb;
            grausInc = gi;
            Serial.printf("Base: %.1f graus | Inclinacao: %.1f graus\n", gb, gi);
        }
    }
    if (millis() - tStats >= 3000)
    { // a cada 3 s
        tStats = millis();
        Serial.printf("Pacotes validos: %5d | Bytes descartados: %5d\n", pacotesValidos, bytesDescartados);
        pacotesValidos = 0;
        bytesDescartados = 0;
    }

    // 2. Segurança: 300 ms sem pacote -> para tudo (zera indoParaAlvo e desliga bobinas) e ignora comandos
    if (!controle.conectado)
    {
        MOT_parar();
        digitalWrite(LED, LOW);
        anterior = controle;
        return;
    }

    // 3. Bordas dos botões (true só no instante em que o botão foi apertado)
    bool apertouX = controle.X && !anterior.X;
    bool apertouY = controle.Y && !anterior.Y;
    bool apertouB = controle.B && !anterior.B;
    anterior = controle;

    // 4. Botões: R + X/Y grava; X/Y sozinho vai até a posição gravada; B volta ao centro
    if (apertouX)
    {
        if (controle.R)
            MOT_salvarPosicao(slot1);
        else
            MOT_irParaPosicaoSalva(slot1); // só se move se slot1.valida
    }
    if (apertouY)
    {
        if (controle.R)
            MOT_salvarPosicao(slot2);
        else
            MOT_irParaPosicaoSalva(slot2); // só se move se slot2.valida
    }
    if (apertouB)
        MOT_retornarCentro();

    // 5. Movimento automático em andamento? (indoParaAlvo de algum motor ainda true)
    //    Então ignora o joystick. A interrupção zera indoParaAlvo quando cada eixo chega no alvo
    if (!MOT_chegou(motorBase) || !MOT_chegou(motorInc))
        return;

    // 6. Movimento manual: velocidade 0 na zona morta para o motor; bobinas desligam sozinhas após 1 s
    CTR_coletar_velocidades(controle);
    MOT_mover(motorBase, controle.velocidade_x, controle.L); // L pressionado -> modo precisão (20%)
    MOT_mover(motorInc, controle.velocidade_y, controle.L);
}
