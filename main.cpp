// ===========================================
// Robô Sumo — Versão Reescrita com Nova Lógica
// Estratégia: Varredura Setorizada + Ajuste Suave
// ===========================================

// ---- Pinos dos motores ----
int mA_f = 9;
int mA_t = 6;
int mB_f = 5;
int mB_t = 3;

// ---- Sensor Ultrassônico ----
int pTrig = 11;
int pEcho = 10;

// ---- Sensores de linha ----
int sEsq = A0;
int sDir = A1;

// ---- Botão ----
int pStart = 12;

// ---- Parâmetros ----
int ref_limite = 600;
int alvo_perto = 12;      // ataque
int alvo_visivel = 80;    // aproximação
int vel_total = 255;
int vel_normal = 150;
int vel_back = 150;

// Controle interno
bool modoLuta = false;
int setorBusca = 0;   // 0,1,2 → alterna entre 60° para cada lado


// ======================================================
// *** Controle dos motores ***
// ======================================================

void stopRobo() {
  analogWrite(mA_f, 0);
  analogWrite(mA_t, 0);
  analogWrite(mB_f, 0);
  analogWrite(mB_t, 0);
}

void andarFrente(int v) {
  analogWrite(mA_f, v);
  analogWrite(mA_t, 0);
  analogWrite(mB_f, v);
  analogWrite(mB_t, 0);
}

void andarRe(int v) {
  analogWrite(mA_f, 0);
  analogWrite(mA_t, v);
  analogWrite(mB_f, 0);
  analogWrite(mB_t, v);
}

void viraEsq(int v) {
  analogWrite(mA_f, 0);
  analogWrite(mA_t, v);
  analogWrite(mB_f, v);
  analogWrite(mB_t, 0);
}

void viraDir(int v) {
  analogWrite(mA_f, v);
  analogWrite(mA_t, 0);
  analogWrite(mB_f, 0);
  analogWrite(mB_t, v);
}


// ======================================================
// *** Sensores ***
// ======================================================

int distancia() {
  digitalWrite(pTrig, LOW);
  delayMicroseconds(2);
  digitalWrite(pTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pTrig, LOW);

  long t = pulseIn(pEcho, HIGH, 28000);
  if (t == 0) return 0;

  return (t * 0.034 / 2);
}

int mediaRef(int p) {
  long soma = 0;
  for (int i = 0; i < 4; i++) {
    soma += analogRead(p);
    delay(3);
  }
  return soma / 4;
}


// ======================================================
// *** Funções auxiliares de comportamento ***
// ======================================================

// Borda → recuo + curva suave
void escaparBorda(bool esq, bool dir) {
  Serial.println("⚠ Saída detectada!");

  andarRe(vel_back);
  delay(220);

  if (esq && !dir) {
    Serial.println("Virando DIREITA suave");
    viraDir(vel_back);
    delay(260);
  } 
  else if (dir && !esq) {
    Serial.println("Virando ESQUERDA suave");
    viraEsq(vel_back);
    delay(260);
  } 
  else {
    Serial.println("Curva padrão para direita");
    viraDir(vel_back);
    delay(250);
  }
}


// Nova busca: varredura em setores
void buscaInimigo() {

  Serial.print("Buscando no setor ");
  Serial.println(setorBusca);

  switch (setorBusca) {
    case 0:
      viraEsq(vel_normal);
      delay(140);
      break;
    case 1:
      viraDir(vel_normal);
      delay(140);
      break;
    case 2:
      virarEsqMicro(); // micro-scan
      break;
  }

  stopRobo();
  setorBusca++;
  if (setorBusca > 2) setorBusca = 0;
}

void virarEsqMicro() {
  viraEsq(vel_normal);
  delay(70);
}


// ======================================================
// *** Lógica principal ***
// ======================================================

void comportamentoNovo() {

  int d = distancia();
  int lE = mediaRef(sEsq);
  int lD = mediaRef(sDir);

  bool bordaE = lE <= ref_limite;
  bool bordaD = lD <= ref_limite;

  Serial.print("Dist: ");
  Serial.print(d);
  Serial.print(" | E: ");
  Serial.print(lE);
  Serial.print(" | D: ");
  Serial.println(lD);

  // ---- Bordas ----
  if (bordaE || bordaD) {
    escaparBorda(bordaE, bordaD);
    stopRobo();
    return;
  }

  // ---- Ataque direto ----
  if (d > 0 && d <= alvo_perto) {
    Serial.println("🔥 ATAQUE TOTAL!");
    andarFrente(vel_total);
    return;
  }

  // ---- Aproximação ----
  if (d > alvo_perto && d <= alvo_visivel) {
    Serial.println("➡ Aproximando...");
    andarFrente(vel_normal);
    return;
  }

  // ---- Busca nova (varredura 60°) ----
  Serial.println("🔍 Varredura setorizada...");
  buscaInimigo();
}


// ======================================================
// Setup
// ======================================================

void setup() {
  Serial.begin(9600);

  pinMode(pStart, INPUT_PULLUP);
  pinMode(pTrig, OUTPUT);
  pinMode(pEcho, INPUT);

  pinMode(mA_f, OUTPUT);
  pinMode(mA_t, OUTPUT);
  pinMode(mB_f, OUTPUT);
  pinMode(mB_t, OUTPUT);

  stopRobo();
  Serial.println("Robô pronto! Pressione o botão...");
}


// ======================================================
// Loop
// ======================================================

void loop() {
  
  if (!modoLuta && digitalRead(pStart) == LOW) {
    Serial.println("Iniciando em 3...");
    delay(3000);
    Serial.println("LUTA!");
    modoLuta = true;
  }

  if (modoLuta) comportamentoNovo();
}
