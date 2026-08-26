/* ============================================================
   DESAFIO 3 - AMBIENTE INTELIGENTE (ESTUFA)
   Curso Tecnico em Desenvolvimento de Sistemas - IoT (SENAI)

   Entradas:
     - Sensor de temperatura TMP36   -> A0
     - Sensor de umidade             -> A1
       (o Tinkercad nao possui DHT11; a umidade e simulada por um
        potenciometro ligado em A1, que representa 0% a 100% UR.
        A conversao esta isolada na funcao lerUmidade(), bastando
        troca-la caso um sensor real seja usado.)
   Saidas:
     - LED VERDE    -> pino 11   (condicao adequada)
     - LED AMARELO  -> pino 12   (umidade inadequada)
     - LED VERMELHO -> pino 13   (temperatura inadequada)
     - Monitor Serial: registro das leituras e do estado do sistema

   Regras:
     Temp e umidade dentro da faixa -> LED verde ligado
     Temperatura acima do limite    -> LED vermelho ligado (fixo)
     Temperatura abaixo do limite   -> LED vermelho piscando lento
     Umidade abaixo do limite       -> LED amarelo ligado (fixo)
     Umidade acima do limite        -> LED amarelo piscando lento

   Desafio adicional (condicoes simultaneas):
     Quando temperatura E umidade estao fora da faixa ao mesmo
     tempo, vermelho e amarelo piscam ALTERNADAMENTE (efeito de
     alarme), deixando claro que ha duas condicoes ativas.
   ============================================================ */

// ---------------- Mapeamento de pinos ----------------
const uint8_t PINO_TEMP    = A0;
const uint8_t PINO_UMID    = A1;
const uint8_t LED_VERDE    = 11;
const uint8_t LED_AMARELO  = 12;
const uint8_t LED_VERMELHO = 13;

// ---------------- Valores de referencia da estufa ----------------
const float TEMP_MIN = 18.0;   // graus Celsius
const float TEMP_MAX = 30.0;
const float UMID_MIN = 40.0;   // % de umidade relativa
const float UMID_MAX = 80.0;

const float HIST_TEMP = 0.5;   // histerese para evitar oscilacao
const float HIST_UMID = 2.0;

// ---------------- Tempos ----------------
const unsigned long PISCA_SIMPLES  = 800;  // alerta unico
const unsigned long PISCA_ALTERNADO = 250; // alarme duplo
const unsigned long INTERVALO_LOG  = 1000;

// ---------------- Estado ----------------
bool tempAlta = false, tempBaixa = false;
bool umidBaixa = false, umidAlta = false;

bool faseBlink = false;
unsigned long ultimaTrocaBlink = 0;
unsigned long ultimoLog = 0;

void setup() {
  pinMode(LED_VERDE, OUTPUT);
  pinMode(LED_AMARELO, OUTPUT);
  pinMode(LED_VERMELHO, OUTPUT);
  Serial.begin(9600);
  Serial.println(F("=== Desafio 3 - Ambiente Inteligente (Estufa) ==="));
  Serial.print(F("Faixa ideal -> Temp: "));
  Serial.print(TEMP_MIN); Serial.print(F(" a ")); Serial.print(TEMP_MAX);
  Serial.print(F(" C | Umidade: "));
  Serial.print(UMID_MIN); Serial.print(F(" a ")); Serial.print(UMID_MAX);
  Serial.println(F(" %"));
  Serial.println(F("Temp(C)\tUmid(%)\tVerde\tAmarelo\tVermelho\tEstado"));
}

/* TMP36: Vout = 500 mV + 10 mV/C  ->  T = (V - 0,5) * 100 */
float lerTemperatura() {
  int leitura = analogRead(PINO_TEMP);
  float tensao = leitura * (5.0 / 1023.0);
  return (tensao - 0.5) * 100.0;
}

/* Umidade simulada pelo potenciometro: 0..1023 -> 0..100 % UR.
   Para um sensor real, substituir apenas o corpo desta funcao. */
