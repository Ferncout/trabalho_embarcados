# Projeto Final — Canhão controlado por Joystick

**Sistemas Embarcados I — 2026/2 — UFES / Departamento de Engenharia Elétrica**
Profª. Thaís Pedruzzi do Nascimento · Prof. Evandro Ottoni Teatini Sales

**Integrantes:**
- Augusto Lopes Zanotelli
- Fernanda Coutinho Corrêa Calazans
- Rafael Erick Azevedo Santos
 

---

## 1. Visão geral

Firmware para uma ESP32 DevKit que comanda um canhão de dois eixos movido por dois motores de passo 28BYJ-48 (drivers ULN2003). O canhão é comandado por um controle com joystick analógico e 8 botões, que envia seu estado pela UART.

- O eixo horizontal do joystick move o **motor da base**, que gira o canhão para os lados.
- O eixo vertical move o **motor de inclinação**, que levanta e abaixa o cano.
- A velocidade aumenta conforme a alavanca se afasta do centro.
- Os botões ativam o modo de precisão (L), o retorno ao centro (B) e as posições salvas (R + X/Y, X, Y).

O acionamento das fases, a montagem dos pacotes do controle e a temporização foram feitos pelo grupo, **sem bibliotecas de motor de passo** (nada de `Stepper` ou equivalentes). Só a recepção dos bytes usa a `Serial2` do Arduino, como o enunciado permite.

## 2. Estrutura do repositório

```
├── platformio.ini          Configuração do PlatformIO (ESP32 DOIT DevKit v1, framework Arduino)
├── include/
│   └── pinos.h             Mapa de pinos (Tabela 1 do enunciado)
├── lib/
│   ├── MOT/                Biblioteca dos motores (timer, sequência de fases, limites, movimento automático)
│   │   ├── MOT.h
│   │   └── MOT.cpp
│   └── CTR/                Biblioteca do controle (montagem dos pacotes, botões, eixos, zona morta, timeout)
│       ├── CTR.h
│       └── CTR.cpp
├── src/
│   └── main.cpp            Arquivo principal: setup(), loop() e lógica dos botões
├── test/                   Rascunhos de versões anteriores (comentados, não são compilados)
└── Arquivos_teste_wokwi/   Arquivos para simular o sistema no Wokwi (não fazem parte do firmware)
```

## 3. Ligações (Tabela 1)

| Função | Sinal | GPIO |
|---|---|---|
| Motor da base | IN1 / IN2 / IN3 / IN4 | 18 / 19 / 21 / 22 |
| Motor de inclinação | IN1 / IN2 / IN3 / IN4 | 26 / 25 / 33 / 32 |
| Controle | TX do controle → RX da ESP32 (pelo divisor 1 kΩ / 2,2 kΩ) | 34 |
| Controle | LED | 13 |

Os drivers são alimentados pelos 5 V externos. O GND é comum a drivers, controle e ESP32.

## 4. Como compilar e gravar

1. Abra a pasta no VS Code com a extensão **PlatformIO**.
2. Compile com **Build** e grave na ESP32 com **Upload**.
3. Abra o **Serial Monitor** a **115200 baud** (`monitor_speed` no `platformio.ini`).

Na linha de comando:

```bash
pio run -t upload
pio device monitor
```

## 5. Arquitetura do firmware

O firmware se divide em duas partes que rodam em paralelo:

### 5.1 Interrupção de timer (1 ms) — `MOT.cpp`

Um timer de hardware dispara `MOT_isr()` a cada **1 ms**. A cada disparo, a ISR:

1. incrementa um contador de milissegundos (`msTimer`);
2. chama `atualizarMotor()` para cada um dos dois motores. Essa função:
   - dá um passo se o motor tem direção diferente de 0, não está no limite e já se passou o seu `intervalo` desde o último passo;
   - encerra o movimento automático quando o motor chega ao alvo;
   - desliga as bobinas quando o motor fica **1 s** parado.

Cada motor é uma `struct Motor` com posição (em passos), índice da fase atual, direção, intervalo entre passos, alvo e estado das bobinas. **O `loop()` nunca dá passos.** Ele só ajusta direção, intervalo e alvo, e quem executa os passos é a interrupção. Assim, os dois motores andam ao mesmo tempo sem nenhuma espera bloqueante, e a UART continua sendo lida.

Os campos compartilhados entre o `loop()` e a ISR são `volatile`. Ao configurar um movimento, `dir` é sempre escrito **por último**, porque é ele que libera o motor. Dessa forma, a ISR nunca encontra um movimento configurado pela metade.

