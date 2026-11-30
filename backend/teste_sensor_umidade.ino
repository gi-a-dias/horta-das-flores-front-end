
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <time.h>

// Wi-Fi
const char* ssid = "Gio";
const char* password = "610v4nn4@";

// MQTT - EMQX
const char* mqtt_server = "r156dad5.ala.eu-central-1.emqxsl.com";
const int mqtt_port = 8883;

const char* mqtt_user = "Lucas";
const char* mqtt_password = "lucas-mqtt";

const char* mqtt_topic = "lab/sala/umidade_solo";

// Sensor de umidade
const int SENSOR = 34;
const int SECO = 1350;
const int MOLHADO = 800;

// Certificado EMQX
const char* root_ca = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
)EOF";

WiFiClientSecure espClient;
PubSubClient client(espClient);

unsigned long ultimaPublicacao = 0;

void conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  Serial.println("Conectando ao Wi-Fi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi conectado!");
  Serial.println(WiFi.localIP());
}

void sincronizarHorario() {
  configTime(0, 0, "pool.ntp.org", "time.google.com");

  Serial.println("Sincronizando horario...");

  while (time(nullptr) < 1700000000) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Horario sincronizado!");
}

void conectarMQTT() {
  while (!client.connected()) {
    Serial.println("Conectando ao EMQX...");

    String clientId = "ESP32-Horta-" + WiFi.macAddress();
    clientId.replace(":", "");

    if (client.connect(
        clientId.c_str(),
        mqtt_user,
        mqtt_password)) {

      Serial.println("MQTT conectado!");

    } else {
      Serial.print("Erro MQTT: ");
      Serial.println(client.state());

      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(SENSOR, INPUT);

  conectarWiFi();
  sincronizarHorario();

  espClient.setCACert(root_ca);

  client.setServer(mqtt_server, mqtt_port);
  client.setKeepAlive(30);

  conectarMQTT();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  if (!client.connected()) {
    conectarMQTT();
  }

  client.loop();

  if (millis() - ultimaPublicacao >= 2000) {
    ultimaPublicacao = millis();

    int adc = analogRead(SENSOR);

    int umidade = map(adc, SECO, MOLHADO, 0, 100);
    umidade = constrain(umidade, 0, 100);

    char mensagem[64];

    snprintf(
      mensagem,
      sizeof(mensagem),
      "{\"canteiro\":1,\"umidade\":%d}",
      umidade
    );

    Serial.print("ADC: ");
    Serial.print(adc);

    Serial.print(" | Umidade: ");
    Serial.print(umidade);
    Serial.println("%");

    if (client.publish(mqtt_topic, mensagem, true)) {
      Serial.print("MQTT publicado: ");
      Serial.println(mensagem);
    } else {
      Serial.println("Falha na publicacao MQTT");
    }
  }
}