float lerUmidade() {
  int leitura = analogRead(PINO_UMID);
  return leitura * (100.0 / 1023.0);
}

/* Comparacao com histerese: mantem o estado enquanto a grandeza
   nao ultrapassar o limite com folga, evitando LED tremendo. */
bool acima(float valor, float limite, float hist, bool estadoAtual) {
  if (estadoAtual) return valor > (limite - hist);
  return valor > (limite + hist);
}

bool abaixo(float valor, float limite, float hist, bool estadoAtual) {
  if (estadoAtual) return valor < (limite + hist);
  return valor < (limite - hist);
}

void loop() {
  // ---------- 1) LEITURA DOS SENSORES ----------
  float temperatura = lerTemperatura();
  float umidade     = lerUmidade();

  // ---------- 2) AVALIACAO DAS CONDICOES ----------
  tempAlta  = acima(temperatura, TEMP_MAX, HIST_TEMP, tempAlta);
  tempBaixa = abaixo(temperatura, TEMP_MIN, HIST_TEMP, tempBaixa);
  umidAlta  = acima(umidade, UMID_MAX, HIST_UMID, umidAlta);
  umidBaixa = abaixo(umidade, UMID_MIN, HIST_UMID, umidBaixa);

  bool problemaTemp = tempAlta || tempBaixa;
  bool problemaUmid = umidAlta || umidBaixa;
  bool ambienteOk   = !problemaTemp && !problemaUmid;

  // ---------- 3) BASE DE TEMPO PARA OS PISCAS ----------
  unsigned long periodo = (problemaTemp && problemaUmid)
                          ? PISCA_ALTERNADO : PISCA_SIMPLES;
  if (millis() - ultimaTrocaBlink >= periodo) {
    ultimaTrocaBlink = millis();
    faseBlink = !faseBlink;
  }

  // ---------- 4) ACIONAMENTO DOS LEDS ----------
  bool verde = false, amarelo = false, vermelho = false;
  const char* estado;

  if (ambienteOk) {
    verde = true;
    estado = "ADEQUADO";

  } else if (problemaTemp && problemaUmid) {
    // Duas condicoes ao mesmo tempo -> piscam alternadamente
    vermelho = faseBlink;
    amarelo  = !faseBlink;
    if      (tempAlta  && umidBaixa) estado = "ALARME: temp ALTA + umidade BAIXA";
    else if (tempAlta  && umidAlta)  estado = "ALARME: temp ALTA + umidade ALTA";
    else if (tempBaixa && umidBaixa) estado = "ALARME: temp BAIXA + umidade BAIXA";
    else                             estado = "ALARME: temp BAIXA + umidade ALTA";

  } else if (problemaTemp) {
    vermelho = tempAlta ? true : faseBlink;   // alta = fixo, baixa = piscando
    estado = tempAlta ? "TEMPERATURA ALTA" : "TEMPERATURA BAIXA";

  } else {
    amarelo = umidBaixa ? true : faseBlink;   // baixa = fixo, alta = piscando
    estado = umidBaixa ? "UMIDADE BAIXA" : "UMIDADE ALTA";
  }

  digitalWrite(LED_VERDE,    verde    ? HIGH : LOW);
  digitalWrite(LED_AMARELO,  amarelo  ? HIGH : LOW);
  digitalWrite(LED_VERMELHO, vermelho ? HIGH : LOW);

  // ---------- 5) COMUNICACAO DE DADOS (Monitor Serial) ----------
  if (millis() - ultimoLog >= INTERVALO_LOG) {
    ultimoLog = millis();
    Serial.print(temperatura, 1);  Serial.print(F("\t"));
    Serial.print(umidade, 1);      Serial.print(F("\t"));
    Serial.print(verde    ? F("ON ") : F("off")); Serial.print(F("\t"));
    Serial.print(amarelo  ? F("ON ") : F("off")); Serial.print(F("\t"));
    Serial.print(vermelho ? F("ON ") : F("off")); Serial.print(F("\t\t"));
    Serial.println(estado);
  }

  delay(50);
}
