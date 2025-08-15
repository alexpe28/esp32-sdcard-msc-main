#include "SPI.h"
#include "SdFat.h"
#include "USB.h"
#include "USBMSC.h"

// Определи пин CS для SD-карты
const int SD_CS = 4;

// Объекты для SD и USB MSC
SdFat sd;
USBMSC msc;

// Callback для чтения секторов
static int32_t onRead(uint32_t lun, uint32_t lba, void* buffer, uint32_t bufsize) {
  Serial.println("Reading sectors...");
  if (!sd.card()) {
    Serial.println("No SD card object!");
    return -1;
  }
  bool success = sd.card()->readSectors(lba, (uint8_t*) buffer, bufsize / 512);
  return success ? bufsize : -1;
}

// Callback для записи секторов
static int32_t onWrite(uint32_t lun, uint32_t lba, uint8_t* buffer, uint32_t bufsize) {
  Serial.println("Writing sectors...");
  if (!sd.card()) {
    Serial.println("No SD card object!");
    return -1;
  }
  digitalWrite(LED_BUILTIN, HIGH);
  bool success = sd.card()->writeSectors(lba, buffer, bufsize / 512);
  digitalWrite(LED_BUILTIN, LOW);
  return success ? bufsize : -1;
}

// Callback для старта/остановки
static bool onStartStop(uint8_t power_condition, bool start, bool load_eject) {
  Serial.println(start ? "USB MSC started" : "USB MSC stopped");
  if (!start && sd.card()) {
    sd.card()->syncDevice();
  }
  return true; // Возвращаем true, чтобы подтвердить выполнение
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 5000) delay(10);
  Serial.println("USB Mass Storage with SD Card example");

  // Инициализация SPI
  Serial.println("Initializing SPI...");
  SPI.begin(18, 21, 47);

  // Инициализация SD-карты
  Serial.println("Initializing SD card...");
  if (!sd.begin(SD_CS, SD_SCK_MHZ(10))) {
    Serial.println("SD initialization failed!");
    while (1) delay(1);
  }
  Serial.println("SD initialized successfully.");

  // Проверка SD-карты
  if (!sd.card()) {
    Serial.println("SD card object is null!");
    while (1) delay(1);
  }

  // Получаем количество блоков
  uint32_t block_count = sd.card()->sectorCount();
  if (block_count == 0) {
    Serial.println("Invalid SD card sector count!");
    while (1) delay(1);
  }
  Serial.print("SD volume size (MB): ");
  Serial.println((block_count / 2) / 1024);

  // Задержка перед USB
  Serial.println("Waiting before USB MSC init...");
  delay(2000);

  // Инициализация USB MSC
  Serial.println("Starting USB MSC...");
  msc.vendorID("ESP32");
  msc.productID("SD Card");
  msc.productRevision("1.0");
  msc.onRead(onRead);
  msc.onWrite(onWrite);
  msc.onStartStop(onStartStop);
  msc.mediaPresent(true);
  if (!msc.begin(block_count, 512)) {
    Serial.println("USB MSC initialization failed!");
    while (1) delay(1);
  }
  Serial.println("USB MSC initialized.");

  // Запуск USB
  Serial.println("Starting USB...");
  if (!USB.begin()) {
    Serial.println("USB initialization failed!");
    while (1) delay(1);
  }
  Serial.println("USB MSC ready.");
}

void loop() {
  vTaskDelay(1000);
}