// =-=-= Libs =-=-= //
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include <PubSubClient.h>
#include <Wire.h>
#include <stdio.h>
#include <time.h>

#include <Icons.h>
#include <Layout.h>

#include <ArduinoJson.h>

#include <FS.h>
#include <SD.h>
#include <SPI.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

// =-=-= Constants =-=-= //

#define PIN_SENSOR 13       // Connect This Pin to The Sensor. GPIO 13 (D7 on NodeMCU v3)
#define DEBUG_BUTTON_PIN 15 // Define debug button pin (D8 on NodeMCU v3)
#define SD_CS_PIN 5         // SD Card Chip Select Pin (D1 on NodeMCU v3)

// WiFi Network
const char *ssid = "RESENDE";
const char *password = "05071998";
const char *mqttBroker = "192.168.18.44";

// SD Card
const char *sdLogPath = "/collections.jsonl";

const byte interval = 5; // In Seconds
const int cycles = 5;

// =-=-= TLS Certificates =-=-= //

const char root_ca[] =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIDkzCCAnugAwIBAgIUExhAdxavr9MoDE+9Mv5jrycULwAwDQYJKoZIhvcNAQEL\n"
    "BQAwWTELMAkGA1UEBhMCQlIxEDAOBgNVBAgMB1NlcmdpcGUxEDAOBgNVBAcMB0Fy\n"
    "YWNhanUxDjAMBgNVBAoMBVNwYXJjMRYwFAYDVQQDDA0xOTIuMTY4LjE4LjQ0MB4X\n"
    "DTI2MDEyNjE3Mjc0M1oXDTM2MDEyNDE3Mjc0M1owWTELMAkGA1UEBhMCQlIxEDAO\n"
    "BgNVBAgMB1NlcmdpcGUxEDAOBgNVBAcMB0FyYWNhanUxDjAMBgNVBAoMBVNwYXJj\n"
    "MRYwFAYDVQQDDA0xOTIuMTY4LjE4LjQ0MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8A\n"
    "MIIBCgKCAQEA4dK8Kk5TdRb8gr2ocwsMHB/r1vu9L72walCeLmdNfEc+kFIvAOr1\n"
    "Rw4RRBNugch3PyDRa1w1v+OU+IxQJwQRItNJ+EW/csME8Bq47jcl8GS/9uzwh1h6\n"
    "pEYSZGhNRHoFYqHcIbPrznpqXxfZDei6NLo3dPKr8uA3AERf+Uhp12f40xn66xbs\n"
    "EAMForeY3535tLHmu6lpX3Uscg35OLGKyo7ZAcWY765b0YAwzYw2Anm9aGbEwg+3\n"
    "D+b+H5hy61EsRID09llpQGDUIC0nMKSlCXv/UEjXNS0gAsN5wKOH54a4QqokiuYJ\n"
    "KZ5Ma4TFnpnwRBlOQlPP3VReiato7kw97wIDAQABo1MwUTAdBgNVHQ4EFgQUCBGw\n"
    "9RxcSXA3zAMphvKEdLBcWvQwHwYDVR0jBBgwFoAUCBGw9RxcSXA3zAMphvKEdLBc\n"
    "WvQwDwYDVR0TAQH/BAUwAwEB/zANBgkqhkiG9w0BAQsFAAOCAQEAb5XKaOzPBglO\n"
    "spgnSvIVOVKfILjaM6T0ilL0nah6NSeGKRNO53Lc+ayW8KKhjiGiOtM9Qfdnr3rR\n"
    "hkFh7ZWC8DbjUVuwmUois8zxSKk4/I64YkdVo6jDMx3eESy3REwpjtLR5cXu4VEE\n"
    "9nwYMrW+bVRC/j6rCKFh6YsGCd0Z3mZv8ZtJMfriAY/qAHUg9zjjG1izCq2PpqE0\n"
    "8NmiZs8l5ev3irn7fEN/4jdz+XgPM7WI/pFD1363sB2kOzRxEBvGa3r58mTY6WB1\n"
    "2n0/DNAyRdsRQJQl1VnN9+4l/Vp08hdwVTQUT3Emkf4zu/lWIn6YQIKElrZ2VLdT\n"
    "JHEEVg5r4A==\n"
    "-----END CERTIFICATE-----\n";

