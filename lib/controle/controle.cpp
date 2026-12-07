#include "controle.h"

DadosControle controle;

uint8_t pacote[4];                      // Armazena os bytes recebidos
uint8_t indicePacote = 0;               //  Posição do pacote que será preenchida

unsigned long ultimoPacoteValido = 0;   // Instante do último pacote válido

uint32_t pacotesValidos = 0;            // Quantos pacotes completos foram recebidos
uint32_t bytesDescartados = 0;          // Quantos bytes foram descartados na leitura

// variavel reg_ini - reg_fim

// ponteiro *pont = &variavel

bool ctrl_coletar_dados_controle(DadosControle *controle) {

    bool pacoteRecebido = false;

    // Verifica se existem bytes a serem lidos
    while (Serial2.available() > 0) {

        uint8_t dado = Serial2.read();

        uint8_t cabecalho = dado >> 6;      // Identifica o cabeçalho do byte. Pega apenas os 2 primeiros bits do byte (bits 7 e 6), que remetem ao cabeçalho

        // Cabeçalho 00: início de um pacote
        if (cabecalho == 0b00) {

            bytesDescartados += indicePacote;   //Contabiliza os bytes de um possível pacote descartado (recebido de forma incompleta)

            pacote[0] = dado;                   // Armazena o primeiro byte
            indicePacote = 1;                   // Indicação que foi recebido o primeiro byte do pacote. A partir daqui, esse numero vai aumentar junto dos bytes recebidos

            continue;
        }

        // Verifica se o byte chegou na ordem correta. se for errado, o indice do pacote nao vai corresponder ao esperado, e o cabeçalho nao vai corresponder ao indice que a gente ta usando
        if (indicePacote == 0 || cabecalho != indicePacote) {

            /*
                Ele espera que a ordem siga a lógica descrita no pdf:

                indice 0: cabeçalho: 00 -> nao será o caso nesse ponto do codigo
                indice 1: cabeçalho: 01
                indice 2: cabeçalho: 10
                indice 3: cabeçalho: 11

                Se chegar um cabeçalho fora da ordem que o codigo ta esperando, ele descarta por aqui e reinicia a contagem ('indicePacote = 0;')
            */

            bytesDescartados += indicePacote + 1;   // Aumenta a quantidade de bytes descartados
            indicePacote = 0;                       // Reinicia a contagem

            continue;
        }

        pacote[indicePacote] = dado;            // Armazena o byte recebido
        indicePacote++;                         // aumenta o contador de byte pra passar pro proximo na proxima iteração dessa função

        // Verifica se os quatro bytes chegaram
        if (indicePacote == 4) {

            // Extrai os botões do primeiro byte e os coloca na struct la de cima. Cada botão esta num bit diferente dentro dos 2 primeiros bytes 
            controle->X = (pacote[0] >> 5) & 1;
            controle->Y = (pacote[0] >> 4) & 1;
            controle->B = (pacote[0] >> 3) & 1;
            controle->A = (pacote[0] >> 2) & 1;
            controle->L = (pacote[0] >> 1) & 1;
            controle->R = pacote[0] & 1;

            // Extrai os botões do segundo byte
            controle->start  = (pacote[1] >> 5) & 1;
            controle->bt_jst = (pacote[1] >> 4) & 1;

            // Reconstrói o eixo Ax e Ay
            /*
                O eixo X está dividido em 2 bytes: tem 4 bits no byte 1 e outros 4 bits no byte 2
                Já o Y está dividido em 2 bits no byte 3 e mais os 6 restantes do ultimo byte
            */
            controle->Ax = ((pacote[1] & 0x0F) << 4) | ((pacote[2] >> 2) & 0x0F);
            controle->Ay = ((pacote[2] & 0x03) << 6) | (pacote[3] & 0x3F);

            controle->conectado = true;      // Indica que o pacote que recebemos é valido e que esse foi o controle se comunicando
            pacotesValidos++;               // Incrementa a quantidade de pacotes válidos
            pacoteRecebido = true;          // Informa que essa chamada de funcao recebeu um pacote completo do controle

            ultimoPacoteValido = millis();  // Guarda o momento da ultima recepção valida

            indicePacote = 0;               // Reinicia a coleta para o próximo pacote
        }
    }

    // Verifica se passaram 300 ms sem pacote válido. Se for mais que isso, vamos dar o controle como desconectado
    if (millis() - ultimoPacoteValido >= 300) controle->conectado = false;

    return pacoteRecebido;
}


