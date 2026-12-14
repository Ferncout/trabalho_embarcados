# Biblioteca `CTR` — Controle (joystick + 8 botões)

Esta biblioteca recebe o estado do controle pela UART e o entrega pronto para o `main`:

- os 8 botões;
- os eixos Ax e Ay (0 a 255);
- as velocidades (−7 a +7);
- se o controle está conectado.

| Arquivo | Conteúdo |
|---|---|
| `CTR.h` | Constantes (`CENTRO`, `ZONA_MORTA`), struct `DadosControle`, variáveis `extern` e declaração das funções |
| `CTR.cpp` | Buffer do pacote, contadores, montagem dos pacotes, timeout e cálculo das velocidades |

---

## Comunicação

- O controle (um ATmega328P) **só transmite**. Ele manda pacotes de 4 bytes sem parar.
- A configuração é **9600 baud, 8N1**: 8 bits de dados, sem paridade, 1 stop bit.
- O TX do controle chega ao **GPIO 34** da ESP32 passando por um divisor de tensão (de 5 V para cerca de 3,4 V).
- O periférico de UART da ESP32 cuida dos bits (start, dados, stop) e entrega bytes prontos. Eles são lidos com `Serial2.read()`, como o enunciado permite.
- O que o periférico **não** sabe é onde cada pacote começa e termina. Essa parte é feita pelo firmware, usando os cabeçalhos.

### Formato do pacote

Os 2 bits mais significativos de cada byte são o cabeçalho:

| Byte | 7–6 | 5 | 4 | 3 | 2 | 1 | 0 |
|---|---|---|---|---|---|---|---|
| 1 | **00** | X | Y | B | A | L | R |
| 2 | **01** | start | bt | Ax[7] | Ax[6] | Ax[5] | Ax[4] |
| 3 | **10** | Ax[3] | Ax[2] | Ax[1] | Ax[0] | Ay[7] | Ay[6] |
| 4 | **11** | Ay[5] | Ay[4] | Ay[3] | Ay[2] | Ay[1] | Ay[0] |

---

## `CTR.h`

### Constantes

| Constante | Valor | Significado |
|---|---|---|
| `CENTRO` | 128 | Leitura aproximada dos eixos com o joystick solto |
| `ZONA_MORTA` | 16 | Meia largura da zona morta em torno do centro |

### `struct DadosControle`

| Campo | Tipo | Significado |
|---|---|---|
| `Ax`, `Ay` | `uint8_t` | Eixos do joystick (0 a 255). Começam em 128. |
| `velocidade_x`, `velocidade_y` | `int8_t` | Velocidade de −7 a +7, calculada a partir dos eixos |
| `X`, `Y`, `B`, `A`, `L`, `R` | `bool` | Botões do byte 1 |
| `start`, `bt_jst` | `bool` | Botão start e clique do joystick (byte 2) |
| `conectado` | `bool` | `true` se chegou um pacote válido nos últimos 300 ms |

### Variáveis globais (`extern`)

| Variável | Significado |
|---|---|
| `controle` | Instância única de `DadosControle`, usada pelo `main` |
| `pacotesValidos` | Contador de pacotes completos recebidos |
| `bytesDescartados` | Contador de bytes jogados fora (fora de ordem ou de pacote incompleto) |
| `movimentando` | Usada só por `CTR_verificar_movimento()`, que é uma função auxiliar. É definida no `main.cpp`. |

O `main` imprime os contadores a cada 3 s e depois os zera.

---

## Funções

### `CRT_iniciar_controle()`

```cpp
Serial2.begin(9600, SERIAL_8N1, TX_CONTROLE);   // TX_CONTROLE = 34, que é o pino RX da ESP32
```

Deve ser chamada no `setup()`. O nome `TX_CONTROLE` se refere ao fio de TX **do controle**, que é a entrada RX da ESP32. O GPIO 34 só funciona como entrada, o que basta aqui.

### `bool CTR_coletar_dados_controle(DadosControle &controle)`

É chamada a cada volta do `loop()`. Lê **todos** os bytes disponíveis na `Serial2` e devolve `true` se pelo menos um pacote completo chegou nessa chamada.

O estado da montagem fica em duas variáveis globais do `.cpp`:

- `pacote[4]`: bytes do pacote atual;
- `indicePacote`: quantos bytes já foram guardados, e portanto qual cabeçalho se espera a seguir.

Para cada byte lido:

