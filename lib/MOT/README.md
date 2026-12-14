# Biblioteca `MOT` — Motores de passo

Esta biblioteca controla os dois motores 28BYJ-48 (drivers ULN2003) do canhão:

- **`motorBase`** gira o canhão para os lados (GPIOs 18, 19, 21, 22).
- **`motorInc`** inclina o cano para cima e para baixo (GPIOs 26, 25, 33, 32).

Ela foi escrita do zero, **sem a biblioteca `Stepper`** ou equivalentes. Os pinos IN1 a IN4 são acionados diretamente com `digitalWrite`.

| Arquivo | Conteúdo |
|---|---|
| `MOT.h` | Constantes (limites, tempos), structs `EstadoMotor`, `Motor` e `PosicaoSalva`, declaração dos motores (`extern`) e das funções públicas |
| `MOT.cpp` | Tabela de estados, tabela de velocidades, definição dos motores, interrupção do timer e implementação das funções |

---

## Ideia central

> **O `loop()` só prepara o movimento. Quem dá os passos é a interrupção do timer.**

- Um **timer de hardware** dispara `MOT_isr()` a cada **1 ms**.
- A cada disparo, a ISR confere, para cada motor, se já passou o `intervalo` desde o último passo. Se passou, dá um passo.
- A velocidade é definida pelo **intervalo entre passos**: quanto menor o intervalo, mais rápido o motor gira.
- As funções `MOT_*` chamadas pelo `main` só escrevem `dir`, `intervalo` e `alvo` na struct do motor.

Com isso, os dois motores andam **ao mesmo tempo e de forma independente**, sem nenhum `delay()`, e o `loop()` fica livre para ler a UART.

---

## Constantes (`MOT.h`)

| Constante | Valor | Significado |
|---|---|---|
| `MOT_PASSOS_VOLTA` | 2048 | Passos por volta do eixo de saída (passo completo, redução de ~64:1) |
| `MOT_TIMEOUT_BOBINAS_MS` | 1000 | Tempo parado até desligar as bobinas |
| `MOT_INTERVALO_AUTO_MS` | 4 | Intervalo (ms) do eixo mais longo nos movimentos automáticos |
| `MOT_PRECISAO_FATOR` | 5 | Multiplicador do intervalo no modo de precisão (5× mais lento = 20 %) |
| `MOT_BASE_MIN` / `MOT_BASE_MAX` | −512 / +512 | Limites da base em passos (±90°) |
| `MOT_INC_MIN` / `MOT_INC_MAX` | −512 / +512 | Limites da inclinação em passos (±90°) |

512 passos = 512 · 360° / 2048 = **90°**.

---

## Structs

### `EstadoMotor`

Guarda os níveis de IN1 a IN4 de um estado da sequência. A tabela `tabelaEstados[4]` (no `.cpp`) tem os 4 estados do modo **passo completo com duas fases energizadas**:

| Índice | Estado | IN1 | IN2 | IN3 | IN4 |
|---|---|---|---|---|---|
| 0 | E1 | 1 | 1 | 0 | 0 |
| 1 | E2 | 0 | 1 | 1 | 0 |
| 2 | E3 | 0 | 0 | 1 | 1 |
| 3 | E4 | 1 | 0 | 0 | 1 |

### `Motor`

A mesma struct serve para os dois motores. Ela guarda tudo o que um motor precisa:

| Campo | Tipo | Quem escreve | Significado |
|---|---|---|---|
| `pinos` | `const int*` | — | Aponta para o vetor de pinos (`pinos_base` ou `pinos_inc`, em `pinos.h`) |
| `limMin`, `limMax` | `int32_t` | — | Limites de posição em passos |
| `posicao` | `volatile int32_t` | ISR | Passos dados desde a referência (passo 0) |
| `estado` | `volatile uint8_t` | ISR | Índice da fase atual na tabela (0 a 3) |
| `dir` | `volatile int8_t` | loop e ISR | +1, −1 ou 0 (parado) |
| `alvo` | `volatile int32_t` | loop | Destino no movimento automático |
| `ultimoPasso` | `volatile uint32_t` | ISR | Instante (ms) do último passo |
| `intervalo` | `volatile uint16_t` | loop | Tempo (ms) entre passos |
| `indoParaAlvo` | `volatile bool` | loop e ISR | `true` durante um movimento automático |
| `bobinasLigadas` | `volatile bool` | ISR | Se alguma bobina está energizada |

