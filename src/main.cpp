#include "MOT.h"
#include "CTR.h"

PosicaoSalva slot1;
PosicaoSalva slot2;

void setup() {
    Serial.begin(9600);
    CRT_iniciar_controle();
    MOT_iniciar();
}

void loop() {
    CTR_coletar_dados_controle(controle);
    CTR_verificar_movimento(controle, movimentando);

    // Primeiro botao automatico: X || Y
    if (controle.X) MOT_irParaPosicaoSalva(slot1);
    if (controle.Y) MOT_irParaPosicaoSalva(slot2);
    
    if (controle.R && controle.X) MOT_salvarPosicao(slot1);
    if (controle.R && controle.Y) MOT_salvarPosicao(slot2);
    
    if (controle.B) MOT_retornarCentro();
    
    if (!movimentando) MOT_parar();

    else {
       
        if (controle.L) {
            MOT_mover(motorBase, controle.velocidade_x, true);
            MOT_mover(motorInc , controle.velocidade_y, true);
        } else {
            MOT_mover(motorBase, controle.velocidade_x, false);
            MOT_mover(motorInc , controle.velocidade_y, false);        
        }       
    } 
}
