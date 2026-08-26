/* ============================================================
   DESAFIO 1 - ILUMINACAO INTELIGENTE
   Curso Tecnico em Desenvolvimento de Sistemas - IoT (SENAI)

   Sensores:
     - PIR (presenca/movimento)  -> pino digital 2
     - LDR (luminosidade)        -> pino analogico A0
   Atuador:
     - LED + resistor 220 ohms   -> pino 9 (PWM)

   Logica exigida:
     Pessoa presente + ambiente escuro -> LED ligado
     Pessoa presente + ambiente claro  -> LED desligado
     Sem pessoa                        -> LED desligado

   Extra (exigido na avaliacao pratica): o LED tem DIFERENTES
   COMPORTAMENTOS POR INTENSIDADE - quanto mais escuro o
   ambiente, maior o brilho do LED (via PWM).
   ============================================================ */

// ---------------- Mapeamento de pinos ----------------
const uint8_t PINO_PIR = 2;   // saida digital do sensor de presenca
const uint8_t PINO_LDR = A0;  // divisor de tensao do LDR
const uint8_t PINO_LED = 9;   // pino com PWM (~)

// ---------------- Parametros de calibracao ----------------
// No divisor usado (LDR -> 5V / A0 -> 10k -> GND):
// MAIS luz = leitura MAIOR;  MENOS luz = leitura MENOR.
const int LIMIAR_ESCURO = 300;  // abaixo disso: ambiente escuro
const int LIMIAR_CLARO  = 600;  // acima disso: ambiente claro
const int HISTERESE     = 30;   // evita o LED "piscar" no limite

const int BRILHO_MAX = 255;  // brilho no escuro total
const int BRILHO_MIN = 40;   // brilho na penumbra

// Tempo que a luz permanece acesa apos o ultimo movimento (ms)
const unsigned long TEMPO_RETENCAO = 5000;

// ---------------- Estado do sistema ----------------
bool ambienteClaro = false;          // memoria para a histerese
unsigned long ultimoMovimento = 0;   // millis() da ultima deteccao
bool presencaAtiva = false;

const unsigned long INTERVALO_LOG = 500;
unsigned long ultimoLog = 0;

void setup() {
  pinMode(PINO_PIR, INPUT);
  pinMode(PINO_LED, OUTPUT);
  Serial.begin(9600);
  Serial.println(F("=== Desafio 1 - Iluminacao Inteligente ==="));
  Serial.println(F("LDR\tPresenca\tAmbiente\tBrilho"));
}

void loop() {
  // ---------- 1) LEITURA DOS SENSORES ----------
  bool movimento = digitalRead(PINO_PIR);   // HIGH = movimento detectado
  int  luz       = analogRead(PINO_LDR);    // 0..1023

  // ---------- 2) TRATAMENTO DA PRESENCA ----------
  // O PIR gera pulsos curtos. A retencao mantem a presenca
  // valida por alguns segundos apos o ultimo pulso.
  if (movimento) {
    ultimoMovimento = millis();
  }
  presencaAtiva = (millis() - ultimoMovimento) < TEMPO_RETENCAO;

  // ---------- 3) CLASSIFICACAO DA LUMINOSIDADE (com histerese) ----------
  if (ambienteClaro) {
    if (luz < (LIMIAR_CLARO - HISTERESE)) ambienteClaro = false;
  } else {
    if (luz > (LIMIAR_CLARO + HISTERESE)) ambienteClaro = true;
  }

  // ---------- 4) DECISAO / ACIONAMENTO ----------
  int brilho = 0;

  if (!presencaAtiva) {
    brilho = 0;                       // Sem pessoa -> LED desligado
  } else if (ambienteClaro) {
    brilho = 0;                       // Pessoa + claro -> LED desligado
  } else {
    // Pessoa + escuro -> LED ligado, com brilho proporcional
    if (luz <= LIMIAR_ESCURO) {
      brilho = BRILHO_MAX;            // escuro total -> brilho maximo
    } else {
      // penumbra: quanto mais luz natural, menos luz artificial
      brilho = map(luz, LIMIAR_ESCURO, LIMIAR_CLARO, BRILHO_MAX, BRILHO_MIN);
      brilho = constrain(brilho, BRILHO_MIN, BRILHO_MAX);
    }
  }

  analogWrite(PINO_LED, brilho);

  // ---------- 5) RASTREABILIDADE (Monitor Serial) ----------
  if (millis() - ultimoLog >= INTERVALO_LOG) {
    ultimoLog = millis();
    Serial.print(luz);
    Serial.print(F("\t"));
    Serial.print(presencaAtiva ? F("PRESENTE") : F("AUSENTE "));
    Serial.print(F("\t"));
    if (ambienteClaro)               Serial.print(F("CLARO   "));
    else if (luz <= LIMIAR_ESCURO)   Serial.print(F("ESCURO  "));
    else                             Serial.print(F("PENUMBRA"));
    Serial.print(F("\t"));
    Serial.println(brilho);
  }

  delay(50);
}