**Por que `volatile`?** Esses campos são escritos de um lado (o `loop()` ou a ISR) e lidos do outro. O compilador não sabe que a ISR pode rodar a qualquer momento e poderia guardar o valor num registrador sem reler a memória. O `volatile` obriga a reler a variável **sempre** que ela é usada.

### `PosicaoSalva`

Guarda `base` e `inc` (em passos) e uma flag `valida`. A flag diferencia "gravei a posição (0, 0)" de "nunca gravei nada".

---

## Funções internas (`static`, só existem no `MOT.cpp`)

As funções chamadas pela ISR têm `IRAM_ATTR`, que as coloca na RAM interna. Assim, elas continuam acessíveis mesmo quando o cache da flash está ocupado.

### `aplicarEstado(pinos, estado)`

Escreve IN1 a IN4 nos 4 pinos do motor.

### `desligarBobinas(m)`

Põe os 4 pinos em LOW e faz `bobinasLigadas = false`. O índice `estado` **não muda**, então o motor sabe em que fase parou.

### `darPasso(m)`

Avança ou recua uma fase e anota a nova posição:

```cpp
if (m.dir > 0) m.estado = (m.estado + 1) % 4;   // E1→E2→E3→E4→E1…
else           m.estado = (m.estado + 3) % 4;   // E1→E4→E3→E2→E1…
m.posicao += m.dir;
aplicarEstado(m.pinos, tabelaEstados[m.estado]);
m.bobinasLigadas = true;
m.ultimoPasso = msTimer;
```

- `+3` em vez de `−1`: como `estado` é `uint8_t`, fazer 0 − 1 daria 255. Andar uma casa para trás num ciclo de 4 é o mesmo que andar 3 para a frente.
- Como `estado` é preservado quando as bobinas desligam, o motor **retoma da mesma fase** quando volta a andar, sem perder passos.

### `atualizarMotor(m)`

É chamada a cada 1 ms para cada motor.

```
noLimite = (dir > 0 e posicao >= limMax) ou (dir < 0 e posicao <= limMin)

se dir != 0 e não está no limite:
    se (agora - ultimoPasso) >= intervalo:
        darPasso
        se indoParaAlvo e posicao == alvo:  dir = 0, indoParaAlvo = false   (chegou)
senão (parado ou no limite):
    se as bobinas estão ligadas e (agora - ultimoPasso) >= 1000 ms:
        desligarBobinas
```

- **Limites:** no limite, o motor só para **naquele sentido**. Se o joystick for para o outro lado, `dir` muda de sinal, `noLimite` vira `false` e o motor volta normalmente.
- **Desligamento das bobinas:** depois de 1 s sem passos, as bobinas são desligadas para o motor não esquentar. A caixa de redução segura o eixo na posição.

### `MOT_isr()`

É a rotina de interrupção, chamada a cada 1 ms:

```cpp
msTimer++;                   // contador de ms próprio, como um millis()
atualizarMotor(motorBase);
atualizarMotor(motorInc);
```

### `limitar(m, p)`

Força um alvo `p` a ficar dentro de `[limMin, limMax]`. É usada nos movimentos automáticos, para que uma posição salva nunca leve o canhão além dos limites.

---

## Tabela de velocidades

O `CTR` entrega a velocidade como um inteiro de **−7 a +7**: o sinal é o sentido e o módulo é a faixa. A tabela `INTERVALO_FAIXA` converte a faixa em intervalo:

| Faixa | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|
| Intervalo (ms) | 12 | 9 | 7 | 5 | 4 | 3 | 2 |
| Velocidade (passos/s) | 83 | 111 | 143 | 200 | 250 | 333 | 500 |

A faixa 0 é a zona morta (motor parado). A velocidade máxima é **500 passos/s** (2 ms por passo).

---

## Funções públicas

### Inicialização e parada