```
cabecalho = byte >> 6

se cabecalho == 00:                       (início de pacote)
    bytesDescartados += indicePacote      (bytes de um pacote anterior incompleto)
    pacote[0] = byte; indicePacote = 1
    próximo byte

se indicePacote == 0 ou cabecalho != indicePacote:     (fora de ordem)
    bytesDescartados += indicePacote + 1  (o pacote parcial + este byte)
    indicePacote = 0
    próximo byte

pacote[indicePacote] = byte; indicePacote++

se indicePacote == 4:                     (pacote completo e na ordem 00, 01, 10, 11)
    extrai os botões e os eixos
    conectado = true; pacotesValidos++
    ultimoPacoteValido = millis()
    indicePacote = 0
```

O truque está em comparar o cabeçalho com o próprio `indicePacote`. Depois de guardar o byte 00, `indicePacote` vale 1, então o próximo byte precisa ter cabeçalho 01. Depois vem 10 (2) e depois 11 (3). Qualquer outra coisa é descartada.

Isso resolve os casos do enunciado:

- **Começar a ouvir no meio de um pacote:** os bytes 01, 10 e 11 que chegam antes do primeiro 00 são descartados.
- **Byte perdido** (por exemplo, 00, 10, …): o 10 chega quando se esperava 01. O pacote é descartado e a montagem recomeça no próximo 00.
- **Pacote incompleto seguido de um novo 00:** os bytes já guardados são contados como descartados e um pacote novo começa.

**Extração dos dados:**

```cpp
// Byte 1: botões
controle.X = (pacote[0] >> 5) & 1;   controle.Y = (pacote[0] >> 4) & 1;
controle.B = (pacote[0] >> 3) & 1;   controle.A = (pacote[0] >> 2) & 1;
controle.L = (pacote[0] >> 1) & 1;   controle.R =  pacote[0]       & 1;

// Byte 2: start e clique do joystick
controle.start  = (pacote[1] >> 5) & 1;
controle.bt_jst = (pacote[1] >> 4) & 1;

// Eixos: remontados a partir de dois bytes cada
controle.Ax = ((pacote[1] & 0x0F) << 4) | ((pacote[2] >> 2) & 0x0F);  // Ax[7:4] do byte 2 + Ax[3:0] do byte 3
controle.Ay = ((pacote[2] & 0x03) << 6) | ( pacote[3]       & 0x3F);  // Ay[7:6] do byte 3 + Ay[5:0] do byte 4
```

- `>> n` traz o bit desejado para a posição 0, e `& 1` isola esse bit.
- `& 0x0F`, `& 0x03` e `& 0x3F` são máscaras que mantêm só os bits de dados e eliminam o cabeçalho.
- `<< n` coloca cada pedaço na posição certa, e `|` junta os pedaços.

**Timeout (300 ms):** no fim da função, se `millis() - ultimoPacoteValido >= 300`, o código faz `controle.conectado = false`. O `main` então entra no estado de segurança: para os motores, desliga as bobinas e ignora comandos. A primeira chegada de um pacote válido põe `conectado = true` de novo.

### `void CTR_coletar_velocidades(DadosControle &controle)`

Converte cada eixo (0 a 255) numa velocidade de **−7 a +7**, dividindo a faixa em 16 blocos de 16 valores:

```cpp
faixa = eixo / 16;            // 0 a 15
se faixa < 7:  velocidade = faixa - 7;   // 0 a 6   → −7 a −1
se faixa > 8:  velocidade = faixa - 8;   // 9 a 15  → +1 a +7
senão (7 ou 8): velocidade = 0;          // zona morta
```

| Leitura do eixo | 0–15 | 16–31 | … | 96–111 | **112–143** | 144–159 | … | 240–255 |
|---|---|---|---|---|---|---|---|---|
| Velocidade | −7 | −6 | … | −1 | **0** | +1 | … | +7 |

- A **zona morta** é 128 ± 16 (de 112 a 143). Pequenas variações do joystick solto não movem os motores.
- Fora dela, a velocidade cresce em 7 degraus conforme a alavanca se afasta do centro, e o sinal dá o sentido.
- O `MOT` converte cada degrau no intervalo entre passos (tabela `INTERVALO_FAIXA`).

### Funções auxiliares (usadas para depuração, não chamadas no `main`)

| Função | O que faz |
|---|---|
| `CTR_verificar_movimento(controle, movimentando)` | Põe `movimentando = true` se algum eixo está fora da zona morta |
| `CTR_visualizar_controle(controle)` | Imprime no monitor serial o estado dos botões e dos eixos. Foi útil para descobrir para que lado cada eixo cresce. |
