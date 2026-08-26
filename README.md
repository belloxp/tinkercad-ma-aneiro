# Avaliação Prática 3 — Internet das Coisas (SENAI/SC)

Três sistemas de automação em Arduino, prototipados no Tinkercad.

| # | Sistema | Pasta | Projeto Tinkercad |
|---|---------|-------|-------------------|
| 1 | Iluminação Inteligente | [desafio1_iluminacao_inteligente/](desafio1_iluminacao_inteligente/) | https://www.tinkercad.com/things/jwHdHar9EV8/editel?sharecode=Iy7wNpA93w_fA9DEhAvruGYAlQEhl4R2SGTzNvHpVuk |
| 2 | Estacionamento Inteligente | [desafio2_estacionamento_inteligente/](desafio2_estacionamento_inteligente/) | https://www.tinkercad.com/things/apGWifr7sBF/editel?sharecode=NyN88EDGMvNQY6dih_iRFjV_BkLlw9ukdIiYKLzuypY |
| 3 | Ambiente Inteligente (Estufa) | [desafio3_ambiente_inteligente/](desafio3_ambiente_inteligente/) | https://www.tinkercad.com/things/4gektQIUOsP/editel?sharecode=sZERZTmxD-f-uQWtUo1IM8u-FwdVbB9LWeCGGnpcwPY |

> Confira no Tinkercad se cada link corresponde ao desafio indicado; se a ordem
> estiver diferente, basta colar o `.ino` correspondente no projeto certo.

---

## Desafio 1 — Iluminação Inteligente

### Componentes
Arduino Uno · PIR (sensor de movimento) · LDR (fotorresistor) · resistor 10 kΩ ·
LED · resistor 220 Ω

### Ligações

| Componente | Terminal | Vai para |
|---|---|---|
| PIR | VCC (esquerdo) | 5V |
| PIR | SIG (central) | pino **2** |
| PIR | GND (direito) | GND |
| LDR | terminal 1 | 5V |
| LDR | terminal 2 | **A0** e resistor 10 kΩ |
| Resistor 10 kΩ | outra ponta | GND |
| LED | ânodo (perna longa) | resistor 220 Ω → pino **9** |
| LED | cátodo (perna curta) | GND |

O LDR forma um divisor de tensão: **mais luz → leitura maior** em A0.

### Lógica

```
sem presença                         -> LED apagado
presença + leitura > 630 (claro)     -> LED apagado
presença + leitura <= 300 (escuro)   -> LED no brilho máximo (PWM 255)
presença + 300..600 (penumbra)       -> brilho proporcional (255 -> 40)
```

Detalhes de projeto:

- **Histerese de 30** no limiar de claro/escuro, para o LED não oscilar na fronteira.
- **Retenção de 5 s** após o último pulso do PIR (o PIR gera pulsos curtos; sem
  retenção a luz apagaria com a pessoa parada).
- **PWM** atende ao requisito da avaliação de "diferentes comportamentos por
  intensidade": quanto mais escuro, mais forte a luz artificial.

### Quadro de testes

| Cenário | Presença | Valor A0 (LDR) | Estado esperado | Estado observado |
|---|---|---|---|---|
| Sala vazia à noite | não | ~120 | LED apagado | |
| Pessoa entra no escuro | sim | ~120 | LED aceso, brilho máx. | |
| Pessoa presente, penumbra | sim | ~450 | LED aceso, brilho médio | |
| Pessoa presente, dia claro | sim | ~850 | LED apagado | |
| Pessoa sai (após 5 s) | não | ~120 | LED apaga | |

---

## Desafio 2 — Estacionamento Inteligente

### Componentes
Arduino Uno · sensor ultrassônico HC-SR04 · potenciômetro · LED · resistor 220 Ω

### Ligações

| Componente | Terminal | Vai para |
|---|---|---|
| Ultrassônico | VCC | 5V |
| Ultrassônico | TRIG | pino **9** |
| Ultrassônico | ECHO | pino **10** |
| Ultrassônico | GND | GND |
| Potenciômetro | terminal 1 | 5V |
| Potenciômetro | cursor (meio) | **A0** |
| Potenciômetro | terminal 2 | GND |
| LED | ânodo | resistor 220 Ω → pino **3** |
| LED | cátodo | GND |

> Se o componente usado for o **ultrassônico de 3 pinos** do Tinkercad (SIG único),
> ligue SIG ao pino 9 e troque `medirDistanciaCm()` por uma versão que faz
> `pinMode(SIG, OUTPUT)` para o pulso e `pinMode(SIG, INPUT)` para o `pulseIn`.

### Lógica

O potenciômetro define o **limite de segurança** entre 5 cm e 50 cm:

```
distância > limite             -> LED apagado
limite/2 < distância <= limite -> LED piscando (mais rápido quanto mais perto)
distância <= limite/2          -> LED aceso fixo
```

O intervalo de pisca é interpolado com `map()` de **600 ms** (na borda do limite)
até **60 ms** (junto da zona crítica). O pisca usa `millis()` em vez de `delay()`,
para que a medição do ultrassom continue acontecendo enquanto o LED pisca.

### Quadro de testes

