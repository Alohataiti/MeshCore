#include <Arduino.h>   // needed for PlatformIO
#include <Mesh.h>
#include <helpers/LowBatteryGuard.h>

#include "MyMesh.h"
#ifdef DISPLAY_CLASS
  #include <UITask.h>
  UITask ui_task(&board, &display);
#endif


#ifdef ETHERNET_ENABLED
  #define ETHERNET_CLI_BANNER "MeshCore Repeater CLI"
  #include <helpers/nrf52/EthernetCLI.h>
#endif

StdRNG fast_rng;
SimpleMeshTables tables;

MyMesh the_mesh(board, radio_driver, *new ArduinoMillis(), fast_rng, rtc_clock, tables);

void halt() {
  while (1) ;
}

static char command[160];
#ifdef ETHERNET_ENABLED
static char ethernet_command[160];
#endif

// For power saving
unsigned long POWERSAVING_FIRSTSLEEP_SECS = 120; // The first sleep (if enabled) from boot

#if defined(PIN_USER_BTN) && defined(_SEEED_SENSECAP_SOLAR_H_)
static unsigned long userBtnDownAt = 0;
#define USER_BTN_HOLD_OFF_MILLIS 1500
#endif

#ifdef AUTO_REBOOT_MS
static unsigned long startup_millis = 0;
#endif

#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  // Automatic light sleep instead of board.sleep(): see helpers/esp32/ESP32AutoSleep.h
  #include <helpers/esp32/ESP32AutoSleep.h>
  static ESP32AutoSleep auto_sleep("Repeater");
#endif

void setup() {
  board.feedWatchdog();

  Serial.begin(115200);
  delay(500);

  board.begin();

#ifdef HAS_EXTERNAL_WATCHDOG
  external_watchdog.begin();
#endif
  board.feedWatchdog();

#if defined(MESH_DEBUG) && defined(NRF52_PLATFORM)
  // give some extra time for serial to settle so
  // boot debug messages can be seen on terminal
  delay(1500);
  board.feedWatchdog();
#endif

#ifdef DISPLAY_CLASS
  if (display.begin()) {
    display.startFrame();
    display.setCursor(0, 0);
    display.print("Please wait...");
    display.endFrame();
  }
#endif

  board.feedWatchdog();

  // The opt-in shutdown threshold must be known before radio_init(): a nearly
  // flat cell browns out during radio start-up and the node boots in a loop.
  FILESYSTEM* fs;
#if defined(NRF52_PLATFORM) || defined(STM32_PLATFORM)
  InternalFS.begin();
  fs = &InternalFS;
#elif defined(ESP32)
  SPIFFS.begin(true);
  fs = &SPIFFS;
#elif defined(RP2040_PLATFORM)
  LittleFS.begin();
  fs = &LittleFS;
#else
  #error "need to define filesystem"
#endif
  {
    NodePrefs boot_prefs;
    loadNodePrefs(fs, boot_prefs);
    board.setShutdownMilliVolts(boot_prefs.shutdown_mv);
    board.pwrmgtBootCheck();
  }

  if (!radio_init()) {
    MESH_DEBUG_PRINTLN("Radio init failed!");
    halt();
  }

  board.feedWatchdog();

  fast_rng.begin(radio_driver.getRngSeed());

#if defined(NRF52_PLATFORM) || defined(STM32_PLATFORM)
  IdentityStore store(InternalFS, "");
#elif defined(ESP32)
  IdentityStore store(SPIFFS, "/identity");
#elif defined(RP2040_PLATFORM)
  IdentityStore store(LittleFS, "/identity");
  store.begin();
#else
  #error "need to define filesystem"
#endif
  if (!store.load("_main", the_mesh.self_id)) {
    MESH_DEBUG_PRINTLN("Generating new keypair");
    the_mesh.self_id = radio_new_identity();   // create new random identity
    int count = 0;
    while (count < 10 && (the_mesh.self_id.pub_key[0] == 0x00 || the_mesh.self_id.pub_key[0] == 0xFF)) {  // reserved id hashes
      the_mesh.self_id = radio_new_identity(); count++;
    }
    store.save("_main", the_mesh.self_id);
  }

  Serial.print("Repeater ID: ");
  mesh::Utils::printHex(Serial, the_mesh.self_id.pub_key, PUB_KEY_SIZE); Serial.println();

  command[0] = 0;
#ifdef ETHERNET_ENABLED
  ethernet_command[0] = 0;
#endif

  sensors.begin();

  the_mesh.begin(fs);

#ifdef DISPLAY_CLASS
  ui_task.begin(the_mesh.getNodePrefs(), FIRMWARE_BUILD_DATE, FIRMWARE_VERSION, "< Repeater >");
#endif

#ifdef ETHERNET_ENABLED
  ethernet_start_task();
#endif

  // send out initial zero hop Advertisement to the mesh
#if ENABLE_ADVERT_ON_BOOT == 1
  the_mesh.sendSelfAdvertisement(16000, false);
#endif

  board.onBootComplete();

#ifdef AUTO_REBOOT_MS
  startup_millis = millis();
#endif

#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  auto_sleep.begin(the_mesh.getNodePrefs()->powersaving_enabled, POWERSAVING_FIRSTSLEEP_SECS * 1000);
#endif
}