O código suporta as duas versões da API de timer do core Arduino-ESP32 (2.x e 3.x), escolhidas por `#if` em tempo de compilação.

### 5.2 Sequência de fases (passo completo, duas fases)

| Estado | IN1 | IN2 | IN3 | IN4 |
|---|---|---|---|---|
| E1 | 1 | 1 | 0 | 0 |
| E2 | 0 | 1 | 1 | 0 |
| E3 | 0 | 0 | 1 | 1 |
| E4 | 1 | 0 | 0 | 1 |

- Sentido positivo: `estado = (estado + 1) % 4`.
- Sentido negativo: `estado = (estado + 3) % 4`.
- Uma volta do eixo de saída leva 2048 passos, portanto cada passo vale cerca de 0,176°.
- O índice da fase fica guardado mesmo com as bobinas desligadas. Quando o motor volta a andar, a sequência continua da fase onde parou, sem perder passos.

### 5.3 Recepção do controle — `CTR.cpp`

A `Serial2` é configurada em **9600 baud, 8N1**, com RX no GPIO 34. `CTR_coletar_dados_controle()` lê todos os bytes disponíveis e monta os pacotes pelos 2 bits de cabeçalho:

| Byte | 7–6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|
| 1 | 00 | X | Y | B | A | L | R |
| 2 | 01 | start | bt | Ax[7:4] | | | |
| 3 | 10 | Ax[3:0] | | | | Ay[7:6] | |
| 4 | 11 | Ay[5:0] | | | | | |

- Um byte com cabeçalho `00` sempre começa um pacote novo. Os bytes de um pacote incompleto que estava em andamento são contados como descartados.
- Um byte fora da ordem `00 → 01 → 10 → 11` descarta o pacote atual e o próprio byte.
- Quando chegam os 4 bytes na ordem certa, o código extrai os 8 botões e remonta os eixos:
  - `Ax = ((b2 & 0x0F) << 4) | ((b3 >> 2) & 0x0F)`
  - `Ay = ((b3 & 0x03) << 6) | (b4 & 0x3F)`
- **Timeout:** se passarem **300 ms** sem um pacote válido, `controle.conectado` vira `false`.

### 5.4 Laço principal — `main.cpp`

A cada volta do `loop()`, nesta ordem:

1. lê a UART;
2. atualiza o monitor serial;
3. **estado de segurança:** se o controle estiver desconectado, para os dois motores, desliga as bobinas e ignora qualquer comando até voltar a receber pacotes válidos;
4. detecta a borda de subida dos botões X, Y e B, para que cada aperto conte uma vez só;
5. trata os botões (salvar ou ir para uma posição, voltar ao centro);
6. se algum eixo ainda está em **movimento automático**, ignora o joystick;
7. senão, faz o **controle manual**: converte Ax e Ay em velocidades e as aplica aos motores.

Os estados de operação ficam assim:

| Estado | Entrada | Saída |
|---|---|---|
| Segurança (sem controle) | 300 ms sem pacote válido, e também ao ligar | Volta a receber pacotes válidos |
| Manual | Controle conectado e nenhum movimento automático em andamento | B, X ou Y (com posição salva) |
| Automático (centro ou posição salva) | B, X ou Y | Os dois eixos chegam ao alvo, ou o controle cai |

## 6. Parâmetros definidos pelo grupo

| Parâmetro | Valor | Onde |
|---|---|---|
| Zona morta do joystick | 128 ± 16, ou seja, Ax/Ay de 112 a 143 não movem o motor | `CTR.h` (`ZONA_MORTA`) e `CTR_coletar_velocidades()` |
| Faixas de velocidade | 7 faixas para cada lado (cada faixa cobre 16 valores do eixo) | `CTR_coletar_velocidades()` |
| Intervalo entre passos por faixa (1 → 7) | 12, 9, 7, 5, 4, 3, 2 ms (≈ 83 a 500 passos/s) | `MOT.cpp` (`INTERVALO_FAIXA`) |
| Velocidade máxima | 2 ms por passo (500 passos/s) | `INTERVALO_FAIXA[7]` |
| Modo de precisão | intervalo × 5, ou seja, 20 % da velocidade | `MOT.h` (`MOT_PRECISAO_FATOR`) |
| Intervalo do movimento automático (eixo mais longo) | 4 ms por passo | `MOT.h` (`MOT_INTERVALO_AUTO_MS`) |
| Limites da base | −512 a +512 passos (±90°) | `MOT.h` (`MOT_BASE_MIN/MAX`) |
| Limites da inclinação | −512 a +512 passos (±90°) | `MOT.h` (`MOT_INC_MIN/MAX`) |
| Desligamento das bobinas | 1 s parado | `MOT.h` (`MOT_TIMEOUT_BOBINAS_MS`) |
| Timeout do controle | 300 ms | `CTR.cpp` |

