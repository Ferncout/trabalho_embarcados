# `src/` — Programa principal (`main.cpp`)

O `main.cpp` junta as duas bibliotecas do projeto:

- **`CTR`** lê o controle.
- **`MOT`** move os motores.

Ele decide o que o canhão faz a cada instante. O `main.cpp` **não dá passos nos motores** e **não lê bits da UART diretamente**. Ele só chama as funções `CTR_*` e `MOT_*`.

```cpp
#include "MOT.h"   // motores: motorBase, motorInc, MOT_*
#include "CTR.h"   // controle: struct controle, contadores, CTR_*
```

---

## Variáveis globais

| Variável | Tipo | Para quê |
|---|---|---|
| `movimentando` | `bool` | Existe só porque o `CTR.h` a declara como `extern`. Não é usada no `main`. |
| `slot1` | `PosicaoSalva` | Memória do botão **X**: posição da base, posição da inclinação e `valida`. |
| `slot2` | `PosicaoSalva` | Memória do botão **Y**. |
| `anterior` | `DadosControle` | Cópia do estado do controle na volta anterior do `loop()`. Serve para detectar quando um botão **acabou de ser apertado** (borda de subida). |

`slot1` e `slot2` começam com `valida = false`. Assim, apertar X ou Y antes de gravar alguma posição não faz nada. Sem essa flag, o canhão iria para (0, 0).

---

## `setup()`

```cpp
Serial.begin(115200);    // monitor serial do PC
CRT_iniciar_controle();  // Serial2 a 9600 8N1, RX no GPIO 34
MOT_iniciar();           // pinos dos motores como saída, bobinas desligadas, timer de 1 ms ligado
pinMode(LED, OUTPUT);
digitalWrite(LED, HIGH);
```

Depois do `setup()`, a interrupção de 1 ms já está rodando. Mas os motores ficam parados até chegar o primeiro pacote válido do controle.

---

## `loop()` — passo a passo

O `loop()` roda o mais rápido possível, sem nenhum `delay()`. A cada volta, ele faz o que está abaixo, nesta ordem.

### 1. Ler o controle

```cpp
CTR_coletar_dados_controle(controle);
```

A função lê todos os bytes que chegaram na `Serial2`, monta os pacotes e atualiza a struct `controle` (botões, Ax, Ay e `conectado`).

### 2. Monitor serial

Esta parte vem **antes** dos `return` dos passos seguintes. Assim, os graus continuam aparecendo durante o estado de segurança e durante os movimentos automáticos (B, X, Y).

**Graus dos eixos.** A cada 200 ms, o código calcula `MOT_graus()` dos dois motores e imprime só se algum valor mudou desde a última impressão. Isso dá **no máximo 5 impressões por segundo** e **só quando a posição muda**. As variáveis `grausBase` e `grausInc` são `static`, então guardam o último valor impresso. Elas começam em 999 para forçar a primeira impressão.

```
Base: 12.3 graus | Inclinacao: -4.6 graus
```

**Estatísticas.** A cada 3000 ms, o código imprime `pacotesValidos` e `bytesDescartados` e depois **zera os dois**. Portanto, o número mostrado é o que aconteceu nos últimos 3 s.

```
Pacotes validos:   612 | Bytes descartados:     0
```

Os tempos são medidos com `millis() - tAnterior >= período`, que não bloqueia o programa.

### 3. Estado de segurança

```cpp
if (!controle.conectado) {
    MOT_parar();             // dir = 0, indoParaAlvo = false, bobinas desligadas nos dois motores
    digitalWrite(LED, LOW);
    anterior = controle;
    return;                  // ignora todo o resto: botões e joystick
}
```

`controle.conectado` vira `false` quando passam **300 ms sem pacote válido** (isso é feito dentro do `CTR`). Enquanto isso durar, o `return` impede qualquer comando de movimento. O sistema só volta ao normal quando chega um pacote válido de novo.

O `MOT_parar()` também cancela um movimento automático que estivesse em andamento.

### 4. Bordas dos botões

```cpp
bool apertouX = controle.X && !anterior.X;
bool apertouY = controle.Y && !anterior.Y;
bool apertouB = controle.B && !anterior.B;
anterior = controle;
```

Cada variável só fica `true` na volta em que o botão passa de solto para apertado. Isso evita que segurar o botão dispare a função várias vezes.

Os botões **L** e **R** não precisam disso, porque o que importa neles é se estão **sendo segurados**.

### 5. Botões

| Condição | Ação |
|---|---|
| Apertou X **com R segurado** | `MOT_salvarPosicao(slot1)`: grava a posição atual na memória X |
| Apertou X **sem R** | `MOT_irParaPosicaoSalva(slot1)`: vai até a posição X, se ela for válida |
| Apertou Y **com R segurado** | `MOT_salvarPosicao(slot2)` |
| Apertou Y **sem R** | `MOT_irParaPosicaoSalva(slot2)` |
| Apertou B | `MOT_retornarCentro()`: os dois eixos voltam ao passo 0 |

As funções de "ir para" só **configuram** o movimento: alvo, intervalo e `indoParaAlvo = true`. Quem anda até o alvo é a interrupção do timer. Os dois eixos se movem ao mesmo tempo, com velocidades coordenadas para chegarem juntos.

### 6. Movimento automático em andamento?

```cpp
if (!MOT_chegou(motorBase) || !MOT_chegou(motorInc))
    return;   // ignora o joystick
```

`MOT_chegou()` devolve `!indoParaAlvo`. Enquanto **algum** dos eixos ainda está indo para o alvo, o joystick é ignorado. Quando um eixo chega, a interrupção põe `indoParaAlvo = false` nele. Quando os dois chegam, o controle manual volta a funcionar sozinho.

### 7. Controle manual (joystick)

```cpp
CTR_coletar_velocidades(controle);                        // Ax, Ay → velocidade_x, velocidade_y (−7 a +7)
MOT_mover(motorBase, controle.velocidade_x, controle.L);  // eixo horizontal → base
MOT_mover(motorInc,  controle.velocidade_y, controle.L);  // eixo vertical → inclinação
```

- Na zona morta, a velocidade é 0 e o motor para. As bobinas desligam sozinhas depois de 1 s parado (a interrupção cuida disso).
- `controle.L` é passado como `precisao`. Com L segurado, o intervalo entre passos fica 5× maior, ou seja, a velocidade cai para 20 %.

---

## Diagrama de estados

```
              ┌──────────────────────────┐
  ligar ────► │  SEGURANÇA               │ ◄─── 300 ms sem pacote válido
              │  motores parados,        │      (vale de qualquer estado)
              │  bobinas desligadas      │
              └────────────┬─────────────┘
                           │ pacote válido
                           ▼
              ┌──────────────────────────┐   B, ou X/Y com posição salva
              │  MANUAL (joystick)       │ ─────────────────────────────┐
              └──────────────────────────┘                              ▼
                           ▲                            ┌──────────────────────────┐
                           │  os dois eixos chegaram    │  AUTOMÁTICO              │
                           └─────────────────────────── │  (centro / posição salva)│
                                                        │  joystick ignorado       │
                                                        └──────────────────────────┘
```

R + X ou R + Y no modo manual só grava a posição e continua no modo manual.