| Cenário | Pot. (limite) | Distância | Estado esperado | Estado observado |
|---|---|---|---|---|
| Vaga livre | 20 cm | 60 cm | LED apagado | |
| Aproximando | 20 cm | 18 cm | LED piscando lento | |
| Quase no limite | 20 cm | 12 cm | LED piscando rápido | |
| Zona crítica | 20 cm | 6 cm | LED aceso fixo | |
| Limite reduzido | 10 cm | 18 cm | LED apagado (fora do limite) | |
| Limite ampliado | 45 cm | 40 cm | LED piscando lento | |

---

## Desafio 3 — Ambiente Inteligente (Estufa)

### Componentes
Arduino Uno · sensor de temperatura TMP36 · potenciômetro (simula umidade) ·
LED verde, amarelo e vermelho · 3 resistores 220 Ω

> O Tinkercad **não possui sensor de umidade (DHT11)** na biblioteca de
> componentes. A umidade é simulada por um potenciômetro em A1, mapeado para
> 0–100 % UR. A conversão está isolada na função `lerUmidade()`: para um sensor
> real, troca-se apenas o corpo dessa função.

### Ligações

| Componente | Terminal | Vai para |
|---|---|---|
| TMP36 | esquerdo (+Vs) | 5V |
| TMP36 | central (Vout) | **A0** |
| TMP36 | direito (GND) | GND |
| Potenciômetro (umidade) | terminal 1 / cursor / terminal 2 | 5V / **A1** / GND |
| LED verde | ânodo | resistor 220 Ω → pino **11** |
| LED amarelo | ânodo | resistor 220 Ω → pino **12** |
| LED vermelho | ânodo | resistor 220 Ω → pino **13** |
| Todos os LEDs | cátodo | GND |

### Valores de referência
Temperatura ideal **18 °C a 30 °C** · Umidade ideal **40 % a 80 % UR**

### Lógica de sinalização

| Condição | Verde | Amarelo | Vermelho |
|---|---|---|---|
| Tudo dentro da faixa | aceso | — | — |
| Temperatura alta | — | — | aceso fixo |
| Temperatura baixa | — | — | piscando (800 ms) |
| Umidade baixa | — | aceso fixo | — |
| Umidade alta | — | piscando (800 ms) | — |
| **Temperatura + umidade fora ao mesmo tempo** | — | alternando com o vermelho a cada 250 ms | alternando com o amarelo a cada 250 ms |

O **desafio adicional** (duas condições simultâneas) é resolvido pelo pisca
*alternado* vermelho/amarelo: o padrão é visualmente distinto de qualquer alerta
isolado, e o Monitor Serial imprime qual combinação está ativa
(ex.: `ALARME: temp ALTA + umidade BAIXA`).

Ambas as grandezas usam **histerese** (0,5 °C e 2 % UR) para não piscar no limite.

### Monitor Serial (exigido pela avaliação)

9600 baud. Formato:

```
Temp(C)  Umid(%)  Verde  Amarelo  Vermelho  Estado
24.5     61.2     ON     off      off       ADEQUADO
33.1     61.2     off    off      ON        TEMPERATURA ALTA
33.1     22.0     off    ON       off       ALARME: temp ALTA + umidade BAIXA
```

### Quadro de testes

| Cenário | Temp | Umidade | Estado esperado | Estado observado |
|---|---|---|---|---|
| Estufa em condição ideal | 24 °C | 60 % | Verde aceso | |
| Calor excessivo | 35 °C | 60 % | Vermelho fixo | |
| Frio excessivo | 12 °C | 60 % | Vermelho piscando | |
| Ar seco | 24 °C | 25 % | Amarelo fixo | |
| Ar saturado | 24 °C | 92 % | Amarelo piscando | |
| Calor + ar seco | 35 °C | 25 % | Vermelho e amarelo alternando | |
| Volta ao normal | 24 °C | 60 % | Verde aceso | |

---

## Roteiro dos vídeos

**Desafio 1 (≈2 min)** — mostrar o circuito e nomear os componentes; explicar que o
PIR é uma entrada **digital** (HIGH/LOW) e o LDR uma entrada **analógica** (0–1023
via divisor de tensão); rodar a simulação e demonstrar os quatro casos da tabela,
apontando a leitura no Monitor Serial em cada um; destacar o brilho variando na
penumbra e explicar a retenção de 5 s do PIR.

**Desafio 2 (≈3 min)** — (a) com o potenciômetro fixo, mover o obstáculo e mostrar
apagado → piscando → piscando rápido → fixo; (b) manter o obstáculo parado e girar
o potenciômetro, mostrando o mesmo objeto mudar de estado; (c) explicar que o
potenciômetro é lido em A0 e convertido por `map()` para o limite em cm, e que a
metade desse limite define a zona crítica — ou seja, o usuário reconfigura o
sistema sem alterar o código.

**Desafio 3 (≈3 min)** — variar a temperatura no TMP36 percorrendo frio/ideal/quente;
variar a umidade percorrendo seco/ideal/saturado; provocar as duas condições juntas
e mostrar o pisca alternado; explicar a leitura do TMP36
(`T = (V − 0,5) × 100`), os valores de referência escolhidos, a histerese e o
registro das leituras no Monitor Serial.