## 7. Funções dos botões

| Botão | Função |
|---|---|
| **Joystick** | Move os dois eixos ao mesmo tempo e de forma independente. A velocidade cresce com a inclinação da alavanca e o sentido segue o lado inclinado. |
| **L** (segurar) | Modo de precisão: a velocidade dos dois eixos cai para 20 %. |
| **B** | Retorno ao centro: os dois eixos voltam juntos ao passo 0. O joystick fica ignorado até o fim do movimento. |
| **R + X** / **R + Y** | Grava a posição atual na memória X ou Y. Os valores ficam na RAM e se perdem ao desligar. |
| **X** / **Y** | Leva o canhão à posição gravada, com o joystick ignorado. Se nada foi gravado, o botão não faz nada. |

**Movimento coordenado (B, X e Y):** o eixo com a maior distância anda com o intervalo de 4 ms. O outro usa um intervalo proporcionalmente maior, `4 · dist_maior / dist_menor` (arredondado), para que os dois terminem quase juntos. Nenhum eixo espera o outro chegar para começar a andar. O alvo é sempre limitado aos limites de posição.

**Limites:** quando um eixo atinge o mínimo ou o máximo, o motor para, mesmo que o joystick continue inclinado para aquele lado. No sentido oposto ele volta a se mover normalmente.

**Referência:** ao ligar, o canhão deve estar centralizado e com o cano na horizontal. Essa posição é o passo 0 dos dois eixos.

## 8. Monitor serial (115200 baud)

- Mostra a posição dos dois eixos em graus (`θ = passos · 360 / 2048`) sempre que ela muda, **no máximo 5 vezes por segundo**:
  `Base: 12.3 graus | Inclinacao: -4.6 graus`
- **A cada 3 s**, mostra quantos pacotes válidos chegaram e quantos bytes foram descartados naquela janela de 3 s (os contadores são zerados depois de cada impressão):
  `Pacotes validos:   612 | Bytes descartados:     0`

## 9. Atendimento aos requisitos (seção 5 do enunciado)

| Requisito | Onde é atendido |
|---|---|
| UART a 9600 baud, montagem pelos cabeçalhos, descarte de bytes fora de ordem e de pacotes incompletos | `CTR_coletar_dados_controle()` |
| Extração dos 8 botões e dos eixos (0 a 255) | `CTR_coletar_dados_controle()` |
| Zona morta | `CTR_coletar_velocidades()` |
| Estado de segurança após 300 ms sem pacote | `CTR.cpp` (timeout) + `main.cpp` (`MOT_parar()`) |
| Eixos simultâneos e independentes | ISR de 1 ms atualiza os dois motores |
| Velocidade proporcional à inclinação, com máximo definido pelo grupo | `CTR_coletar_velocidades()` + `INTERVALO_FAIXA` |
| Posição de referência = passo 0 | `motorBase` e `motorInc` começam com `posicao = 0` |
| Limites mínimo e máximo como constantes | `MOT.h` + `atualizarMotor()` e `limitar()` |
| Bobinas desligadas após 1 s parado, retomada na mesma fase | `atualizarMotor()` / `darPasso()` |
| Modo de precisão (L) | `MOT_mover(..., precisao)` |
| Retorno ao centro (B) | `MOT_retornarCentro()` |
| Posições salvas (R + X/Y, X, Y) com eixos coordenados | `MOT_salvarPosicao()`, `MOT_irParaPosicaoSalva()`, `MOT_moverEixosJuntos()` |
| Graus no monitor (no máximo 5 vezes por segundo, só quando mudam) | `main.cpp` |
| Pacotes válidos e bytes descartados a cada 3 s | `main.cpp` |
| Sem biblioteca de motor e sem espera bloqueante | Fases acionadas com `digitalWrite`, temporização por timer de hardware, nenhum `delay()` |

## 10. Simulação no Wokwi

A pasta `Arquivos_teste_wokwi/` tem o que é preciso para testar o firmware sem o controle físico:

- um diagrama com a ESP32, os drivers e os motores;
- um chip customizado que simula o ULN2003;
- o `controle_sim.h`, que faz a própria ESP32 gerar os pacotes do controle a partir de sliders e botões.

As instruções estão em `Arquivos_teste_wokwi/LEIA-ME.wd`. Esses arquivos servem só para teste e não fazem parte do firmware entregue.
