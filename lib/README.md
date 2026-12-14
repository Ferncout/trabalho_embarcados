# `lib/` — Bibliotecas do projeto

O firmware se divide em duas bibliotecas próprias, que o PlatformIO compila automaticamente junto com o `src/main.cpp`.

| Biblioteca | Responsável por | Documentação |
|---|---|---|
| [`MOT/`](MOT/README.md) | Motores de passo: timer de 1 ms, sequência de fases, velocidade, limites, desligamento das bobinas, movimentos automáticos coordenados | `MOT/README.md` |
| [`CTR/`](CTR/README.md) | Controle: recepção UART a 9600 baud, montagem dos pacotes pelos cabeçalhos, botões, eixos, zona morta, timeout de 300 ms | `CTR/README.md` |

As duas incluem `include/pinos.h`, que tem o mapa de pinos da Tabela 1 do enunciado.

## Como se conectam

```
 Controle ──UART 9600──► CTR ──► struct controle ──► main.cpp ──► MOT_* (configura) ──► struct Motor
                                (botões, Ax, Ay,      (decide)                              │
                                 velocidades,                                                ▼
                                 conectado)                               timer 1 ms ► MOT_isr ► IN1–IN4
```

- O **CTR** não sabe nada dos motores. Ele só traduz bytes em botões e velocidades.
- O **MOT** não sabe nada do controle. Ele recebe velocidade, sentido e alvo e cuida dos passos.
- O **`main.cpp`** é quem liga as duas: estado de segurança, botões, modo manual e modo automático.

## Prefixos

Todas as funções públicas começam com o nome da biblioteca (`MOT_` ou `CTR_`). Assim, fica claro de onde cada uma vem quando aparece no `main.cpp`.