| Função | O que faz |
|---|---|
| `MOT_iniciar()` | Configura os 8 pinos como saída em LOW e liga o timer de hardware de 1 ms com `MOT_isr()` como interrupção. Deve ser chamada no `setup()`. |
| `MOT_parar()` | Nos dois motores: `dir = 0`, `indoParaAlvo = false` e desliga as bobinas. Usada no estado de segurança. |

**Timer:** a API de timer mudou entre as versões 2.x e 3.x do core Arduino-ESP32. Um `#if ESP_ARDUINO_VERSION_MAJOR >= 3` escolhe a versão certa na compilação:

- **3.x:** `timerBegin(1000000)` → `timerAttachInterrupt` → `timerAlarm(timer, 1000, true, 0)`
- **2.x:** `timerBegin(0, 80, true)` (80 MHz / 80 = 1 MHz) → `timerAttachInterrupt` → `timerAlarmWrite(timer, 1000, true)` → `timerAlarmEnable`

Nos dois casos, o contador anda a 1 MHz e o alarme dispara a cada 1000 contagens, ou seja, a cada **1 ms**, recarregando sozinho.

### Movimento manual

**`MOT_mover(Motor &m, int8_t velocidade, bool precisao)`**

- Com `velocidade == 0`: para o motor (`dir = 0`, `indoParaAlvo = false`).
- Senão:
  1. pega o módulo da velocidade, limitado a 7;
  2. consulta `INTERVALO_FAIXA`;
  3. se `precisao`, multiplica o intervalo por 5;
  4. grava `intervalo` e só **depois** grava `dir`.

`dir` é escrito **por último** porque é ele que libera o motor na ISR. Assim, a ISR nunca dá um passo com dados pela metade.

### Movimento automático

| Função | O que faz |
|---|---|
| `MOT_moverUmEixo(m, alvo, intervalo)` | Limita o alvo e, se o motor ainda não está lá, configura `alvo`, `intervalo` e `indoParaAlvo = true`, com `dir` por último. Antes disso faz `dir = 0`, para a ISR não andar com dados misturados. |
| `MOT_moverEixosJuntos(alvoBase, alvoInc)` | Move os dois eixos **ao mesmo tempo**, coordenados para chegarem juntos (veja abaixo). |
| `MOT_retornarCentro()` | `MOT_moverEixosJuntos(0, 0)`. Função do botão **B**. |
| `MOT_salvarPosicao(slot)` | Copia a posição atual dos dois motores para o `slot` e faz `valida = true`. É o **R + X/Y**. |
| `MOT_irParaPosicaoSalva(slot)` | Se `slot.valida`, chama `MOT_moverEixosJuntos(slot.base, slot.inc)`. É o **X/Y** sozinho. |

**Coordenação dos eixos (`MOT_moverEixosJuntos`):**

1. Calcula a distância de cada eixo até o seu alvo e pega a maior (`distMaior`).
2. O eixo com a maior distância anda com o intervalo padrão de 4 ms. O outro anda proporcionalmente mais devagar:

   ```
   intervalo = (4 · distMaior + dist / 2) / dist
   ```

   Somar `dist / 2` antes de dividir faz a conta **arredondar** em vez de truncar. Assim, o eixo mais curto não fica rápido demais nem chega antes.
3. Exemplo: a base precisa andar 400 passos e a inclinação 100. A base usa 4 ms e a inclinação 16 ms. Os dois levam cerca de 1,6 s.
4. Os dois eixos começam juntos. Nenhum espera o outro terminar.

Se um eixo já está no destino (distância 0), `MOT_moverUmEixo` só garante que ele fique parado.

### Consultas

| Função | Retorno |
|---|---|
| `MOT_chegou(m)` | `!m.indoParaAlvo`: `true` quando não há movimento automático em andamento |
| `MOT_graus(m)` | `posicao · 360 / 2048`: posição em graus em relação à referência |

---

## Exemplo de uso

```cpp
#include "MOT.h"

void setup() { MOT_iniciar(); }

void loop() {
    MOT_mover(motorBase, +7, false);  // base girando no máximo, sentido positivo
    MOT_mover(motorInc,  -2, true);   // inclinação devagar (faixa 2) e em modo de precisão
    float g = MOT_graus(motorBase);   // posição atual em graus
}
```