const char client_crt[] =
    "-----BEGIN CERTIFICATE-----\n"
    "MIIDkTCCAnmgAwIBAgIUMlI+4b+rQLKxGGuGZf5GLus7jgwwDQYJKoZIhvcNAQEL\n"
    "BQAwWTELMAkGA1UEBhMCQlIxEDAOBgNVBAgMB1NlcmdpcGUxEDAOBgNVBAcMB0Fy\n"
    "YWNhanUxDjAMBgNVBAoMBVNwYXJjMRYwFAYDVQQDDA0xOTIuMTY4LjE4LjQ0MB4X\n"
    "DTI2MDEyOTE2MjMzN1oXDTM2MDEyNzE2MjMzN1owaDELMAkGA1UEBhMCQlIxEDAO\n"
    "BgNVBAgMB1NlcmdpcGUxEDAOBgNVBAcMB0FyYWNhanUxDjAMBgNVBAoMBVNwYXJj\n"
    "MQ0wCwYDVQQLDARNUVRUMRYwFAYDVQQDDA0xOTIuMTY4LjE4LjQ0MIIBIjANBgkq\n"
    "hkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAooTlsTo79U45+92fqPwq5spIt0gQJfRk\n"
    "jjwHMJow6Nnc/YqT3WaYHVAgDhPWAEfWgO0VR1h2Mfozwe9RHRrnz6r5SmrJJ4Fp\n"
    "/EDG75wppNZG6NmkgW/0PYVzKNT7dKv7taORqm/ohzcjx9uV4jmpAXH51G3BaJWf\n"
    "UFOS+nZym+LhJEq+Xl/qE2nxCVc8rbY3O7/IxjFS+x2qI5BEKh3VtYYTqqWZfqE2\n"
    "E+NK+9Xf/8+ePB3o8cMMBmkMS/6TViRivtSuC68/Xmw+QgPe6pDgdIjTQi8o8lZA\n"
    "kbHI5QMyhCe8XxO0ig46jq2+xVx2RGS/pL6MZNXtGX7BbAXlm1ELowIDAQABo0Iw\n"
    "QDAdBgNVHQ4EFgQUESVTfcXBmLOUT7z+xgle/q8m+QMwHwYDVR0jBBgwFoAUCBGw\n"
    "9RxcSXA3zAMphvKEdLBcWvQwDQYJKoZIhvcNAQELBQADggEBAFzG25/0mhj5dEpm\n"
    "QqcVahZHi8hXWVYddlg7cLE3GgGY94nTkQfZ8hTdfIBQ+FjiJQ9WsykxuFJkrKp1\n"
    "J+37zhmMm4d64RdBbagFwl7nb++GLyYjZ8SUqn7ZQoUc6mqoIX5aBcKF/aTEl/0j\n"
    "5tY9k56+PHaGRteCa0VDySLKnS8UurgqoRXIWzAYnH+hnjXcsJsGeudb2pGc4aq+\n"
    "fppEsG1KYfQn+Q4UmwauYS/tIhuabBGbop6EkX80itjl68LVTs8Tvae+PqXVTF8q\n"
    "QAZbVIAH4T0UqgVUIxVmbj9PwiSgCDSSFL6BXzSMn7Po839dmH7sqajX0oBO9nSY\n"
    "xe9X38w=\n"
    "-----END CERTIFICATE-----\n";

