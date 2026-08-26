/* ============================================================
   DESAFIO 2 - ESTACIONAMENTO INTELIGENTE
   Curso Tecnico em Desenvolvimento de Sistemas - IoT (SENAI)

   Sensores / entradas:
     - Sensor ultrassonico HC-SR04 -> TRIG = 9, ECHO = 10
     - Potenciometro               -> A0  (define a distancia limite)
   Atuador:
     - LED + resistor 220 ohms     -> pino 3

   Regras:
     distancia > LIMITE            -> LED desligado
     LIMITE/2 < distancia <= LIMITE-> LED piscando
     distancia <= LIMITE/2         -> LED ligado continuamente

   Desafio adicional: o LED pisca CADA VEZ MAIS RAPIDO conforme
   o objeto se aproxima (intervalo variavel, sem usar delay()).
   ============================================================ */

// ---------------- Mapeamento de pinos ----------------
const uint8_t PINO_TRIG = 9;
const uint8_t PINO_ECHO = 10;
const uint8_t PINO_POT  = A0;
const uint8_t PINO_LED  = 3;

// ---------------- Parametros ----------------
const int LIMITE_MIN_CM = 5;    // menor distancia de seguranca ajustavel
const int LIMITE_MAX_CM = 50;   // maior distancia de seguranca ajustavel

const unsigned long PISCA_LENTO  = 600;  // intervalo na borda do limite (ms)
const unsigned long PISCA_RAPIDO = 60;   // intervalo perto da zona critica (ms)

const float DISTANCIA_MAXIMA = 400.0;    // alcance do HC-SR04 (cm)

// ---------------- Estado ----------------
bool ledPiscaLigado = false;
unsigned long ultimaTroca = 0;

unsigned long ultimoLog = 0;
const unsigned long INTERVALO_LOG = 300;

void setup() {
  pinMode(PINO_TRIG, OUTPUT);
  pinMode(PINO_ECHO, INPUT);
  pinMode(PINO_LED, OUTPUT);
  Serial.begin(9600);
  Serial.println(F("=== Desafio 2 - Estacionamento Inteligente ==="));
  Serial.println(F("Pot\tLimite(cm)\tDist(cm)\tEstado"));
}

/* Dispara o pulso e converte o tempo de eco em centimetros.
   Velocidade do som ~ 340 m/s -> 29,1 us por cm (ida e volta / 2). */
float medirDistanciaCm() {
  digitalWrite(PINO_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PINO_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PINO_TRIG, LOW);

  // timeout de 30 ms ~ 5 m; evita travar o loop se nao houver eco
  unsigned long duracao = pulseIn(PINO_ECHO, HIGH, 30000UL);
  if (duracao == 0) return DISTANCIA_MAXIMA;   // nada detectado

  return duracao / 58.0;
}

void loop() {
  // ---------- 1) LEITURA DAS ENTRADAS ----------
  int leituraPot = analogRead(PINO_POT);                 // 0..1023
  int limiteCm   = map(leituraPot, 0, 1023, LIMITE_MIN_CM, LIMITE_MAX_CM);
  int zonaCritica = limiteCm / 2;                        // metade do limite

  float distancia = medirDistanciaCm();

  // ---------- 2) DECISAO / ACIONAMENTO ----------
  const char* estado;

  if (distancia > limiteCm) {
    // Objeto distante -> LED desligado
    digitalWrite(PINO_LED, LOW);
    ledPiscaLigado = false;
    estado = "LIVRE (LED off)";

  } else if (distancia > zonaCritica) {
    // Objeto se aproximando -> LED piscando cada vez mais rapido
    unsigned long intervalo = (unsigned long) map(
        (long) distancia, zonaCritica, limiteCm, PISCA_RAPIDO, PISCA_LENTO);
    intervalo = constrain(intervalo, PISCA_RAPIDO, PISCA_LENTO);

    if (millis() - ultimaTroca >= intervalo) {
      ultimaTroca = millis();
      ledPiscaLigado = !ledPiscaLigado;
      digitalWrite(PINO_LED, ledPiscaLigado ? HIGH : LOW);
    }
    estado = "ALERTA (piscando)";

  } else {
    // Objeto dentro da distancia critica -> LED ligado continuamente
    digitalWrite(PINO_LED, HIGH);
    ledPiscaLigado = true;
    estado = "PARE (LED fixo)";
  }

  // ---------- 3) RASTREABILIDADE (Monitor Serial) ----------
  if (millis() - ultimoLog >= INTERVALO_LOG) {
    ultimoLog = millis();
    Serial.print(leituraPot);
    Serial.print(F("\t"));
    Serial.print(limiteCm);
    Serial.print(F("\t\t"));
    Serial.print(distancia, 1);
    Serial.print(F("\t\t"));
    Serial.println(estado);
  }

  delay(20);   // pequeno intervalo entre disparos do ultrassom
}