void ctrl_verificar_movimento(DadosControle *controle, bool *movimentando){
    *movimentando = false;
    if (controle->Ax > (CENTRO + ZONA_MORTA) || controle->Ax < (CENTRO - ZONA_MORTA)) *movimentando = true;
    if (controle->Ay > (CENTRO + ZONA_MORTA) || controle->Ay < (CENTRO - ZONA_MORTA)) *movimentando = true;
}

void ctrl_visualizar_controle(DadosControle *controle) {
    Serial.printf("Botão X: %d  |  ", controle->X);
    Serial.printf("Botão y: %d  |  ", controle->Y);
    Serial.printf("Botão B: %d  |  ", controle->B);
    Serial.printf("Botão A: %d  |  ", controle->A);
    Serial.printf("Botão L: %d  |  ", controle->L);
    Serial.printf("Botão R: %d  |  ", controle->L);
    Serial.printf("Botão Ax: %d  |  ", controle->Ax);
    Serial.printf("Botão Ay: %d \n", controle->Ay);
}


void ctrl_coletar_velocidades_decimal(DadosControle *controle) {
    int faixa_x = controle->Ax / 16;

    if (faixa_x < 7)
        controle->velocidade_x = faixa_x - 7;
    else if (faixa_x > 8)
        controle->velocidade_x = faixa_x - 8;
    else
        controle->velocidade_x = 0;
        

    int faixa_y = controle->Ay / 16;

    if (faixa_y < 7)
        controle->velocidade_y = faixa_y - 7;
    else if (faixa_y > 8)
        controle->velocidade_y = faixa_y - 8;
    else
        controle->velocidade_y = 0;



    
        
}


void ctrl_coletar_velocidades(DadosControle *controle) {
    if (controle -> Ax < 16) controle -> velocidade_x = 0b1000000000000000;         // -7 
    else if (controle -> Ax < 32) controle -> velocidade_x  = 0b0100000000000000;   // -6
    else if (controle -> Ax < 48) controle -> velocidade_x  = 0b0010000000000000;   // -5
    else if (controle -> Ax < 64) controle -> velocidade_x  = 0b0001000000000000;   // -4
    else if (controle -> Ax < 80) controle -> velocidade_x  = 0b0000100000000000;   // -3
    else if (controle -> Ax < 96) controle -> velocidade_x  = 0b0000010000000000;   // -2
    else if (controle -> Ax < 112) controle -> velocidade_x = 0b0000001000000000;   // -1
    else if (controle -> Ax < 128) controle -> velocidade_x = 0b0000000100000000;   // 0 - Zona morta!!
    else if (controle -> Ax < 144) controle -> velocidade_x = 0b0000000010000000;   // 0 - Zona morta!!
    else if (controle -> Ax < 160) controle -> velocidade_x = 0b0000000001000000;   // 1
    else if (controle -> Ax < 176) controle -> velocidade_x = 0b0000000000100000;   // 2
    else if (controle -> Ax < 192) controle -> velocidade_x = 0b0000000000010000;   // 3
    else if (controle -> Ax < 208) controle -> velocidade_x = 0b0000000000001000;   // 4
    else if (controle -> Ax < 224) controle -> velocidade_x = 0b0000000000000100;   // 5
    else if (controle -> Ax < 240) controle -> velocidade_x = 0b0000000000000010;   // 6
    else if (controle -> Ax < 256) controle -> velocidade_x = 0b0000000000000001;   // 7

    // Temos 2 valores de zona morta pra fazer render os 16 bits que temos. Entao tanto '0b0000000100000000' quanto '0b0000000010000000' são valores que devem remeter a 0
    
}