const char client_key[] =
    "-----BEGIN PRIVATE KEY-----\n"
    "MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQCihOWxOjv1Tjn7\n"
    "3Z+o/Crmyki3SBAl9GSOPAcwmjDo2dz9ipPdZpgdUCAOE9YAR9aA7RVHWHYx+jPB\n"
    "71EdGufPqvlKaskngWn8QMbvnCmk1kbo2aSBb/Q9hXMo1Pt0q/u1o5Gqb+iHNyPH\n"
    "25XiOakBcfnUbcFolZ9QU5L6dnKb4uEkSr5eX+oTafEJVzyttjc7v8jGMVL7Haoj\n"
    "kEQqHdW1hhOqpZl+oTYT40r71d//z548HejxwwwGaQxL/pNWJGK+1K4Lrz9ebD5C\n"
    "A97qkOB0iNNCLyjyVkCRscjlAzKEJ7xfE7SKDjqOrb7FXHZEZL+kvoxk1e0ZfsFs\n"
    "BeWbUQujAgMBAAECggEARN6EZ4IB/oXT1IOqMPYLSBnYjrKfBTZ3lj6h3Vq59zK7\n"
    "j0W2O1BKjcFylASb3yqSH7hYGA/Ipo0cecZsXSUVrs8JLRvrei5BN4BLzSYkD5Iu\n"
    "ImZ4a9GBcsCmeFso49wtol9aTxt1MjePlhXbgi5lDBO8huSr3SHqjSOdWT3we1YQ\n"
    "awjKkYl0W51CFePgfQegixp29THk06X251YqV2OGpHiLhu7rypB1bd6D3FcDANl4\n"
    "ZnlcMLhTdkCfe7sg0N6CBJvJTrpUoqSK/O/4d+N4qwVbUpcd9M+ifllnwKjzGYHE\n"
    "6a92gZO+y7AsLr/G7MaDGeBuHErgfU8OT1RQBlV54QKBgQDXMz2aUy0wi5ZejZL9\n"
    "R7zrkzT4DvRsKynTmv51ws0HxeqDSe+pVAeDu/YutGjx6YITdWNaxjeUhT3g/jye\n"
    "ZxWThfdxV91JS6J/9xiq+3UAmRNZn50jLO+G1amXuL9mGMIjOUxCKzM6lzefVjsv\n"
    "+LQ3PMPTPfMhQzI/unaVdSNvfQKBgQDBVMcuMuihz+67H7eBR5cqX/zqA0vaVeGs\n"
    "c26m78Kuqzfc7ZyVCvZRfztfgbFxkqE6sQguuh9uX51YPz41keOuC7d2fnhecref\n"
    "0rCZz84uQqTe2SekiooXhIqDmVMjrA/P+xQHBwsTvC5omPFc5JVJKuyZ/RnphF/L\n"
    "RHggcx2RnwKBgQCg8B098L528619APvQl3nd47VVXjnFO3KIYf2zLAARtB3yGbU2\n"
    "OTV1e3hc7Wceo7c3vi6TkHG4jPz96qSDAizMqv+msEM5sWrRsIWuOWgDDne+KvRl\n"
    "fhGUEO5IHU5mmFV36j3xrkUdqEFc1Cxnb+O2+6ansEjHs20848ITfAsIMQKBgGqw\n"
    "5YbKU3VQ8ddUhomSv4qEFGf0T7z7HiJ0RYFc2VxZYufKPVpHBW4uP87SHOGnYNCp\n"
    "9/EJh+T6YTPdGvCnRTW8g4+h9b1xo4JQ3GLVulvvLVtKDcWRKuoVm/dJ+wa5orRN\n"
    "RF0oduV6OUZB+RkhkH0jchT9B3rGMbNUYtLNlGjTAoGBAMMmBW3QVQkr1uihE4Ne\n"
    "fXUMDX/uAvLU2+BaO31xAHqsEAku7lbo3iTj1B3AXkBFIdVWHrXaV7cFQynefS/I\n"
    "dnzKdzLlbS3vKHCNBt2GLFtvL+RbXLZD4UDTwWrBXT/o88O1ozGyG7wQCQLDFLyF\n"
    "9v0uzsm/iqjSGeJ0TOepA5J8\n"
    "-----END PRIVATE KEY-----\n";

// =-=-= Variables =-=-= //

// Measure Variables
volatile byte countPulse;          // Quantity of Pulses
float freq;                        // Frequency in Hz (Pulses per Second)
float flowRate = 0;                // Value in L/min
float liters = 0;                  // Instant Water Volume
float volume = 0;                  // Accumulated Water Volume
unsigned long lastMeasureTime = 0; // Controls the measurement interval
byte i;                            // Act as a Counter Variable

// Instantaneous Mean Variables
const int flowBufferSize = 5;
float flowRateBuffer[flowBufferSize] = {0};
int flowBufferIndex = 0;
float instaMean = 0;

bool sdReady = false;
bool DEBUG = true;

String macAddress;
String serializedData; // Data to be sent to the Server

struct Measurement
{
  float flowRate;
  float totalVolume;
  byte cycleCount;
  bool batchComplete;
};

// =-=-= Prototypes =-=-= //

void initWiFi(); // Connect to the WiFi
void syncTime(); // Sync the Time with NTP Server
void initMqtt(); // Initialize the MQTT Broker
bool initSdCard();
void appendCollectionLog(float totalVolume, float lastFlowRate, unsigned long intervalSeconds, int cycleCount);
void sensorTask(void *pvParameters);
float calculateInstaMean(float newFlowRate);

