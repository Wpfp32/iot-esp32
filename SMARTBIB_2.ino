#include <WiFi.h>
#include <PubSubClient.h>
#include <SPI.h>
#include <MFRC522.h>

// ==========================================
// 1. MAPEAMENTO DE PINOS (Conforme SMARTBIB 2.0)
// ==========================================
// Barramento SPI
#define SCK_PIN   18
#define MOSI_PIN  23
#define MISO_PIN  19

// Módulo RFID
#define RFID_CS   5
#define RFID_RST  22

// Display E-Ink (Pinos de controle)
#define EINK_CS   15
#define EINK_DC   21
#define EINK_RST  14
#define EINK_BUSY 27

// Sensores e Atuadores
#define PIR_PIN   13
#define LED_GREEN 2
#define LED_RED   3
#define BTN_PIN   4

// ==========================================
// 2. CONFIGURAÇÕES DE NUVEM (Wi-Fi e MQTT)
// ==========================================
// Credenciais Wi-Fi (Padrão para o simulador Wokwi)
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// Configurações do Broker MQTT (HiveMQ)
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

// Tópicos MQTT baseados na documentação do projeto
const char* topico_pub = "senac/biblioteca/sala1/status";
const char* topico_sub = "senac/biblioteca/sala1/comando";

WiFiClient espClient;
PubSubClient client(espClient);

// ==========================================
// 3. OBJETOS GLOBAIS
// ==========================================
MFRC522 rfid(RFID_CS, RFID_RST);
bool salaOcupada = false;
unsigned long tempoUltimoMovimento = 0;
const unsigned long TEMPO_LIMITE_AUSENCIA = 15000; // 15 segundos (simulação)

// ==========================================
// 4. DECLARAÇÃO DE FUNÇÕES
// ==========================================
void setup_wifi();
void reconnect();
void callback(char* topic, byte* payload, unsigned int length);
void ocuparSala();
void liberarSala();
void atualizarDisplayEink(String status);
void verificarBotao();
void verificarRFID();
void verificarPresencaPIR();

// ==========================================
// 5. CONFIGURAÇÃO INICIAL (SETUP)
// ==========================================
void setup() {
  Serial.begin(115200);
  
  // Configuração dos Pinos
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  
  // Inicialização do barramento SPI e do RFID
  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN);
  rfid.PCD_Init();
  
  // Pinos do E-Ink como saída (Simulação)
  pinMode(EINK_CS, OUTPUT);
  pinMode(EINK_DC, OUTPUT);
  pinMode(EINK_RST, OUTPUT);
  pinMode(EINK_BUSY, INPUT);

  // Inicializa o Wi-Fi e MQTT
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  // Estado Inicial
  liberarSala();
  Serial.println("--- SMARTBIB 2.0 INICIADO ---");
  Serial.println("Aproxime a carteirinha RFID para reservar/ocupar.");
}

// ==========================================
// 6. LOOP PRINCIPAL
// ==========================================
void loop() {
  // Mantém a conexão MQTT ativa
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  verificarBotao();
  verificarRFID();
  
  if (salaOcupada) {
    verificarPresencaPIR();
  }
  
  delay(100); // Estabilidade da simulação
}

// ==========================================
// 7. FUNÇÕES DE REDE E NUVEM (Wi-Fi/MQTT)
// ==========================================
void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando-se à rede Wi-Fi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("Wi-Fi Conectado!");
  Serial.print("Endereço IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  // Entra em loop até conectar ao broker MQTT
  while (!client.connected()) {
    Serial.print("Tentando conexão MQTT...");
    // Cria um ID de cliente aleatório
    String clientId = "ESP32Client-SmartBib-";
    clientId += String(random(0, 1000));
    
    // Tenta conectar
    if (client.connect(clientId.c_str())) {
      Serial.println("Conectado ao HiveMQ!");
      // Assina o tópico de comando para receber mensagens do backend
      client.subscribe(topico_sub);
    } else {
      Serial.print("Falha na conexão, rc=");
      Serial.print(client.state());
      Serial.println(" Tentando novamente em 5 segundos");
      delay(5000);
    }
  }
}

// Função que recebe as mensagens do backend (Ex: "ocupar" ou "liberar")
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("Mensagem recebida no tópico: ");
  Serial.print(topic);
  Serial.print(" | Payload: ");
  
  String msg = "";
  for (int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  Serial.println(msg);

  // Lógica para tratar os comandos recebidos do servidor
  if (msg == "ocupar" && !salaOcupada) {
    Serial.println("Comando remoto recebido: Ocupar a sala.");
    ocuparSala();
  } else if (msg == "liberar" && salaOcupada) {
    Serial.println("Comando remoto recebido: Liberar a sala.");
    liberarSala();
  }
}

// ==========================================
// 8. FUNÇÕES DE LÓGICA DO PROJETO
// ==========================================

void verificarRFID() {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    return;
  }

  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    uid += String(rfid.uid.uidByte[i] < 0x10 ? "0" : "");
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();

  Serial.print("RFID Detectado. UID: ");
  Serial.println(uid);

  if (!salaOcupada) {
    ocuparSala();
  } else {
    liberarSala();
  }
  
  delay(1000);
}

void verificarPresencaPIR() {
  int movimento = digitalRead(PIR_PIN);
  
  if (movimento == HIGH) {
    tempoUltimoMovimento = millis();
  } else {
    if (millis() - tempoUltimoMovimento > TEMPO_LIMITE_AUSENCIA) {
      Serial.println("ALERTA: Ausência prolongada detectada pelo PIR!");
      Serial.println("Executando auto-cancelamento da reserva...");
      liberarSala();
    }
  }
}

void verificarBotao() {
  if (digitalRead(BTN_PIN) == LOW) {
    Serial.println("Botão de emergência acionado!");
    if (salaOcupada) liberarSala();
    else ocuparSala();
    delay(500); 
  }
}

void ocuparSala() {
  salaOcupada = true;
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, HIGH);
  tempoUltimoMovimento = millis(); 
  
  atualizarDisplayEink("OCUPADA");
  
  // Publica o novo status para o Backend
  client.publish(topico_pub, "{\"sala\":1, \"status\":\"ocupada\"}");
  Serial.println("Status publicado via MQTT: SALA OCUPADA");
}

void liberarSala() {
  salaOcupada = false;
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);
  
  atualizarDisplayEink("LIVRE");
  
  // Publica o novo status para o Backend
  client.publish(topico_pub, "{\"sala\":1, \"status\":\"livre\"}");
  Serial.println("Status publicado via MQTT: SALA LIVRE");
}

void atualizarDisplayEink(String status) {
  digitalWrite(EINK_CS, LOW);
  // Simulação de delay de envio de dados via SPI
  delay(10);
  digitalWrite(EINK_CS, HIGH);
  
  Serial.print("[DISPLAY E-INK ATUALIZADO] Status na tela: ");
  Serial.println(status);
}