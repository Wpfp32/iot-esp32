# 📖 Documentação do Firmware - SMARTBIB 2.0 (ESP32)

## 📌 Visão Geral
Este repositório contém o firmware (código-fonte em C++) para o microcontrolador **ESP32** utilizado no projeto **SMARTBIB 2.0**. O dispositivo atua como o terminal físico (borda) nas salas de estudo da biblioteca do SENAC, sendo responsável pelo controle de acesso, sinalização visual e monitoramento de ociosidade, comunicando-se com a nuvem via protocolo MQTT.

## 🚀 Funcionalidades Implementadas
* **Conexão Wi-Fi e MQTT:** Comunicação em tempo real com o backend (via broker HiveMQ).
* **Controle de Acesso via RFID (MFRC522):** Leitura de carteirinhas físicas para validação de presença.
* **Prevenção de *No-Show* (Sensor PIR):** Monitoramento de movimento. Se a sala for reservada mas ficar vazia por mais de 15 minutos (configurável), o sistema libera a sala automaticamente.
* **Feedback Visual em Tempo Real:** * LEDs (Verde = Livre, Vermelho = Ocupada).
  * Display E-Ink (via barramento SPI compartilhado com o RFID).
* **Botão de Ação Manual:** Permite interagir fisicamente com a sala (emergência ou check-out forçado).

---

## 🛠️ Dependências e Bibliotecas
Para compilar este código na Arduino IDE ou simular no Wokwi, certifique-se de instalar as seguintes bibliotecas através do *Library Manager*:
1. `WiFi.h` (Nativa do pacote ESP32)
2. `SPI.h` (Nativa do pacote ESP32)
3. **`PubSubClient`** (Autor: Nick O'Leary) - Para comunicação MQTT.
4. **`MFRC522`** (Autor: GithubCommunity) - Para leitura do módulo RFID.

---

## 🔌 Mapeamento de Pinos (Pinout)
O hardware foi projetado otimizando o barramento SPI do ESP32 para alta performance e baixo consumo.

| Componente | Pino no Módulo | Pino no ESP32 (GPIO) | Função |
| :--- | :--- | :--- | :--- |
| **Barramento SPI** | SCK / CLK | `GPIO 18` | Clock compartilhado (RFID e E-ink) |
| **Barramento SPI** | MOSI / DIN | `GPIO 23` | Dados Master-Out compartilhado |
| **Barramento SPI** | MISO | `GPIO 19` | Dados Master-In compartilhado |
| **Leitor RFID** | SDA / CS | `GPIO 5` | Seleção do Chip (Chip Select) |
| **Leitor RFID** | RST | `GPIO 22` | Reset do Módulo RFID |
| **Display E-Ink** | CS | `GPIO 15` | Seleção do Chip (Chip Select) |
| **Display E-Ink** | D/C | `GPIO 21` | Data / Command |
| **Sensor PIR** | OUT / Sinal | `GPIO 13` | Entrada digital (Detector de Movimento) |
| **LED Verde** | Anodo (+) | `GPIO 2` | Saída (Indicador de sala Livre) |
| **LED Vermelho**| Anodo (+) | `GPIO 3` | Saída (Indicador de sala Ocupada) |
| **Botão Físico**| Sinal | `GPIO 4` | Entrada com Resistor Pull-Up (Interrupt) |

---

## ☁️ Configurações de Nuvem (MQTT)
O ESP32 envia e recebe informações estruturadas em formato `JSON`. 

* **Broker Utilizado:** `broker.hivemq.com` (Porta: 1883)
* **Tópico de Inscrição (Subscribe):** `senac/biblioteca/sala1/comando`
  * O que faz: Escuta o backend. Se receber a string `"ocupar"` ou `"liberar"`, altera o estado físico da sala.
* **Tópico de Publicação (Publish):** `senac/biblioteca/sala1/status`
  * O que faz: Avisa o backend sobre o estado atual.
  * Formato enviado: `{"sala":1, "status":"ocupada"}` ou `{"sala":1, "status":"livre"}`

---

## ⚙️ Como executar a simulação (Wokwi)
1. Acesse a plataforma [Wokwi](https://wokwi.com/).
2. Crie um novo projeto "ESP32".
3. Copie todo o código do arquivo `sketch.ino` deste repositório para o editor online.
4. Adicione os componentes listados no diagrama e faça a fiação conforme a tabela de Pinos acima.
5. Adicione as bibliotecas `PubSubClient` e `MFRC522` na aba *Library Manager*.
6. Inicie a simulação clicando no botão *Play*.