void ICACHE_RAM_ATTR incpulso();

// =-=-= Objects =-=-= //

WiFiClientSecure client;
PubSubClient mqttClient(client);
JsonDocument doc;
Layout *layout;
Icons icons;
QueueHandle_t measurementQueue = nullptr;
TaskHandle_t sensorTaskHandle = nullptr;

// =-=-= Setup =-=-= //

void setup()
{
  Serial.begin(115200);

  pinMode(PIN_SENSOR, INPUT);                    // Configure pin Sensor as Input
  pinMode(DEBUG_BUTTON_PIN, INPUT);              // Configure button sensor as input
  attachInterrupt(PIN_SENSOR, incpulso, RISING); // Associate Sensor pin for Interrupt

  layout = new Layout(128, 64, -1);

  // Drawing Basic Layout on Display
  layout->beginLayout();
  layout->beginTimer();
  layout->drawLogo(icons.sparcLogo());
  layout->drawIcon(0, icons.waterIcon());
  layout->drawIcon(6, icons.loadingIcon());
  layout->drawIcon(7, icons.loadingIcon());
  layout->writeLine(3, "Bottinho o melhor");

  macAddress = WiFi.macAddress();

  sdReady = initSdCard();
  initWiFi();
  syncTime();

  client.setCACert(root_ca);
  client.setCertificate(client_crt);
  client.setPrivateKey(client_key);

  mqttClient.setServer(mqttBroker, 8883);

  measurementQueue = xQueueCreate(8, sizeof(Measurement));
  if (measurementQueue == nullptr)
  {
    Serial.println("Failed to create measurement queue");
  }
  else
  {
    xTaskCreatePinnedToCore(sensorTask, "sensor", 4096, nullptr, 2, &sensorTaskHandle, 0);
  }

  initMqtt();

  // Send mote data to the server
  if (mqttClient.connected())
  {
    doc["macAddress"] = macAddress;
    doc["ipAddress"] = WiFi.localIP().toString();

    Serial.println("Sending Initial Data to Server...");

    serializeJson(doc, serializedData);

    bool published = mqttClient.publish("motes/data", serializedData.c_str());

    if (!published)
    {
      Serial.println("MQTT Publish Failed");
    }

    doc.clear();
  }
}

// =-=-= Loop =-=-= //

void loop()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    layout->drawIcon(7, icons.loadingIcon());

    initWiFi();
  }

  if (!mqttClient.connected())
  {
    initMqtt();
  }

  mqttClient.loop(); // Must run constantly to handle the TLS handshake and pings

  Measurement measurement;
  while (measurementQueue != nullptr && xQueueReceive(measurementQueue, &measurement, 0) == pdTRUE)
  {
    flowRate = measurement.flowRate;
    volume = measurement.totalVolume;
    i = measurement.cycleCount;

    if (measurement.batchComplete)
    {
      doc["macAddress"] = macAddress;
      doc["interval"] = interval * cycles;

      JsonArray values = doc["values"].to<JsonArray>();

      JsonObject val = values.add<JsonObject>();
      val["type"] = "water_consumption";
      val["value"] = volume;

      serializeJson(doc, serializedData);

      bool published = mqttClient.publish("motes/data", serializedData.c_str());

      if (!published)
      {
        Serial.println("MQTT Publish Failed");
        layout->drawIcon(6, icons.failedIcon());
      }

      layout->drawIcon(6, icons.successIcon());
      doc.clear();
    }
  }
}

void ICACHE_RAM_ATTR incpulso()
{
  countPulse++;
}

void initWiFi()
{
  delay(10);
  Serial.println("Connecting to: " + String(ssid));

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(100);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected to Netowk: " + String(ssid) + " | IP => ");
  Serial.println(WiFi.localIP());

  layout->drawIcon(7, icons.wifiIcon());
}

void syncTime()
{
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  Serial.print("Waiting for NTP time sync: ");
  time_t now = time(nullptr);
  while (now < 8 * 3600 * 2)
  {
    delay(500);
    Serial.print(".");
    now = time(nullptr);
  }
  Serial.println("\nTime synced!");
}

void initMqtt()
{
  while (!mqttClient.connected())
  {
    Serial.print("Attempting mTLS connection...");
    if (mqttClient.connect("ESP32_Secure_Node"))
    {
      Serial.println("MQTT Success!");

      layout->drawIcon(6, icons.successIcon());
    }
    else
    {
      Serial.print("Failed, rc=");
      Serial.print(mqttClient.state());
      delay(5000);
    }
  }
}

