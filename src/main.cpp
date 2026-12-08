#include "MOT.h"
#include "CTR.h"

void setup() {
    Serial.begin(9600);
    CRT_iniciar_controle();
    MOT_iniciar();
}

void loop() {
    CTR_coletar_dados_controle(&controle);
    CTR_verificar_movimento(&controle, &movimentando);

    


    
}