void loop() {
#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  // Note CLI bytes as soon as they arrive — before the read loop below consumes
  // them — so the keep-awake window is armed by the received bytes themselves.
  if (Serial.available()) auto_sleep.noteSerial();
#endif

  // Handle Serial CLI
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
      Serial.print(c);
    }
    if (c == '\r') break;
  }
  if (len == sizeof(command)-1) {  // buffer full: treat as a completed line
    command[sizeof(command)-2] = '\r';  // place end-of-line marker inside the buffer
    command[sizeof(command)-1] = 0;     // keep the buffer NUL-terminated
  }

  if (len > 0 && command[len - 1] == '\r') {  // received complete line
    Serial.print('\n');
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

  static LowBatteryGuard low_batt_guard;
  low_batt_guard.loop(board, the_mesh.getNodePrefs()->shutdown_mv);

  board.loop();   // let the board feed its watchdog, run periodic housekeeping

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

#if defined(PIN_USER_BTN) && defined(_SEEED_SENSECAP_SOLAR_H_) && !defined(DISPLAY_CLASS)
  // Hold the user button to power off the SenseCAP Solar repeater.
  int btnState = digitalRead(PIN_USER_BTN);
  if (btnState == LOW) {
    if (userBtnDownAt == 0) {
      userBtnDownAt = millis();
    } else if ((unsigned long)(millis() - userBtnDownAt) >= USER_BTN_HOLD_OFF_MILLIS) {
      Serial.println("Powering off...");
      board.powerOff();  // does not return
    }
  } else {
    userBtnDownAt = 0;
  }
#endif

  the_mesh.loop();
#ifdef AUTO_REBOOT_MS
  // Optional scheduled reboot, for unattended repeaters that should not be
  // left running indefinitely between site visits.
  if ((unsigned long)(millis() - startup_millis) >= (unsigned long)AUTO_REBOOT_MS) {
    Serial.println("Scheduled reboot: uptime limit reached");
    Serial.flush();
    board.reboot();
  }
#endif
  sensors.loop();
#ifdef DISPLAY_CLASS
  ui_task.loop();
#endif
  rtc_clock.tick();

#ifdef HAS_EXTERNAL_WATCHDOG
  external_watchdog.loop();
#endif

#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  auto_sleep.service(the_mesh.getNodePrefs()->powersaving_enabled);
  radio_driver.recoverMissedDioInterrupt();
#endif

  // Reload hardware WDT
  board.feedWatchdog();

  if (the_mesh.getNodePrefs()->powersaving_enabled && !the_mesh.hasPendingWork()) {
#if defined(NRF52_PLATFORM)
    board.sleep(0); // nrf ignores seconds param, sleeps whenever possible
#elif defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
    // Automatic light sleep: the yield below lets the idle task sleep the CPU.
    // The old manual board.sleep(30) path is deliberately not used here.
#else
    if (the_mesh.millisHasNowPassed(POWERSAVING_FIRSTSLEEP_SECS * 1000)) { // To check if it is time to sleep
      board.sleep(30); // Sleep. Wake up after a while or when receiving a LoRa packet
    }
#endif
  }

#if defined(ESP32) && defined(WITH_ESP32_POWER_SAVING)
  // Yield to the FreeRTOS idle task when nothing is due right now: this is what
  // actually hands the CPU over to light sleep (or DFS down to 40 MHz). hasDueWork
  // ignores packets merely parked for a delayed retransmit, so the repeater can
  // sleep through the retransmit delay instead of spinning for it.
  auto_sleep.yieldIfIdle(the_mesh.getNodePrefs()->powersaving_enabled, the_mesh.hasDueWork());
#endif
}