bool initSdCard()
{
  if (!SD.begin(SD_CS_PIN))
  {
    Serial.println("SD Card Mount Failed");
    return false;
  }

  uint8_t cardType = SD.cardType();
  if (cardType == CARD_NONE)
  {
    Serial.println("No SD card attached");
    return false;
  }

  Serial.print("SD Card Type: ");
  if (cardType == CARD_MMC)
  {
    Serial.println("MMC");
  }
  else if (cardType == CARD_SD)
  {
    Serial.println("SDSC");
  }
  else if (cardType == CARD_SDHC)
  {
    Serial.println("SDHC");
  }
  else
  {
    Serial.println("UNKNOWN");
  }

  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("SD Card Size: %lluMB\n", cardSize);
  return true;
}

void appendCollectionLog(float totalVolume, float lastFlowRate, unsigned long intervalSeconds, int cycleCount)
{
  if (!sdReady)
  {
    return;
  }

  File file = SD.open(sdLogPath, FILE_APPEND);
  if (!file)
  {
    file = SD.open(sdLogPath, FILE_WRITE);
  }
  if (!file)
  {
    Serial.println("Failed to open log file on SD");
    return;
  }

  StaticJsonDocument<256> logDoc;
  logDoc["ts"] = (long)time(nullptr);
  logDoc["macAddress"] = macAddress;
  logDoc["interval"] = intervalSeconds * cycleCount;
  logDoc["volume"] = totalVolume;
  logDoc["flowRate"] = lastFlowRate;

  String line;
  serializeJson(logDoc, line);
  line += "\n";

  if (!file.print(line))
  {
    Serial.println("Failed to append log to SD");
  }

  logDoc.clear();
  file.close();
}

// Calcula média isntantânea (últimos 5 ciclos)
float calculateInstaMean(float newFlowRate)
{
  flowRateBuffer[flowBufferIndex] = newFlowRate;
  flowBufferIndex = (flowBufferIndex + 1) % flowBufferSize;

  float sum = 0;
  int count = 0;
  for (int j = 0; j < flowBufferSize; j++)
  {
    sum += flowRateBuffer[j];
    count++;
  }

  return (count > 0) ? (sum / count) : 0;
}

void sensorTask(void *pvParameters)
{
  (void)pvParameters;
  unsigned long lastTick = millis();
  float localVolume = 0;
  byte localCount = 0;

  for (;;)
  {
    unsigned long now = millis();
    if (now - lastTick >= (interval * 1000))
    {
      lastTick = now;

      noInterrupts();
      byte currentPulses = countPulse;
      countPulse = 0;
      interrupts();

      freq = (float)currentPulses / (float)interval;
      float currentFlowRate = freq / 7.5;
      float currentLiters = currentFlowRate / (60.0 / (float)interval);
      localVolume += currentLiters;
      localCount++;

      Measurement measurement;
      measurement.flowRate = currentFlowRate;
      measurement.totalVolume = localVolume;
      measurement.cycleCount = localCount;
      measurement.batchComplete = (localCount >= cycles);

      float instaMean = calculateInstaMean(currentFlowRate);

      layout->writeLine(0, "Consumo Atual: " + String(localVolume) + "L");
      layout->writeLine(1, "Vazao: " + String(currentFlowRate) + "L/min");
      layout->writeLine(2, "Med Inst: " + String(instaMean, 2) + "L/min");
      layout->updateTimer(i, interval, cycles);

      Serial.println("Flow Rate: " + String(currentFlowRate));
      Serial.println("Current Volume: " + String(localVolume));
      Serial.println("Instantaneous Mean: " + String(instaMean, 2));
      Serial.println("Collections: " + String(localCount));

      if (measurement.batchComplete)
      {
        appendCollectionLog(localVolume, currentFlowRate, interval, cycles);
      }

      if (measurementQueue != nullptr)
      {
        xQueueSend(measurementQueue, &measurement, 0);
      }

      if (localCount >= cycles)
      {
        if (localVolume >= 3)
        {
          layout->drawIcon(5, icons.warningIcon());
        }
        else
        {
          layout->eraseIcon(5);
        }

        localCount = 0;
        localVolume = 0;
      }
    }

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}