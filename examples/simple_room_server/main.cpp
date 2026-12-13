#include <Arduino.h>   // needed for PlatformIO
#include <Mesh.h>
#include <helpers/LowBatteryGuard.h>

#include "MyMesh.h"
#ifdef DISPLAY_CLASS
  #include <UITask.h>
  UITask ui_task(&board, &display);
#endif


#ifdef ETHERNET_ENABLED
  #define ETHERNET_CLI_BANNER "MeshCore Room Server CLI"
  #include <helpers/nrf52/EthernetCLI.h>
#endif

StdRNG fast_rng;
SimpleMeshTables tables;
MyMesh the_mesh(board, radio_driver, *new ArduinoMillis(), fast_rng, rtc_clock, tables);

void halt() {
  while (1) ;
}

static char command[MAX_POST_TEXT_LEN+1];

#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  // Automatic light sleep: see helpers/esp32/ESP32AutoSleep.h
  #include <helpers/esp32/ESP32AutoSleep.h>
  static ESP32AutoSleep auto_sleep("Room server");
  #define ROOM_PS_BOOT_HOLD_MS  120000   // CLI usable right after flashing
#endif
#ifdef ETHERNET_ENABLED
static char ethernet_command[MAX_POST_TEXT_LEN+1];
#endif

void setup() {
  board.feedWatchdog();   // a soft reset leaves a started watchdog running
  Serial.begin(115200);
  delay(1000);

  board.begin();

#ifdef HAS_EXTERNAL_WATCHDOG
  external_watchdog.begin();
#endif

#ifdef DISPLAY_CLASS
  if (display.begin()) {
    display.startFrame();
    display.setCursor(0, 0);
    display.print("Please wait...");
    display.endFrame();
  }
#endif

  // Read the opt-in shutdown threshold before radio_init() so a nearly flat
  // cell cannot brown out during radio start-up.
  FILESYSTEM* fs;
#if defined(NRF52_PLATFORM) || defined(STM32_PLATFORM)
  InternalFS.begin();
  fs = &InternalFS;
#elif defined(RP2040_PLATFORM)
  LittleFS.begin();
  fs = &LittleFS;
#elif defined(ESP32)
  SPIFFS.begin(true);
  fs = &SPIFFS;
#else
  #error "need to define filesystem"
#endif
  {
    NodePrefs boot_prefs;
    loadNodePrefs(fs, boot_prefs);
    board.setShutdownMilliVolts(boot_prefs.shutdown_mv);
    board.pwrmgtBootCheck();
  }

  if (!radio_init()) { halt(); }

  fast_rng.begin(radio_driver.getRngSeed());

#if defined(NRF52_PLATFORM) || defined(STM32_PLATFORM)
  IdentityStore store(InternalFS, "");
#elif defined(RP2040_PLATFORM)
  IdentityStore store(LittleFS, "/identity");
  store.begin();
#elif defined(ESP32)
  IdentityStore store(SPIFFS, "/identity");
#else
  #error "need to define filesystem"
#endif
  if (!store.load("_main", the_mesh.self_id)) {
    the_mesh.self_id = radio_new_identity();   // create new random identity
    int count = 0;
    while (count < 10 && (the_mesh.self_id.pub_key[0] == 0x00 || the_mesh.self_id.pub_key[0] == 0xFF)) {  // reserved id hashes
      the_mesh.self_id = radio_new_identity(); count++;
    }
    store.save("_main", the_mesh.self_id);
  }

  Serial.print("Room ID: ");
  mesh::Utils::printHex(Serial, the_mesh.self_id.pub_key, PUB_KEY_SIZE); Serial.println();

  command[0] = 0;
#ifdef ETHERNET_ENABLED
  ethernet_command[0] = 0;
#endif

  sensors.begin();

  the_mesh.begin(fs);

#ifdef DISPLAY_CLASS
  ui_task.begin(the_mesh.getNodePrefs(), FIRMWARE_BUILD_DATE, FIRMWARE_VERSION, "< Room Server >");
#endif

#ifdef ETHERNET_ENABLED
  ethernet_start_task();
#endif

  // send out initial zero hop Advertisement to the mesh
#if ENABLE_ADVERT_ON_BOOT == 1
  the_mesh.sendSelfAdvertisement(16000, false);
#endif

  board.onBootComplete();

#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  auto_sleep.begin(the_mesh.getNodePrefs()->powersaving_enabled, ROOM_PS_BOOT_HOLD_MS);
#endif
}

void loop() {
  board.feedWatchdog();
#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  // Note CLI bytes before the read loop below consumes them.
  if (Serial.available()) auto_sleep.noteSerial();
#endif
  int len = strlen(command);
  // `command` must stay NUL-terminated within its bounds. If it ever isn't,
  // strlen() above can return >= sizeof(command) and the loop below would then
  // index past the buffer, so clamp defensively.
  if (len >= (int)sizeof(command)) {
    command[0] = 0;
    len = 0;
  }
  while (Serial.available() && len < sizeof(command)-1) {
    char c = Serial.read();
    if (c != '\n') {
      command[len++] = c;
      command[len] = 0;
    }
    Serial.print(c);
  }
  if (len == sizeof(command)-1) {  // buffer full: treat as a completed line
    command[sizeof(command)-2] = '\r';  // place end-of-line marker inside the buffer
    command[sizeof(command)-1] = 0;     // keep the buffer NUL-terminated
  }

  if (len > 0 && command[len - 1] == '\r') {  // received complete line
    command[len - 1] = 0;  // replace newline with C string null terminator
    char reply[160];
    reply[0] = 0;
#ifdef ETHERNET_ENABLED
    if (!ethernet_handle_command(command, reply)) {
      the_mesh.handleCommand(0, command, reply);
    }
#else
    the_mesh.handleCommand(0, command, reply);  // NOTE: there is no sender_timestamp via serial!
#endif
    if (reply[0]) {
      Serial.print("  -> "); Serial.println(reply);
    }

    command[0] = 0;  // reset command buffer
  }

#ifdef ETHERNET_ENABLED
  ethernet_loop_maintain();
  if (ethernet_read_line(ethernet_command, sizeof(ethernet_command))) {
    char reply[160];
    reply[0] = 0;
    if (!ethernet_handle_command(ethernet_command, reply)) {
      the_mesh.handleCommand(0, ethernet_command, reply);
    }
    ethernet_send_reply(reply);
    ethernet_command[0] = 0;
  }
#endif

  static LowBatteryGuard low_batt_guard;
  low_batt_guard.loop(board, the_mesh.getNodePrefs()->shutdown_mv);

  the_mesh.loop();
  sensors.loop();
#ifdef DISPLAY_CLASS
  ui_task.loop();
#endif
  rtc_clock.tick();
  board.loop();
#ifdef HAS_EXTERNAL_WATCHDOG
  external_watchdog.loop();
#endif

#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  auto_sleep.service(the_mesh.getNodePrefs()->powersaving_enabled);
  radio_driver.recoverMissedDioInterrupt();
  auto_sleep.yieldIfIdle(the_mesh.getNodePrefs()->powersaving_enabled, the_mesh.hasDueWork());
#endif
}
