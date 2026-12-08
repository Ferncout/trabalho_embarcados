// /* FALTA TERMINAR DAQUI PRA BAIXO!!!!  */

// void MOT_mover(Motor &m, int8_t velocidade, bool precisao) {
//     if (velocidade == 0) {                               // velocidade 0: para
//         m.dir = 0;
//         m.indoParaAlvo = false;
//         return;
//     }

//     int8_t f = (velocidade < 0) ? -velocidade : velocidade;   // faixa 1..7
//     uint16_t intervalo = INTERVALO_FAIXA[f];
//     if (precisao) intervalo = intervalo * MOT_PRECISAO_FATOR; // 5x mais devagar = 20 %

//     m.intervalo = intervalo;
//     m.indoParaAlvo = false;
//     m.dir = (velocidade > 0) ? 1 : -1;                   // por ultimo: e o dir que poe o motor em movimento
// }


// // ============================ Movimento automatico ===========================

// static int32_t limitar(const Motor &m, int32_t p) {
//     if (p < m.limMin) return m.limMin;
//     if (p > m.limMax) return m.limMax;
//     return p;
// }

// // Prepara um motor para ir ate 'alvo', dando um passo a cada 'intervalo' ms
// void MOT_moverUmEixo(Motor &m, int32_t alvo, uint16_t intervalo) {
//     alvo = limitar(m, alvo);

//     if (alvo == m.posicao) {                        // ja esta la
//         m.dir = 0;
//         m.indoParaAlvo = false;
//         return;
//     }

//     int8_t sentido = (alvo > m.posicao) ? 1 : -1;
//     m.alvo = alvo;
//     m.intervalo = intervalo;
//     m.indoParaAlvo = true;
//     m.dir = sentido;                                // por ultimo: e o dir que poe o motor em movimento
// }

// /*
// Os dois eixos precisam chegar juntos. O eixo que tem MAIS caminho a percorrer anda no
// intervalo normal (MOT_INTERVALO_AUTO_MS). O outro anda mais devagar, na mesma proporcao:

//     intervalo_do_outro = intervalo_normal * (distancia_maior / distancia_dele)

// Ex.: base 400 passos, inclinacao 100 passos -> a inclinacao tem intervalo 4x maior.
// */
// void MOT_moverEixosJuntos(int32_t alvoBase, int32_t alvoInc) {
//     alvoBase = limitar(motorBase, alvoBase);
//     alvoInc  = limitar(motorInc,  alvoInc);

//     int32_t distBase = abs(alvoBase - motorBase.posicao);
//     int32_t distInc  = abs(alvoInc  - motorInc.posicao);
//     int32_t distMaior = (distBase > distInc) ? distBase : distInc;

//     if (distMaior == 0) return;                     // os dois ja estao no destino

//     if (distBase > 0) {
//         MOT_moverUmEixo(motorBase, alvoBase, (MOT_INTERVALO_AUTO_MS * distMaior + distBase / 2) / distBase);
//     }
//     if (distInc > 0) {
//         MOT_moverUmEixo(motorInc, alvoInc, (MOT_INTERVALO_AUTO_MS * distMaior + distInc / 2) / distInc);
//     }
// }

// void MOT_retornarCentro() {
//     MOT_moverEixosJuntos(0, 0);
// }

// void MOT_salvarPosicao(PosicaoSalva &slot) {
//     slot.base = motorBase.posicao;
//     slot.inc = motorInc.posicao;
//     slot.valida = true;
// }

// void MOT_irParaPosicaoSalva(const PosicaoSalva &slot) {
//     if (slot.valida) MOT_moverEixosJuntos(slot.base, slot.inc);
// }


// // ================================== Parada ===================================

// // Seguranca: para os dois motores e desliga as bobinas imediatamente
// void MOT_parar() {
//     motorBase.dir = 0;                              // primeiro: tira o motor de movimento
//     motorBase.indoParaAlvo = false;
//     desligarBobinas(motorBase);

//     motorInc.dir = 0;
//     motorInc.indoParaAlvo = false;
//     desligarBobinas(motorInc);
// }


// // ================================== Consulta =================================

// bool MOT_chegou(const Motor &m) {
//     return !m.indoParaAlvo;
// }

// float MOT_graus(const Motor &m) {
//     return (float)m.posicao * 360.0f / MOT_PASSOS_VOLTA;
// }