/*
  Campus DC Natal - TESTE DO MOTOR (TB6600) E DAS LUZES
  Programa pequeno so para teste: nao precisa de botoes nem cartao.
  Ligacoes iguais ao programa completo:
    PUL+ -> D38, DIR+ -> D39, ENA+ -> D40, PUL-/DIR-/ENA- -> GND do Mega
    TB6600 VCC -> +12 V, GND -> - da fonte
    Luzes: ULN2003A IN1 -> D31, IN2 -> D33
  Monitor serie a 9600. A cada ciclo:
    luzes acendem, motor da 1 volta para um lado, luzes apagam,
    motor da 1 volta para o outro lado.
  Comandos no monitor serie (escrever a letra e Enter):
    e  -> troca o nivel do ENA (LOW / HIGH)
    l  -> mais lento     r -> mais rapido
*/
const uint8_t PUL = 38, DIR = 39, ENA = 40, LUZ1 = 31, LUZ2 = 33;
const long PULSOS_VOLTA = 1600;     // 1/8 de passo nos DIP (S1 OFF, S2 ON, S3 OFF)
uint8_t  enaNivel = LOW;            // a maioria dos TB6600: LOW (ou fio solto) = motor ligado
unsigned int intervalo = 1500;      // us entre impulsos (1500 = 25 rpm, devagar e com forca)

void lerSerie() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == 'e') { enaNivel = !enaNivel; digitalWrite(ENA, enaNivel);
                    Serial.print(F("ENA agora = ")); Serial.println(enaNivel ? F("HIGH") : F("LOW")); }
    if (c == 'l' && intervalo < 10000) { intervalo += 500; Serial.print(F("intervalo us = ")); Serial.println(intervalo); }
    if (c == 'r' && intervalo > 500)   { intervalo -= 250; Serial.print(F("intervalo us = ")); Serial.println(intervalo); }
  }
}

void volta(bool sentido) {
  digitalWrite(DIR, sentido);
  delayMicroseconds(50);
  for (long i = 0; i < PULSOS_VOLTA; i++) {
    digitalWrite(PUL, HIGH); delayMicroseconds(20);
    digitalWrite(PUL, LOW);  delayMicroseconds(intervalo);
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(PUL, OUTPUT); pinMode(DIR, OUTPUT); pinMode(ENA, OUTPUT);
  pinMode(LUZ1, OUTPUT); pinMode(LUZ2, OUTPUT);
  digitalWrite(ENA, enaNivel);
  Serial.println(F("TESTE TB6600 + LUZES (Campus DC Natal)"));
  Serial.println(F("PUL D38, DIR D39, ENA D40, luzes D31/D33. Comandos: e, l, r"));
}

void loop() {
  lerSerie();
  Serial.print(F("Luzes ACESAS, 1 volta para a frente (ENA="));
  Serial.print(enaNivel ? F("HIGH") : F("LOW")); Serial.println(F(")"));
  digitalWrite(LUZ1, HIGH); digitalWrite(LUZ2, HIGH);
  volta(true);
  delay(1000);
  lerSerie();
  Serial.println(F("Luzes APAGADAS, 1 volta para tras"));
  digitalWrite(LUZ1, LOW); digitalWrite(LUZ2, LOW);
  volta(false);
  delay(1000);
}
