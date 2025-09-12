/*********************************************************************
 Adafruit invests time and resources providing this open source code,
 please support Adafruit and open-source hardware by purchasing
 products from Adafruit!

 MIT license, check LICENSE for more information
 Copyright (c) 2019 Ha Thach for Adafruit Industries
 All text above, and the splash screen below must be included in
 any redistribution
*********************************************************************/

/* This example expose SD card as mass storage using
 * - SdFat https://github.com/adafruit/SdFat
 */

#include "SPI.h"
#include "SdFat_Adafruit_Fork.h"
#include "Adafruit_TinyUSB.h"


#define SD_SCK_PIN    2   // SD CLK  -> SCK
#define SD_MOSI_PIN   3   // SD CMD  -> MOSI
#define SD_MISO_PIN   4   // SD DAT0 -> MISO
#define SD_CS_PIN     7   // SD DAT3 -> CS

#define LED_GREEN 24
#define USBA_PWR_ENA_GPIO 10
#define USBA_SEL_GPIO 11

//#define SDCARD_DETECT        8
//#define SDCARD_DETECT_ACTIVE LOW

#define SD_CONFIG SdSpiConfig(SD_CS_PIN, DEDICATED_SPI, SD_SCK_MHZ(50))

// File system on SD Card
SdFat sd;

// USB Mass Storage object
Adafruit_USBD_MSC usb_msc;

// the setup function runs once when you press reset or power the board
void setup() {

  pinMode(USBA_PWR_ENA_GPIO, OUTPUT);
  pinMode(USBA_SEL_GPIO, OUTPUT);
  digitalWrite(USBA_PWR_ENA_GPIO, false); // enable USB power
  digitalWrite(USBA_SEL_GPIO, false); // select USB A port

  pinMode(LED_GREEN, OUTPUT);
  digitalWrite(LED_GREEN, true); 

  SPI.setSCK(SD_SCK_PIN);
  SPI.setTX(SD_MOSI_PIN);
  SPI.setRX(SD_MISO_PIN);
  // SPI.setCS(SD_CS_PIN); // optional; SdFat will drive CS itself

  //SPI.begin();

  Serial.begin(115200);

  // Set disk vendor id, product id and revision with string up to 8, 16, 4 characters respectively
  usb_msc.setID("Adafruit", "SD Card", "1.0");

  // Set read write callback
  usb_msc.setReadWriteCallback(msc_read_cb, msc_write_cb, msc_flush_cb);

  // Still initialize MSC but tell usb stack that MSC is not ready to read/write
  // If we don't initialize, board will be enumerated as CDC only
  usb_msc.setUnitReady(false);
  usb_msc.begin();

  // If already enumerated, additional class driverr begin() e.g msc, hid, midi won't take effect until re-enumeration
  if (TinyUSBDevice.mounted()) {
    TinyUSBDevice.detach();
    delay(10);
    TinyUSBDevice.attach();
  }

  //while ( !Serial ) delay(10);   // wait for native usb
  Serial.println("Adafruit TinyUSB Mass Storage SD Card example");
  Serial.print("\nInitializing SD card ... ");

  while(1){
    if (!sd.begin(SD_CONFIG)) {
      Serial.println("initialization failed. Things to check:");
      Serial.println("- is a card inserted?");
      Serial.println("- is your wiring correct?");
      Serial.println("- did you change the SDCARD_CS or SDIO pin to match your shield or module?");
    }else{
      break;
    }
    delay(1000);
  }


  // Size in blocks (512 bytes)
  uint32_t block_count = sd.card()->sectorCount();
  Serial.print("Volume size (MB):  ");
  Serial.println((block_count/2) / 1024);

  // Set disk size, SD block size is always 512
  usb_msc.setCapacity(block_count, 512);

  // MSC is ready for read/write
  usb_msc.setUnitReady(true);
}

void loop() {
  // noting to do
}

// Callback invoked when received READ10 command.
// Copy disk's data to buffer (up to bufsize) and
// return number of copied bytes (must be multiple of block size)
int32_t msc_read_cb (uint32_t lba, void* buffer, uint32_t bufsize) {
  bool rc = sd.card()->readSectors(lba, (uint8_t*) buffer, bufsize/512);
  return rc ? bufsize : -1;
}

// Callback invoked when received WRITE10 command.
// Process data in buffer to disk's storage and 
// return number of written bytes (must be multiple of block size)
int32_t msc_write_cb (uint32_t lba, uint8_t* buffer, uint32_t bufsize) {
#ifdef LED_BUILTIN
  digitalWrite(LED_BUILTIN, HIGH);
#endif
  bool rc = sd.card()->writeSectors(lba, buffer, bufsize/512);
  return rc ? bufsize : -1;
}

// Callback invoked when WRITE10 command is completed (status received and accepted by host).
// used to flush any pending cache.
void msc_flush_cb (void) {
  sd.card()->syncDevice();
  sd.cacheClear();   // clear file system's cache to force refresh

#ifdef LED_BUILTIN
  digitalWrite(LED_BUILTIN, LOW);
#endif
}
