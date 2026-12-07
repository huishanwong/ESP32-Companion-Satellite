
#pragma GCC push_options
#pragma GCC optimize("O3")

#include <Arduino.h>
#include <atomic>
#include <Preferences.h>
#include "mbedtls/base64.h"
#include "lvgl.h"
#include <ETH.h>
#include <WiFi.h>
#include <Network.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <cstring>
#include "esp_timer.h"
#include "driver/i2c_master.h"
#include "pins_config.h"
#include "src/lcd/jd9165_lcd.h"
#include "src/touch/gt911_touch.h"

// ========================================
// Ethernet Settings
// ========================================

#define ETH_PHY_TYPE  ETH_PHY_IP101
#define ETH_PHY_ADDR  1
#define ETH_PHY_MDC   31
#define ETH_PHY_MDIO  52
#define ETH_PHY_POWER 51
#define ETH_CLK_MODE EMAC_CLK_EXT_IN

bool ethernetStarted = false;

// Network mode is loaded from NVS; Ethernet is the migration default.
static bool useWifi = false;
static bool restartPending = false;
static unsigned long restartAt = 0;
#define WIFI_DISABLE_SLEEP true
static String wifiSSID;
static String wifiPassword;
static bool wifiStarted = false;
static unsigned long lastWifiAttempt = 0;
static constexpr unsigned long WIFI_RETRY_MS = 15000;
static constexpr uint32_t WIFI_INITIAL_TIMEOUT_MS = 30000;
static std::atomic<int> wifiReason{0};
static bool wifiEverOnline=false, wifiTimedOut=false;
static uint32_t wifiInitialAt=0;
static void serviceWifiError();
static const char* wifiFailureText() {
  if (!wifiStarted) return "Check setup";
  switch(wifiReason.load()) {
    case 201: case 210: case 211: case 212: return "Network not found";
    case 202: case 203: return "Authentication failed";
    case 15: case 204: return "Handshake failed";
    default: return WiFi.status()==WL_CONNECTED ? "IP timeout" : "Connection failed";
  }
}


// ========================================
// Hardware
// ========================================

bsp_lcd_handles_t lcd_panels;

jd9165_lcd lcd = jd9165_lcd(LCD_RST);
gt911_touch touch = gt911_touch(
  TP_I2C_SDA, TP_I2C_SCL, TP_RST, TP_INT
);

static lv_disp_draw_buf_t draw_buf;
static lv_color_t *buf;
static lv_color_t *buf1;

// Development-only HTTP capture. No authentication: trusted LAN only.
#define ENABLE_HTTP_SCREENSHOT 1
#if ENABLE_HTTP_SCREENSHOT
static_assert(LV_COLOR_DEPTH == 16 && LV_COLOR_16_SWAP == 0,
              "Screenshot requires native RGB565");
static uint16_t *capturePixels = nullptr;
static bool captureReady = false;
static WebServer captureServer(80);
static bool captureServerStarted = false;
#endif

// ========================================
// UI Objects
// ========================================

lv_obj_t *statusLabel;
static lv_obj_t *signalBars[4];
static bool rssiValid = false;
static int cachedRSSI = 0;
static uint32_t lastRSSIUpdate = 0;
static bool rssiSampled = false;
lv_obj_t *ssidLabel;
lv_obj_t *ipLabel;
lv_obj_t *gatewayLabel;
lv_obj_t *subnetLabel;
lv_obj_t *macLabel;
lv_obj_t *rssiLabel;
lv_obj_t *connectionLabel;
lv_obj_t *connectionDot;

unsigned long lastUpdate = 0;

// Satellite TCP test (text feedback only)
IPAddress companionIP(192, 168, 50, 40);
uint16_t companionPort = 16622;
String deviceID = "ESP32P4-SURFACE-01";
Preferences prefs;
static String configuredMdnsHost = "esp32-companion";
static bool validMdnsHost(const String& host) {
  return host.length() >= 1 && host.length() <= 63 &&
    !host.startsWith("-") && !host.endsWith("-") &&
    strspn(host.c_str(), "abcdefghijklmnopqrstuvwxyz0123456789-") == host.length();
}
struct Config { uint32_t magic; uint8_t ip[4]; uint16_t port; char id[41]; };
struct NetworkConfig { uint32_t magic; uint8_t mode; char ssid[33]; char password[65]; };
static bool configured = false;
static uint8_t savedBrightness = 100;
static uint8_t previewBrightness = 100;
static lv_obj_t *brightnessValue = nullptr;
static void applyBrightness(uint8_t percent) {
  lcd.example_bsp_set_lcd_backlight(percent);
}
static void brightnessChanged(lv_event_t* e) {
  if (restartPending) return;
  int step = lv_slider_get_value(lv_event_get_target(e));
  uint8_t percent = uint8_t(step * 5);
  if (percent != previewBrightness) {
    previewBrightness = percent;
    applyBrightness(percent);
  }
  lv_label_set_text_fmt(brightnessValue, "%u%%", unsigned(percent));
}
static lv_obj_t *modeField, *ssidField, *passwordField;

static bool settingsOpen = false;
static lv_obj_t *scanPanel=nullptr, *scanList=nullptr, *scanStatus=nullptr;
static bool scanRunning=false, scanTemporaryRadio=false;
static bool scanRequested=false;
static uint32_t scanReadyAt=0;
static bool scanWarming=false;
static uint8_t scanRetries=0;
static uint32_t scanRetryAt=0, scanStartedAt=0;
static bool scanRetryWaiting=false;
static constexpr uint32_t SCAN_TIMEOUT_MS=20000;
static String scanNames[64];
static int scanNameCount=0;
static void serviceScan();
static lv_obj_t *settingsPanel, *ipField, *portField, *idField, *hostnameField, *keyboard, *settingsError;
static lv_obj_t *settingPages[3], *tabButtons[3], *credit1, *credit2, *cancelBtn, *saveBtn;
static void showSettingsTab(int index);
void resetSatellite();
void openSettings(lv_event_t* e);
void loadConfig() {
  Config c = {};
  if (prefs.begin("companion", true)) {
    configured = prefs.getBytesLength("config") == sizeof(c) && prefs.getBytes("config", &c, sizeof(c)) == sizeof(c) && c.magic == 0x434F4D50 && c.port && c.id[0] && c.id[40] == 0;
    NetworkConfig n = {};
    if (prefs.getBytesLength("network") == sizeof(n) && prefs.getBytes("network", &n, sizeof(n)) == sizeof(n) && n.magic == 0x4E455431 && n.mode <= 1 && n.ssid[32] == 0 && n.password[64] == 0) {
      useWifi = n.mode == 1; wifiSSID = n.ssid; wifiPassword = n.password;
    }
    uint8_t stored = prefs.getUChar("brightness", 100);
    if (stored >= 10 && stored <= 100 && stored % 5 == 0) savedBrightness = stored;
    String host = prefs.getString("mdnsHost", "esp32-companion");
    if (validMdnsHost(host)) configuredMdnsHost = host;
    prefs.end();
  }
  if (configured) { companionIP = IPAddress(c.ip[0],c.ip[1],c.ip[2],c.ip[3]); companionPort=c.port; deviceID=c.id; }
}
NetworkClient satellite;
String rxLine;
bool discardLine = false;
static uint32_t lineStartUs=0, lineEndUs=0, prevImageUs=0;
static uint32_t batchStartUs=0, batchLastUs=0, batchCount=0;
static uint32_t batchDecode=0, batchScale=0, batchUI=0;
static uint32_t batchBytes=0, batchReadUs=0;
static uint32_t serviceMaxUs=0, lvglMaxUs=0;
static uint32_t lastBatchCount=0,lastBatchMs=0,lastBatchBytes=0,lastBatchDecode=0,lastBatchScale=0,lastBatchUI=0,lastBatchReceive=0;
static uint32_t netReconnects=0,satReconnects=0;
static bool netWasOnline=false,netSeen=false,satWasOnline=false,satSeen=false;
static String perfText="Unavailable";
void reportBatch() {
  if (!batchCount) return;
  lastBatchCount=batchCount; lastBatchMs=(batchLastUs-batchStartUs)/1000;
  lastBatchBytes=batchBytes; lastBatchDecode=batchDecode/1000; lastBatchScale=batchScale/1000;
  lastBatchUI=batchUI/1000; lastBatchReceive=batchReadUs/1000;
  Serial.printf("[PERF SUMMARY] images=%lu elapsed=%lu ms bytes=%lu decode=%lu ms scale=%lu ms UI=%lu ms receive_spans=%lu ms max_service=%lu ms max_lvgl=%lu ms\n", (unsigned long)batchCount, (unsigned long)((batchLastUs-batchStartUs)/1000), (unsigned long)batchBytes, (unsigned long)(batchDecode/1000), (unsigned long)(batchScale/1000), (unsigned long)(batchUI/1000), (unsigned long)(batchReadUs/1000), (unsigned long)(serviceMaxUs/1000), (unsigned long)(lvglMaxUs/1000));
  batchCount=batchDecode=batchScale=batchUI=batchBytes=batchReadUs=0;
  serviceMaxUs=lvglMaxUs=0;
}
bool registeredSurface = false;
bool keySeen[32] = {};
unsigned int keysReceived = 0;
unsigned long lastSatelliteAttempt = 0;
unsigned long lastPing = 0;
unsigned long lastPong = 0;
const char* satelliteStatus = "Waiting for network";


// ========================================
// LCD Driver
// ========================================

static bool lvgl_port_flush_dpi_panel_ready_callback(
  esp_lcd_panel_handle_t panel_io,
  esp_lcd_dpi_panel_event_data_t *edata,
  void *user_ctx)
{
  lv_disp_drv_t *disp_drv = (lv_disp_drv_t *)user_ctx;
  assert(disp_drv != NULL);
  lv_disp_flush_ready(disp_drv);
  return false;
}

void my_disp_flush(
  lv_disp_drv_t *disp,
  const lv_area_t *area,
  lv_color_t *color_p)
{
#if ENABLE_HTTP_SCREENSHOT
  if (capturePixels && area->x1 >= 0 && area->y1 >= 0 &&
      area->x2 < LCD_H_RES && area->y2 < LCD_V_RES) {
    const size_t w = area->x2 - area->x1 + 1;
    for (int y = area->y1; y <= area->y2; ++y) {
      memcpy(capturePixels + size_t(y)*LCD_H_RES + area->x1,
             color_p + size_t(y-area->y1)*w, w*sizeof(uint16_t));
    }
    if (lv_disp_flush_is_last(disp)) captureReady = true;
  }
#endif
  lcd.lcd_draw_bitmap(
    area->x1,
    area->y1,
    area->x2 + 1,
    area->y2 + 1,
    &color_p->full
  );
}

static int activeKey = -1;
static bool touchLocked = false;

// ========================================
// Touch Driver
// ========================================

void my_touchpad_read(
  lv_indev_drv_t *indev_driver,
  lv_indev_data_t *data)
{
  uint16_t touchX, touchY;

  if (touch.getTouch(&touchX, &touchY)) {
    data->state = LV_INDEV_STATE_PR;
    data->point.x = touchX;
    data->point.y = touchY;
  } else {
    data->state = LV_INDEV_STATE_REL;
    touchLocked = false;
  }
}

// ========================================
// UI Helper
// ========================================

lv_obj_t* createLabel(
  lv_obj_t *parent,
  const char *text,
  int x,
  int y,
  uint32_t color)
{
  lv_obj_t *label = lv_label_create(parent);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_color(
    label, lv_color_hex(color), 0
  );
  lv_obj_set_pos(label, x, y);
  return label;
}

// ========================================
// Create User Interface
// ========================================

static constexpr int IMG = 120;
static lv_img_dsc_t images[32] = {};
static lv_obj_t* imageObjects[32] = {};
static lv_obj_t* placeholders[32] = {};
static lv_color_t* pixels[32] = {};
static uint8_t* rgbBuffer = nullptr;
static constexpr int WIRE_IMG = 72;
static constexpr size_t MAX_LINE = 100000;

// One active finger/key. Cancel on slide-off; never transfer a held press.


bool sendKeyEvent(int key, bool pressed) {
  if (!registeredSurface || !satellite.connected()) return false;
  char msg[160];
  int len = snprintf(msg, sizeof(msg),
    "KEY-PRESS DEVICEID=%s KEY=%d PRESSED=%s\n",
    deviceID.c_str(), key, pressed ? "true" : "false");
  if (satellite.write((const uint8_t*)msg, len) != (size_t)len) {
    Serial.println("[TOUCH] TCP write failed; reconnecting");
    satellite.stop();
    return false;
  }
  Serial.printf("[TOUCH] key=%d %s\n", key, pressed ? "PRESS" : "RELEASE");
  return true;
}

void releaseActiveKey() {
  if (activeKey < 0) return;
  int key = activeKey;
  activeKey = -1;
  lv_obj_set_style_outline_width(imageObjects[key], 0, 0);
  sendKeyEvent(key, false);
}

void keyTouchEvent(lv_event_t* e) {
  int key = (int)(intptr_t)lv_event_get_user_data(e);
  lv_event_code_t code = lv_event_get_code(e);
  if (code == LV_EVENT_PRESSED) {
    if (touchLocked || settingsOpen) return;
    touchLocked = true;
    if (keySeen[key] && sendKeyEvent(key, true)) {
      activeKey = key;
      lv_obj_set_style_outline_width(imageObjects[key], 2, 0);
    }
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
    if (activeKey == key) releaseActiveKey();
  }
}

// Embedded monochrome Companion icon (option B).
static const uint8_t logoMask[34*34] = {
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,2,0,0,0,0,0,3,4,4,1,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,1,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,4,14,162,89,0,2,0,1,0,82,152,110,5,1,1,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,5,0,48,255,255,108,0,5,0,97,255,255,255,156,0,3,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,52,143,239,249,255,81,0,0,203,251,86,218,255,19,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,15,156,255,255,255,255,227,44,3,0,177,255,169,244,235,11,1,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,1,21,204,255,218,123,255,212,33,0,4,1,41,217,255,242,84,0,3,
  0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,2,191,255,170,17,0,70,23,0,2,0,1,0,10,54,26,0,1,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,120,255,197,4,0,5,0,0,2,0,0,0,2,0,0,0,2,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,2,1,31,243,243,39,0,4,0,0,0,3,0,0,0,2,0,0,0,1,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,3,0,161,255,120,0,8,5,4,123,58,0,3,0,1,0,48,110,71,0,1,0,
  0,0,0,0,2,4,3,1,0,0,0,3,1,50,254,223,13,0,0,0,54,255,242,74,0,5,1,73,251,255,255,127,0,3,
  0,0,0,2,0,0,0,0,2,0,0,3,0,172,255,78,0,38,92,146,194,248,254,255,68,1,0,195,255,115,227,250,16,0,
  0,0,2,0,38,94,80,14,0,1,4,0,54,254,207,60,175,255,255,255,255,252,255,248,61,1,0,190,255,131,232,246,14,0,
  0,2,0,119,253,255,255,221,52,0,0,5,203,254,217,255,255,208,134,67,93,255,233,60,0,5,1,63,242,255,255,113,0,3,
  3,0,61,255,240,127,159,255,218,5,11,169,255,253,255,215,78,2,0,0,0,105,46,0,3,0,1,0,34,91,55,0,1,0,
  4,0,147,253,88,0,0,179,255,90,218,255,251,245,122,11,0,0,4,3,2,0,0,2,0,0,0,2,0,0,0,2,0,0,
  4,0,150,253,78,0,0,172,255,101,245,255,252,243,98,0,0,3,4,2,2,0,0,2,0,0,0,2,0,0,0,2,0,0,
  3,0,70,255,229,106,138,255,226,11,33,185,255,253,255,181,49,0,0,0,0,86,33,0,3,0,1,0,20,71,39,0,1,0,
  0,2,0,137,255,255,255,235,65,0,0,11,214,253,229,255,255,176,95,32,66,255,222,45,0,4,1,51,230,255,252,97,0,3,
  0,0,1,0,54,115,100,26,0,2,5,0,64,255,204,86,204,255,255,255,249,252,255,238,52,2,0,184,255,151,238,241,12,1,
  0,0,0,2,0,0,0,0,2,0,0,3,0,182,255,73,0,68,133,190,227,250,252,255,75,0,0,200,253,98,222,253,18,0,
  0,0,0,0,3,4,4,2,0,0,0,3,0,52,255,214,4,0,0,0,69,255,250,92,0,5,0,86,255,255,255,142,0,3,
  0,0,0,0,0,0,0,0,0,0,0,0,3,0,180,255,103,0,8,3,4,142,74,0,2,0,1,0,65,132,91,0,1,1,
  0,0,0,0,0,0,0,0,0,0,0,0,2,1,41,252,233,28,1,3,0,0,0,3,0,0,0,1,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,138,255,185,0,0,5,0,0,1,0,0,0,2,2,0,0,3,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,1,3,7,202,255,156,9,0,53,13,0,2,0,1,0,1,37,13,0,1,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,30,217,255,201,98,249,197,21,0,3,1,31,201,255,228,69,0,3,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,23,171,255,255,255,255,214,36,3,0,168,255,190,250,228,9,1,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,77,177,245,248,255,86,0,0,206,250,74,215,255,20,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,4,0,52,255,255,126,2,5,0,110,255,255,255,170,1,3,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,5,19,180,107,0,1,1,1,0,102,174,131,12,1,1,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,2,0,0,0,0,0,4,3,4,1,0,0,
};
static lv_color_t logoPixels[34*34];
static lv_img_dsc_t logoImage = {};
static void createCompanionLogo(lv_obj_t* bar) {
  for (unsigned i=0; i<34*34; ++i) {
    unsigned a=logoMask[i];
    unsigned r=(37*(255-a)+226*a+127)/255;
    unsigned g=(42*(255-a)+232*a+127)/255;
    unsigned b=(50*(255-a)+240*a+127)/255;
    logoPixels[i]=lv_color_make(r,g,b);
  }
  logoImage.header.cf=LV_IMG_CF_TRUE_COLOR;
  logoImage.header.w=34; logoImage.header.h=34;
  logoImage.data_size=sizeof(logoPixels);
  logoImage.data=(const uint8_t*)logoPixels;
  lv_obj_t* logo=lv_img_create(bar);
  lv_img_set_src(logo,&logoImage);
  lv_obj_align(logo,LV_ALIGN_LEFT_MID,14,0);
  lv_obj_clear_flag(logo,LV_OBJ_FLAG_CLICKABLE);
}

// Reposition LVGL's own performance label, retaining its real measurements.
static void positionPerformanceMonitor() {
#if LV_USE_PERF_MONITOR
  lv_obj_t* layer=lv_layer_sys();
  if (!layer) return;
  uint32_t count=lv_obj_get_child_cnt(layer);
  for (uint32_t i=0; i<count; ++i) {
    lv_obj_t* child=lv_obj_get_child(layer,i);
    if (!lv_obj_check_type(child,&lv_label_class)) continue;
    const char* text=lv_label_get_text(child);
    if (!text || !strstr(text,"FPS") || !strstr(text,"CPU")) continue;
    perfText=text;
    lv_obj_set_style_bg_opa(child,LV_OPA_TRANSP,0);
    lv_obj_set_style_text_color(child,lv_color_hex(0xAAB4C2),0);
    lv_obj_align(child,LV_ALIGN_TOP_RIGHT,-74,5);
    break;
  }
#endif
}

void createUI() {
  lv_obj_t* screen = lv_scr_act();
  lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_color(screen, lv_color_hex(0x10151D), 0);
  lv_obj_t* bar = lv_obj_create(screen);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, LCD_H_RES, 54);
  lv_obj_set_pos(bar, 0, 0);
  lv_obj_set_style_bg_color(bar, lv_color_hex(0x252A32), 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  createCompanionLogo(bar);
  lv_obj_t* title = createLabel(bar, "ESP32 COMPANION", 58, 0, 0xFFFFFF);
  lv_obj_align(title, LV_ALIGN_LEFT_MID, 58, 0);
  connectionDot = lv_obj_create(bar);
  lv_obj_remove_style_all(connectionDot);
  lv_obj_set_size(connectionDot, 12, 12);
  lv_obj_set_pos(connectionDot, 286, 21);
  lv_obj_set_style_radius(connectionDot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_opa(connectionDot, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(connectionDot, lv_color_hex(0xE5AB42), 0);
  lv_obj_clear_flag(connectionDot, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  connectionLabel = createLabel(bar, "SAT: Waiting", 306, 0, 0xDDDDDD);
  lv_obj_align(connectionLabel, LV_ALIGN_LEFT_MID, 306, 0);
  statusLabel = createLabel(bar, useWifi ? "Wi-Fi: Waiting" : "LAN: Waiting", 500, 0, 0xDDDDDD);
  lv_obj_align(statusLabel, LV_ALIGN_LEFT_MID, 505, 0);
  // Four compact signal bars, independent of font symbol availability.
  for (int i=0; i<4; ++i) {
    signalBars[i] = lv_obj_create(bar);
    lv_obj_remove_style_all(signalBars[i]);
    lv_obj_set_size(signalBars[i], 4, 4+i*4);
    lv_obj_set_pos(signalBars[i], 475+i*6, 35-(4+i*4));
    lv_obj_set_style_bg_opa(signalBars[i], LV_OPA_COVER, 0);
    lv_obj_set_style_radius(signalBars[i], 1, 0);
    lv_obj_clear_flag(signalBars[i], LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(signalBars[i], LV_OBJ_FLAG_HIDDEN);
  }
  lv_obj_t* settings = lv_btn_create(bar);
  lv_obj_set_size(settings, 56, 50);
  lv_obj_align(settings, LV_ALIGN_RIGHT_MID, -2, 0);
  lv_obj_set_style_bg_opa(settings, LV_OPA_TRANSP, 0);
  lv_obj_set_style_shadow_width(settings, 0, 0);
  lv_obj_t* gear = lv_label_create(settings);
  lv_label_set_text(gear, LV_SYMBOL_SETTINGS);
  lv_obj_center(gear);
  lv_obj_add_event_cb(settings, openSettings, LV_EVENT_CLICKED, NULL);
  rgbBuffer = (uint8_t*)heap_caps_malloc(IMG*IMG*3, MALLOC_CAP_SPIRAM);
  assert(rgbBuffer);
  rxLine.reserve(MAX_LINE);
  constexpr int GAP = 8;
  const int gridX = (LCD_H_RES - (8*IMG + 7*GAP))/2;
  const int gridY = 68;
  for (int k=0;k<32;k++) {
    pixels[k] = (lv_color_t*)heap_caps_calloc(IMG*IMG, sizeof(lv_color_t), MALLOC_CAP_SPIRAM);
    assert(pixels[k]);
    images[k].header.cf = LV_IMG_CF_TRUE_COLOR;
    images[k].header.w = IMG; images[k].header.h = IMG;
    images[k].data_size = IMG*IMG*sizeof(lv_color_t);
    images[k].data = (const uint8_t*)pixels[k];
    int x = gridX+(k%8)*(IMG+GAP);
    int y = gridY+(k/8)*(IMG+GAP);
    imageObjects[k] = lv_img_create(screen);
    lv_img_set_src(imageObjects[k], &images[k]);
    lv_obj_set_pos(imageObjects[k], x, y);
    lv_obj_add_flag(imageObjects[k], LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(imageObjects[k], LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_PRESS_LOCK);
    lv_obj_set_style_outline_color(imageObjects[k], lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_outline_pad(imageObjects[k], 1, 0);
    lv_obj_set_style_outline_width(imageObjects[k], 0, 0);
    lv_obj_add_event_cb(imageObjects[k], keyTouchEvent, LV_EVENT_ALL, (void*)(intptr_t)k);
    placeholders[k] = createLabel(screen, "--", x+IMG/2-8, y+IMG/2-8, 0x94A3B8);
  }
}

void clearImages() {
  for(int k=0;k<32;k++) {
    if (!pixels[k]) continue;
    memset(pixels[k],0,IMG*IMG*sizeof(lv_color_t));
    lv_img_cache_invalidate_src(&images[k]);
    lv_obj_invalidate(imageObjects[k]);
    lv_obj_clear_flag(placeholders[k], LV_OBJ_FLAG_HIDDEN);
  }
}

bool ethernetOnline() {
  return ethernetStarted && ETH.linkUp() && ETH.hasIP();
}

bool wifiOnline() {
  return wifiStarted && WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0,0,0,0);
}

bool networkOnline() {
  return useWifi ? wifiOnline() : ethernetOnline();
}

void serviceWiFi() {
  if (scanRunning || scanRequested || !useWifi || !wifiStarted || wifiOnline()) return;
  if (millis() - lastWifiAttempt < WIFI_RETRY_MS) return;
  lastWifiAttempt = millis();
  Serial.println("[WiFi] Retrying connection");
  WiFi.reconnect();
}

void updateNetworkUI() {
  const bool online = networkOnline();
  const bool connected = online && registeredSurface && satellite.connected();
  uint32_t netColor = online ? 0x4ADE80 : 0xFBBF24;
  int bars = 0;
  if (useWifi && online) {
    // Avoid RSSI requests while the remote Wi-Fi radio is scanning.
    if (!scanRunning && !scanRequested && (!rssiSampled || millis()-lastRSSIUpdate >= 5000)) {
      lastRSSIUpdate = millis();
      rssiSampled = true;
      int r = WiFi.RSSI();
      rssiValid = r < 0 && r >= -127;
      if (rssiValid) cachedRSSI = r;
    }
    if (rssiValid) {
      bars = cachedRSSI >= -55 ? 4 : cachedRSSI >= -67 ? 3 : cachedRSSI >= -75 ? 2 : 1;
      netColor = bars >= 3 ? 0x4ADE80 : bars == 2 ? 0xFBBF24 : 0xF87171;
      lv_label_set_text_fmt(statusLabel, "Wi-Fi %d dBm | %s", cachedRSSI, WiFi.localIP().toString().c_str());
    } else {
      lv_label_set_text_fmt(statusLabel, "Wi-Fi | %s", WiFi.localIP().toString().c_str());
    }
  } else {
    rssiValid = false;
    rssiSampled = false;
    if (useWifi) {
      if (wifiTimedOut || !wifiStarted) {
        lv_label_set_text_fmt(statusLabel,"Wi-Fi: %s",wifiReason.load()==202 || wifiReason.load()==203 ? "Auth failed" : wifiFailureText());
        netColor=0xF87171;
      } else lv_label_set_text(statusLabel,wifiEverOnline ? "Wi-Fi: Reconnecting" : "Wi-Fi: Connecting");
    } else if (online) {
      lv_label_set_text_fmt(statusLabel, "LAN | %s", ETH.localIP().toString().c_str());
    } else if (!ethernetStarted) {
      lv_label_set_text(statusLabel, "LAN: Init failed"); netColor = 0xF87171;
    } else if (!ETH.linkUp()) {
      lv_label_set_text(statusLabel, "LAN: Disconnected"); netColor = 0xF87171;
    } else {
      lv_label_set_text(statusLabel, "LAN: Waiting for IP");
    }
  }
  lv_obj_set_style_text_color(statusLabel, lv_color_hex(netColor), 0);
  for (int i=0; i<4; ++i) {
    if (useWifi) lv_obj_clear_flag(signalBars[i], LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(signalBars[i], LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(signalBars[i], lv_color_hex(i<bars ? netColor : 0x58616D), 0);
  }
  lv_label_set_text(connectionLabel, connected ? "SAT: Connected" : (online && configured ? "SAT: Connecting" : "SAT: Offline"));
  lv_obj_set_style_bg_color(connectionDot, lv_color_hex(connected ? 0x4ADE80 : (online && configured ? 0xE5AB42 : 0xEF4444)), 0);
}

void resetSatellite()
{
  releaseActiveKey();
  if (registeredSurface || keysReceived) clearImages();
  reportBatch();
  prevImageUs=0;
  satellite.stop();
  rxLine = "";
  discardLine = false;
  registeredSurface = false;
  keysReceived = 0;
  memset(keySeen, 0, sizeof(keySeen));
}

static void closeSettings() {
  lv_obj_del_async(settingsPanel);
  settingsOpen = false;
  settingsPanel = nullptr;
  touchLocked = true;
}
static void layoutSettingsFooter(bool editing) {
  int y = editing ? 324 : 548;
  lv_obj_set_y(settingsError,y-28);
  lv_obj_set_y(credit1,y+2); lv_obj_set_y(credit2,y+22);
  lv_obj_set_y(cancelBtn,y); lv_obj_set_y(saveBtn,y);
}
static void hideSettingsKeyboard() {
  lv_obj_t* old=lv_keyboard_get_textarea(keyboard);
  lv_keyboard_set_textarea(keyboard,nullptr);
  if(old) lv_obj_clear_state(old,LV_STATE_FOCUSED|LV_STATE_EDITED);
  lv_obj_add_flag(keyboard,LV_OBJ_FLAG_HIDDEN);
  layoutSettingsFooter(false);
}
static void showSettingsKeyboard(lv_obj_t* field) {
  lv_keyboard_set_textarea(keyboard,field);
  lv_keyboard_set_mode(keyboard,field == portField ? LV_KEYBOARD_MODE_NUMBER : LV_KEYBOARD_MODE_TEXT_LOWER);
  lv_obj_clear_flag(keyboard,LV_OBJ_FLAG_HIDDEN);
  layoutSettingsFooter(true);
}
static void keyboardDone(lv_event_t* e) { hideSettingsKeyboard(); }
static void showSettingsTab(int index) {
  hideSettingsKeyboard();
  for(int i=0;i<3;i++) {
    if(i==index) lv_obj_clear_flag(settingPages[i],LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(settingPages[i],LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(tabButtons[i],lv_color_hex(i==index?0x2196F3:0x35404D),0);
  }
}
static void tabClicked(lv_event_t* e) { showSettingsTab((int)(intptr_t)lv_event_get_user_data(e)); }
static void fieldEvent(lv_event_t* e) { showSettingsKeyboard(lv_event_get_target(e)); }
static void cancelSettings(lv_event_t* e) {
  if (restartPending) return;
  if (!configured) { lv_label_set_text(settingsError, "Save a configuration before connecting."); return; }
  applyBrightness(savedBrightness);
  closeSettings();
}
static void saveSettings(lv_event_t* e) {
  if (restartPending) return;
  if (scanRunning) { lv_label_set_text(settingsError,"Wi-Fi scan finishing. Please try again shortly."); return; }
  IPAddress ip;
  const char* ipText = lv_textarea_get_text(ipField);
  const char* portText = lv_textarea_get_text(portField);
  const char* id = lv_textarea_get_text(idField);
  unsigned long port = strtoul(portText, nullptr, 10);
  if (!ip.fromString(ipText) || ip[0] == 0 || ip[0] >= 224 || port < 1 || port > 65535 || !*portText || strspn(portText,"0123456789") != strlen(portText)) {
    showSettingsTab(1); lv_label_set_text(settingsError,"Enter a valid IPv4 address and port (1-65535)."); return;
  }
  if (!*id || strlen(id)>40 || strspn(id,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_") != strlen(id)) {
    showSettingsTab(1); lv_label_set_text(settingsError,"Device ID: 1-40 letters, digits, hyphens or underscores."); return;
  }
  String host = lv_textarea_get_text(hostnameField);
  host.toLowerCase();
  if (!validMdnsHost(host)) {
    showSettingsTab(0); lv_label_set_text(settingsError,"Hostname: 1-63 letters, digits or hyphens; no leading/trailing hyphen."); return;
  }
  bool newWifi = lv_dropdown_get_selected(modeField) == 1;
  const char* ssid = lv_textarea_get_text(ssidField);
  const char* password = lv_textarea_get_text(passwordField);
  size_t plen = strlen(password);
  bool hexPSK = plen == 64 && strspn(password,"0123456789abcdefABCDEF") == 64;
  if (newWifi && (!*ssid || strlen(ssid)>32 || (plen && (plen<8 || (plen>63 && !hexPSK))))) {
    showSettingsTab(0); lv_label_set_text(settingsError,"Wi-Fi: SSID 1-32 bytes; password empty, 8-63 bytes or 64 hex digits."); return;
  }
  if (strlen(ssid)>32 || plen>64) { showSettingsTab(0); lv_label_set_text(settingsError,"Wi-Fi credentials too long."); return; }
  bool networkChanged = newWifi != useWifi || wifiSSID != ssid || wifiPassword != password;
  bool satelliteChanged = !configured || ip != companionIP || port != companionPort || deviceID != id;
  NetworkConfig n = {}; n.magic=0x4E455431; n.mode=newWifi; strcpy(n.ssid,ssid); strcpy(n.password,password);
  Config c = {}; c.magic=0x434F4D50; for(int i=0;i<4;i++) c.ip[i]=ip[i]; c.port=port; strcpy(c.id,id);
  if (!prefs.begin("companion",false)) { lv_label_set_text(settingsError,"Storage unavailable."); return; }
  size_t written=prefs.putBytes("config",&c,sizeof(c));
  size_t nwritten = written == sizeof(c) ? prefs.putBytes("network",&n,sizeof(n)) : 0;
  size_t bwritten = nwritten == sizeof(n) ? prefs.putUChar("brightness",previewBrightness) : 0;
  size_t hwritten = bwritten == 1 ? prefs.putString("mdnsHost",host) : 0;
  prefs.end();
  if (hwritten != host.length() || written!=sizeof(c) || nwritten!=sizeof(n) || bwritten!=1) { lv_label_set_text(settingsError,"Save failed. Try again."); return; }
  configuredMdnsHost=host;
  savedBrightness=previewBrightness;
  if (satelliteChanged || networkChanged) resetSatellite();
  companionIP=ip; companionPort=port; deviceID=id; configured=true;
  if (satelliteChanged || networkChanged) lastSatelliteAttempt=millis()-5000UL;
  if (networkChanged) {
    lv_label_set_text(settingsError,"Saved. Restarting...");
    restartPending=true; restartAt=millis();
    return;
  }
  closeSettings();
}
static lv_obj_t* makeField(lv_obj_t* panel,const char* label,const char* value,int y,int maxLen,const char* accepted) {
  createLabel(panel,label,24,y+8,0xFFFFFF);
  lv_obj_t* field=lv_textarea_create(panel);
  lv_obj_set_pos(field,250,y); lv_obj_set_size(field,710,42);
  lv_textarea_set_one_line(field,true); lv_textarea_set_max_length(field,maxLen);
  lv_textarea_set_accepted_chars(field,accepted); lv_textarea_set_text(field,value);
  lv_obj_add_event_cb(field,fieldEvent,LV_EVENT_CLICKED,NULL);
  return field;
}
static lv_obj_t* settingsButton(lv_obj_t* panel,const char* title,int x,lv_event_cb_t cb) {
  lv_obj_t* b=lv_btn_create(panel); lv_obj_set_pos(b,x,324); lv_obj_set_size(b,180,40);
  lv_obj_t* l=lv_label_create(b); lv_label_set_text(l,title); lv_obj_center(l);
  lv_obj_add_event_cb(b,cb,LV_EVENT_CLICKED,NULL);
  return b;
}
// Scan UI is owned by the LVGL loop. No UI access from Wi-Fi event callbacks.
static void closeScan(lv_event_t* e) {
  if (!scanPanel) return;
  lv_obj_del_async(scanPanel);
  scanPanel=nullptr; scanList=nullptr; scanStatus=nullptr;
  scanRequested=false; scanWarming=false; scanRetryWaiting=false;
  // Let an active asynchronous scan finish before releasing its results/radio.
  if (!scanRunning && scanTemporaryRadio) {
    WiFi.mode(WIFI_OFF); scanTemporaryRadio=false;
  }
}
static void selectScanNetwork(lv_event_t* e) {
  if (!scanPanel || !settingsOpen || restartPending) return;
  int i=(int)(intptr_t)lv_event_get_user_data(e);
  if(i<0 || i>=scanNameCount) return;
  if (String(lv_textarea_get_text(ssidField)) != scanNames[i])
    lv_textarea_set_text(passwordField, "");
  lv_textarea_set_text(ssidField,scanNames[i].c_str());
  lv_dropdown_set_selected(modeField,1);
  showSettingsKeyboard(passwordField);
  closeScan(nullptr);
}
static void requestScan(lv_event_t* e) {
  if (!scanPanel || scanRunning || scanRequested) return;
  lv_obj_clean(scanList); scanNameCount=0;
  lv_label_set_text(scanStatus,"Scanning nearby networks...");
  scanRetries=0; scanRetryWaiting=false;
  scanRequested=true;
}
static void scanButton(lv_obj_t* parent,const char* text,int x,int y,int w,lv_event_cb_t cb) {
  lv_obj_t* b=lv_btn_create(parent); lv_obj_set_pos(b,x,y); lv_obj_set_size(b,w,parent == settingsPanel ? 36 : 42);
  lv_obj_t* l=lv_label_create(b); lv_label_set_text(l,text); lv_obj_center(l);
  lv_obj_add_event_cb(b,cb,LV_EVENT_CLICKED,nullptr);
}
static void openScan(lv_event_t* e) {
  if (scanPanel || restartPending) return;
  hideSettingsKeyboard();
  scanPanel=lv_obj_create(settingsPanel); lv_obj_remove_style_all(scanPanel);
  lv_obj_set_size(scanPanel,LCD_H_RES,LCD_V_RES); lv_obj_set_pos(scanPanel,0,0);
  lv_obj_set_style_bg_color(scanPanel,lv_color_hex(0x252A32),0);
  lv_obj_set_style_bg_opa(scanPanel,LV_OPA_COVER,0);
  lv_obj_clear_flag(scanPanel,LV_OBJ_FLAG_SCROLLABLE);
  createLabel(scanPanel,"AVAILABLE WI-FI NETWORKS",24,20,0xFFFFFF);
  scanStatus=createLabel(scanPanel,"Scanning nearby networks...",24,65,0xFBBF24);
  scanList=lv_list_create(scanPanel); lv_obj_set_pos(scanList,24,100);
  lv_obj_set_size(scanList,LCD_H_RES-48,LCD_V_RES-180);
  scanButton(scanPanel,"Rescan",24,LCD_V_RES-60,150,requestScan);
  scanButton(scanPanel,"Enter SSID Manually",200,LCD_V_RES-60,270,closeScan);
  scanButton(scanPanel,"Back",LCD_H_RES-174,LCD_V_RES-60,150,closeScan);
  if (!scanRunning) requestScan(nullptr);
}
static void finishScan(int n) {
  scanRunning=false;
  if(n<0 && scanPanel && scanRetries<3) {
    Serial.printf("[SCAN] Result: %d APs; retry %u/3 in 2 seconds\n",n,(unsigned)(scanRetries+1));
    WiFi.scanDelete();
    ++scanRetries;
    scanRetryAt=millis(); scanRetryWaiting=true; scanRequested=true;
    lv_label_set_text_fmt(scanStatus,"Retrying Wi-Fi scan... (%u/3)",(unsigned)scanRetries);
    return;
  }
  scanRetryWaiting=false;
  if(scanPanel) {
    lv_obj_clean(scanList); scanNameCount=0;
    if(n<0) lv_label_set_text(scanStatus,"Scan failed. Try Rescan or enter SSID manually.");
    else {
      // Pick strongest remaining AP each pass; merge duplicate SSIDs.
      int ceiling=32767, previousIndex=-1;
      for(int pass=0;pass<n && scanNameCount<64;pass++) {
        int best=-1, strength=-32768;
        for(int i=0;i<n;i++) {
          int r=WiFi.RSSI(i);
          if(r>ceiling || (r==ceiling && i<=previousIndex)) continue;
          if(r>strength) {best=i;strength=r;}
        }
        if(best<0) break;
        ceiling=strength; previousIndex=best;
        String name=WiFi.SSID(best);
        if(!name.length() || name.length()>32) continue;
        bool duplicate=false;
        for(int j=0;j<scanNameCount;j++) if(scanNames[j]==name) duplicate=true;
        if(duplicate) continue;
        int idx=scanNameCount++; scanNames[idx]=name;
        int bars=strength>=-55?4:strength>=-67?3:strength>=-75?2:1;
        String title=name+"    "+String(strength)+" dBm    "+String(bars)+"/4    "+(WiFi.encryptionType(best)==WIFI_AUTH_OPEN?"Open":"Secured");
        lv_obj_t* b=lv_list_add_btn(scanList,LV_SYMBOL_WIFI,title.c_str());
        lv_obj_set_height(b,52);
        lv_obj_add_event_cb(b,selectScanNetwork,LV_EVENT_CLICKED,(void*)(intptr_t)idx);
      }
      lv_label_set_text_fmt(scanStatus,"%d networks found. Select a network or enter SSID manually.",scanNameCount);
    }
  }
  Serial.printf("[SCAN] Result: %d APs\n",n);
  WiFi.scanDelete();
  // Keep temporary STA alive while the scan panel is open, including Rescan.
  if(scanTemporaryRadio && !scanPanel) { WiFi.mode(WIFI_OFF); scanTemporaryRadio=false; }
}
static void serviceScan() {
  if(scanRequested && !scanRunning) {
    if(!scanPanel) {scanRequested=false; scanWarming=false; scanRetryWaiting=false; return;}
    if(scanRetryWaiting && millis()-scanRetryAt<2000) return;
    scanRetryWaiting=false;
    if(!wifiStarted && !scanTemporaryRadio) {
      if(!WiFi.mode(WIFI_STA)) {scanRequested=false;finishScan(-2);return;}
      scanTemporaryRadio=true;
      WiFi.setAutoReconnect(false);
      bool sleepOK=WiFi.setSleep(false);
      Serial.printf("[SCAN] Temporary STA enabled; setSleep(false): %s\n",sleepOK?"OK":"FAILED");
      scanReadyAt=millis(); scanWarming=true;
    }
    if(scanWarming && millis()-scanReadyAt<1500) return;
    scanWarming=false; scanRequested=false;
    WiFi.scanDelete();
    Serial.println("[SCAN] Starting asynchronous scan");
    scanStartedAt=millis();
    int n=WiFi.scanNetworks(true,false);
    if(n==WIFI_SCAN_RUNNING) scanRunning=true;
    else finishScan(n);
  }
  if(scanRunning) {
    int n=WiFi.scanComplete();
    if(n!=WIFI_SCAN_RUNNING) finishScan(n);
    else if(millis()-scanStartedAt>=SCAN_TIMEOUT_MS) {
      Serial.println("[SCAN] Timeout waiting for scan completion");
      finishScan(WIFI_SCAN_FAILED);
    }
  }
}

void openSettings(lv_event_t* e) {
  if(settingsOpen) return;
  releaseActiveKey(); settingsOpen=true;
  settingsPanel=lv_obj_create(lv_scr_act()); lv_obj_remove_style_all(settingsPanel);
  lv_obj_set_size(settingsPanel,LCD_H_RES,LCD_V_RES); lv_obj_set_pos(settingsPanel,0,0);
  lv_obj_set_style_bg_color(settingsPanel,lv_color_hex(0x252A32),0); lv_obj_set_style_bg_opa(settingsPanel,LV_OPA_COVER,0);
  lv_obj_clear_flag(settingsPanel,LV_OBJ_FLAG_SCROLLABLE);
  createLabel(settingsPanel,"SETTINGS  |  ESP32 Companion v0.13.2",24,16,0xFFFFFF);
  previewBrightness=savedBrightness;
  const char* names[]={"Network","Companion","Display"};
  for(int i=0;i<3;i++) {
    tabButtons[i]=lv_btn_create(settingsPanel);
    lv_obj_set_pos(tabButtons[i],24+i*322,40); lv_obj_set_size(tabButtons[i],308,42);
    lv_obj_t* label=lv_label_create(tabButtons[i]); lv_label_set_text(label,names[i]); lv_obj_center(label);
    lv_obj_add_event_cb(tabButtons[i],tabClicked,LV_EVENT_CLICKED,(void*)(intptr_t)i);
    settingPages[i]=lv_obj_create(settingsPanel); lv_obj_remove_style_all(settingPages[i]);
    lv_obj_set_pos(settingPages[i],0,92); lv_obj_set_size(settingPages[i],LCD_H_RES,202);
    lv_obj_clear_flag(settingPages[i],LV_OBJ_FLAG_SCROLLABLE);
  }
  lv_obj_t* net=settingPages[0]; lv_obj_t* comp=settingPages[1]; lv_obj_t* display=settingPages[2];
  createLabel(net,"Network Mode",24,10,0xFFFFFF);
  modeField=lv_dropdown_create(net);
  lv_obj_set_pos(modeField,250,0); lv_obj_set_size(modeField,710,42);
  lv_dropdown_set_options(modeField,"Ethernet\nWi-Fi"); lv_dropdown_set_selected(modeField,useWifi?1:0);
  ssidField=makeField(net,"Wi-Fi SSID",wifiSSID.c_str(),50,32,NULL); lv_obj_set_width(ssidField,550);
  scanButton(net,"Scan",816,50,144,openScan);
  passwordField=makeField(net,"Wi-Fi Password",wifiPassword.c_str(),100,64,NULL);
  lv_textarea_set_password_mode(passwordField,true); lv_textarea_set_password_show_time(passwordField,0);
  hostnameField=makeField(net,"mDNS Hostname",configuredMdnsHost.c_str(),150,63,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-");
  lv_obj_set_width(hostnameField,640); createLabel(net,".local",900,158,0xFFFFFF);
  ipField=makeField(comp,"Server IPv4",companionIP.toString().c_str(),0,15,"0123456789.");
  portField=makeField(comp,"Satellite Port",String(companionPort).c_str(),50,5,"0123456789");
  idField=makeField(comp,"Device ID",deviceID.c_str(),100,40,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_");
  createLabel(display,"Brightness",24,20,0xFFFFFF);
  lv_obj_t* brightnessSlider=lv_slider_create(display); lv_obj_set_pos(brightnessSlider,250,22); lv_obj_set_size(brightnessSlider,610,18);
  lv_slider_set_range(brightnessSlider,2,20); lv_slider_set_value(brightnessSlider,savedBrightness/5,LV_ANIM_OFF);
  brightnessValue=createLabel(display,"",890,20,0xFFFFFF); lv_obj_set_width(brightnessValue,70);
  lv_obj_set_style_text_align(brightnessValue,LV_TEXT_ALIGN_RIGHT,0); lv_label_set_text_fmt(brightnessValue,"%u%%",unsigned(savedBrightness));
  lv_obj_add_event_cb(brightnessSlider,brightnessChanged,LV_EVENT_VALUE_CHANGED,NULL);
  createLabel(display,"Resolution: 1024 x 600",24,85,0xFFFFFF);
  createLabel(display,"Button Layout: 8 x 4 (32 Keys)",24,125,0xFFFFFF);
  settingsError=createLabel(settingsPanel,"Wi-Fi credentials are only used in Wi-Fi mode.",24,296,0xFBBF24);
  credit1=createLabel(settingsPanel,"Developed by Media4Kids",24,326,0xAAB7C8);
  credit2=createLabel(settingsPanel,"https://media.song4kids.com/",24,346,0x93C5FD);
  cancelBtn=settingsButton(settingsPanel,"Cancel",580,cancelSettings); saveBtn=settingsButton(settingsPanel,"Save & Apply",780,saveSettings);
  keyboard=lv_keyboard_create(settingsPanel); lv_obj_set_size(keyboard,LCD_H_RES,224); lv_obj_align(keyboard,LV_ALIGN_BOTTOM_MID,0,0);
  lv_obj_add_event_cb(keyboard,keyboardDone,LV_EVENT_READY,nullptr); lv_obj_add_event_cb(keyboard,keyboardDone,LV_EVENT_CANCEL,nullptr);
  showSettingsTab(0);

}

// Initial connection timeout is latched until Wi-Fi recovers.
// No modal UI: the status bar reports errors while retries continue.
static void serviceWifiError() {
  if (!useWifi) return;
  if (wifiOnline()) {
    wifiEverOnline=true;
    wifiTimedOut=false;
    return;
  }
  if (wifiEverOnline || wifiTimedOut) return;
  if (millis()-wifiInitialAt < WIFI_INITIAL_TIMEOUT_MS) return;
  wifiTimedOut=true;
  Serial.printf("[WiFi] Initial connection timeout; reason=%d (%s)\n",wifiReason.load(),wifiFailureText());
}

void handleSatelliteLine(const String& line)
{
  if (line.startsWith("KEY-STATE ")) {
    int pos = line.indexOf(" KEY=");
    int bp = line.indexOf(" BITMAP=");
    if(pos<0 || bp<0) { Serial.printf("[SAT] KEY-STATE missing KEY or BITMAP, length=%u\n", (unsigned)line.length()); return; }
    int key = line.substring(pos+5).toInt();
    if(key<0 || key>=32) return;
    int start=bp+8;
    int end;
    // Satellite BITMAP values may be enclosed in double quotes.
    if (start < (int)line.length() && line.charAt(start) == '"') {
      ++start;
      end = line.indexOf('"', start);
      if (end < 0) {
        Serial.printf("[SAT] Missing closing BITMAP quote key=%d\n", key);
        return;
      }
    } else {
      end = line.indexOf(' ', start);
      if (end < 0) end = line.length();
    }
    uint32_t decodeStart=micros();
    size_t decoded=0;
    int rc=mbedtls_base64_decode(rgbBuffer,IMG*IMG*3,&decoded,
      (const unsigned char*)line.c_str()+start,end-start);
    if(rc!=0 || (decoded!=WIRE_IMG*WIRE_IMG*3 && decoded!=IMG*IMG*3)) {
      Serial.printf("[SAT] Bitmap error key=%d rc=%d bytes=%u encoded=%u prefix=%.16s\n",key,rc,(unsigned)decoded,(unsigned)(end-start),line.c_str()+start);
      return;
    }
    uint32_t decodeEnd=micros();
    int side = decoded == WIRE_IMG*WIRE_IMG*3 ? WIRE_IMG : IMG;
    for(int y=0;y<IMG;y++) for(int x=0;x<IMG;x++) {
      int i=((y*side/IMG)*side+x*side/IMG)*3;
      pixels[key][y*IMG+x]=lv_color_make(rgbBuffer[i],rgbBuffer[i+1],rgbBuffer[i+2]);
    }
    uint32_t scaleEnd=micros();
    lv_img_cache_invalidate_src(&images[key]);
    lv_obj_invalidate(imageObjects[key]);
    lv_obj_add_flag(placeholders[key],LV_OBJ_FLAG_HIDDEN);
    if(!keySeen[key]) {keySeen[key]=true; keysReceived++;}
    registeredSurface=true;
    uint32_t uiEnd=micros();
    if (!batchCount) batchStartUs=lineStartUs;
    batchLastUs=uiEnd; batchCount++;
    batchDecode+=decodeEnd-decodeStart; batchScale+=scaleEnd-decodeEnd;
    batchUI+=uiEnd-scaleEnd; batchBytes+=line.length(); batchReadUs+=lineEndUs-lineStartUs;
    Serial.printf("[PERF] key=%d n=%lu bytes=%u gap=%lu ms rx=%lu ms decode=%lu us scale=%lu us UI=%lu us\n", key, (unsigned long)batchCount, (unsigned)line.length(), (unsigned long)(prevImageUs?(lineEndUs-prevImageUs)/1000:0), (unsigned long)((lineEndUs-lineStartUs)/1000), (unsigned long)(decodeEnd-decodeStart), (unsigned long)(scaleEnd-decodeEnd), (unsigned long)(uiEnd-scaleEnd));
    prevImageUs=lineEndUs;
  } else if(line.startsWith("KEYS-CLEAR ")) {
    reportBatch();
    Serial.println("[PERF] KEYS-CLEAR");
    clearImages(); memset(keySeen,0,sizeof(keySeen)); keysReceived=0;
  } else if(line.startsWith("ADD-DEVICE OK")) {
    registeredSurface=true;
  } else if(line.startsWith("KEY-PRESS ")) {
    Serial.printf("[TOUCH ACK] %.240s\n", line.c_str());
  } else if(line.startsWith("PONG")) {
    lastPong=millis();
  } else { Serial.printf("[SAT] %.240s\n", line.c_str()); }

}

void serviceSatellite()
{
  if (!configured) return;
  if (!networkOnline()) {
    resetSatellite();
    satelliteStatus = "Satellite: Waiting for network";
    return;
  }

  if (!satellite.connected() && !satellite.available()) {
    resetSatellite();
    satelliteStatus = "Satellite: Connecting / retrying...";
    if (millis() - lastSatelliteAttempt < 5000) return;
    lastSatelliteAttempt = millis();
    Serial.printf("[SAT] Connecting to %s:%u\n", companionIP.toString().c_str(), companionPort);
    if (!satellite.connect(companionIP, companionPort, 1000)) {
      Serial.println("[SAT] TCP connection failed");
      return;
    }
    Serial.println("[SAT] TCP connected");
    satelliteStatus = "Satellite: TCP connected; registering...";
    satellite.printf("ADD-DEVICE DEVICEID=%s PRODUCT_NAME=\"ESP32 Companion\" KEYS_TOTAL=32 KEYS_PER_ROW=8 BITMAPS=72 COLORS=false TEXT=false\n", deviceID.c_str());
    satellite.print("PING test\n");
    lastPing = lastPong = millis();
  }

  // Read TCP in blocks rather than making a socket call for every byte.
  static uint8_t chunk[4096];
  size_t budget = 16384;
  while (budget) {
    int ready = satellite.available();
    if (ready <= 0) break;
    size_t want = (size_t)ready;
    if (want > sizeof(chunk)) want = sizeof(chunk);
    if (want > budget) want = budget;
    int got = satellite.read(chunk, want);
    if (got <= 0) break;
    budget -= (size_t)got;
    for (int i = 0; i < got; ++i) {
      int c = chunk[i];
      if (c == '\n') {
        lineEndUs=micros();
        if (!discardLine && rxLine.length()) handleSatelliteLine(rxLine);
        rxLine = "";
        discardLine = false;
      } else if (c != '\r' && !discardLine) {
        if (!rxLine.length()) lineStartUs=micros();
        if (rxLine.length() < MAX_LINE) rxLine += (char)c;
        else { Serial.println("[SAT] Line too long"); rxLine = ""; discardLine = true; }
      }
    }
  }

  if (millis() - lastPong > 30000) {
    Serial.println("[SAT] PONG timeout; reconnecting");
    resetSatellite();
    satelliteStatus = "Satellite: Timeout; retrying...";
    lastSatelliteAttempt = millis();
    return;
  }
  if (millis() - lastPing >= 2000) {
    lastPing = millis();
    satellite.print("PING test\n");
  }
  if (registeredSurface) {
    static char status[100];
    snprintf(status, sizeof(status),
      "Satellite: REGISTERED | Images: %u/32 | %s:%u",
      keysReceived, companionIP.toString().c_str(), companionPort);
    satelliteStatus = status;
  }
}

// ========================================
// Setup
// ========================================

void onEvent(arduino_event_id_t event, arduino_event_info_t info) {
  switch (event) {

    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      wifiReason.store(0);
      Serial.println("[WiFi] Got IP address");
      break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
      wifiReason.store(info.wifi_sta_disconnected.reason);
      Serial.printf("[WiFi] Disconnected; reason=%d\n",wifiReason.load());
      break;
    case ARDUINO_EVENT_ETH_START:
      Serial.println("Ethernet Started");
      ETH.setHostname("ESP32-Companion");
      break;

    case ARDUINO_EVENT_ETH_CONNECTED:
      Serial.println("Ethernet Connected");
      break;

    case ARDUINO_EVENT_ETH_GOT_IP:
      Serial.println("================================");
      Serial.println("Ethernet Got IP Address");
      Serial.print("IP Address: ");
      Serial.println(ETH.localIP());
      Serial.print("Subnet Mask: ");
      Serial.println(ETH.subnetMask());
      Serial.print("Gateway: ");
      Serial.println(ETH.gatewayIP());
      Serial.print("MAC Address: ");
      Serial.println(ETH.macAddress());
      Serial.print("Link Speed: ");
      Serial.print(ETH.linkSpeed());
      Serial.println(" Mbps");
      Serial.print("Full Duplex: ");
      Serial.println(ETH.fullDuplex() ? "YES" : "NO");
      Serial.println("================================");
      break;

    case ARDUINO_EVENT_ETH_DISCONNECTED:
      Serial.println("Ethernet Disconnected");
      break;

    case ARDUINO_EVENT_ETH_STOP:
      Serial.println("Ethernet Stopped");
      break;

    default:
      break;
  }
}

#if ENABLE_HTTP_SCREENSHOT
static void bmpLE(uint8_t *p, uint32_t value, unsigned count) {
  for (unsigned i=0; i<count; ++i) p[i] = uint8_t(value >> (8*i));
}

static String captureHtmlEscape(String value) {
  value.replace("&", "&amp;"); value.replace("<", "&lt;");
  value.replace(">", "&gt;"); value.replace("\"", "&quot;");
  value.replace("'", "&#39;"); return value;
}
// mDNS follows the selected network and the saved independent hostname.
static bool mdnsStarted = false;
static String mdnsHost;
static IPAddress mdnsIP;
static uint32_t mdnsLastAttempt = 0;
static bool mdnsAttempted = false;
static void serviceMdns() {
  if (!networkOnline()) {
    if (mdnsStarted) { MDNS.end(); mdnsStarted = false; }
    mdnsAttempted = false;
    return;
  }
  IPAddress ip = useWifi ? WiFi.localIP() : ETH.localIP();
  if (mdnsStarted && (configuredMdnsHost != mdnsHost || ip != mdnsIP)) {
    MDNS.end(); mdnsStarted = false; mdnsAttempted = false;
  }
  if (mdnsStarted) return;
  if (mdnsAttempted && millis()-mdnsLastAttempt < 15000UL) return;
  mdnsAttempted = true; mdnsLastAttempt = millis();
  String host = configuredMdnsHost;
  if (!MDNS.begin(host.c_str())) {
    Serial.println("[mDNS] Start failed; will retry");
    return;
  }
  MDNS.addService("http", "tcp", 80);
  mdnsHost = host; mdnsIP = ip; mdnsStarted = true;
  Serial.printf("[mDNS] http://%s.local/\n", mdnsHost.c_str());
}
static void handleDiagnostics() {
  String report; report.reserve(2200);
  auto field=[&](const char* name, const String& value) { report += name; report += ": "; report += value; report += "\n"; };
  auto num=[&](const char* name, uint32_t value, const char* unit) { field(name,String(value)+unit); };
  report += "ESP32 Companion Diagnostics\n\n[Device]\n";
  field("Firmware","v0.13.2"); field("Device ID",deviceID);
  num("Uptime",uint32_t(esp_timer_get_time()/1000000ULL)," s");
  field("CPU model",ESP.getChipModel()); num("CPU frequency",ESP.getCpuFreqMHz()," MHz");
  num("Flash size",ESP.getFlashChipSize()/1024," KiB");
  report += "\n[Memory]\n";
  num("Free heap",ESP.getFreeHeap()," bytes"); num("Minimum free heap",ESP.getMinFreeHeap()," bytes");
  num("Free PSRAM",ESP.getFreePsram()," bytes"); num("Total PSRAM",ESP.getPsramSize()," bytes");
  report += "\n[Network]\n";
  field("Mode",useWifi?"Wi-Fi":"Ethernet"); field("IP",(useWifi?WiFi.localIP():ETH.localIP()).toString());
  field("mDNS",configuredMdnsHost+".local"+(mdnsStarted?"":" (unavailable)"));
  field("MAC",useWifi?WiFi.macAddress():ETH.macAddress());
  if(useWifi) { field("SSID",wifiSSID); field("RSSI",rssiValid?String(cachedRSSI)+" dBm":"Unavailable"); }
  else num("Link speed",ETH.linkSpeed()," Mbps");
  report += "\n[Companion]\n";
  field("Server",companionIP.toString()+":"+String(companionPort));
  field("Status",registeredSurface && satellite.connected()?"Connected":satelliteStatus);
  num("Keys received",keysReceived," / 32");
  report += "\n[Display]\n";
  field("Resolution","1024 x 600"); num("Brightness",previewBrightness,"%");
  String perf=perfText; perf.replace("\n"," / "); field("LVGL monitor",perf);
  report += "\n[Last completed image batch]\n";
  if(!lastBatchCount) report += "No completed batch yet\n";
  else { num("Images",lastBatchCount,""); num("Elapsed",lastBatchMs," ms"); num("Received",lastBatchBytes," bytes"); num("Decode",lastBatchDecode," ms"); num("Scale",lastBatchScale," ms"); num("UI",lastBatchUI," ms"); num("Receive spans",lastBatchReceive," ms"); }
  report += "\n[Reliability - since boot]\n";
  num("Network reconnects",netReconnects,""); num("Satellite reconnects",satReconnects,"");
  captureServer.sendHeader("Cache-Control","no-store");
  captureServer.send(200,"text/plain; charset=utf-8",report);
}

static void handleCaptureHome() {
  String page = R"CAPWEB(<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>ESP32 Companion | Utility</title><style>
*{box-sizing:border-box}body{margin:0;background:#151a22;color:#edf2f7;font:16px system-ui,-apple-system,sans-serif}main{max-width:1100px;margin:auto;padding:24px}h1{font-size:26px;margin:0}p{color:#aab7c8}dl{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px;background:#202730;padding:16px;border-radius:12px}dt{font-size:12px;color:#aab7c8}dd{margin:4px 0;overflow-wrap:anywhere}.preview{aspect-ratio:1024/600;background:#202730;border:1px solid #475569;border-radius:10px;display:grid;place-items:center;overflow:hidden}.preview img{width:100%;height:auto;display:block}.actions{display:flex;gap:10px;flex-wrap:wrap;margin-top:16px}button{flex:1;min-width:120px;border:0;border-radius:8px;padding:14px;background:#374151;color:white;font:inherit;cursor:pointer}button.primary{background:#1677d2}button:disabled{opacity:.45;cursor:default}#status{min-height:1.5em;overflow-wrap:anywhere}a{color:#93c5fd}@media(max-width:500px){main{padding:14px}h1{font-size:22px}}
.tabs{display:flex;gap:10px;margin:18px 0}.tabs button[aria-selected="true"]{background:#1677d2}#diagReport{white-space:pre-wrap;overflow-wrap:anywhere;background:#202730;padding:18px;border-radius:10px;font:14px/1.6 monospace;user-select:text} [hidden]{display:none!important}</style></head><body><main><h1>ESP32 Companion</h1><p>Device Utility · v0.13.2</p><div class="tabs"><button id="captureTab" aria-selected="true">Screen Capture</button><button id="diagTab" aria-selected="false">Diagnostics</button></div><section id="capturePanel"><dl><div><dt>Device ID</dt><dd id="device">DEVICE_PLACEHOLDER</dd></div><div><dt>Resolution</dt><dd>1024 × 600</dd></div><div><dt>Network</dt><dd>NETWORK_PLACEHOLDER</dd></div><div><dt>IP Address</dt><dd>IP_PLACEHOLDER</dd></div><div><dt>mDNS Hostname</dt><dd>MDNS_PLACEHOLDER</dd></div></dl><div class="preview"><span id="hint">Click Capture Screen to begin</span><img id="preview" alt="Captured ESP32 screen" hidden style="display:none"></div><div class="actions"><button class="primary" id="capture">Capture Screen</button><button id="png" disabled>Save PNG</button><button id="bmp" disabled>Save BMP</button></div><p id="status" role="status" aria-live="polite">Ready</p><p><a href="/screenshot">Direct BMP endpoint</a> · Local network only</p></section><section id="diagPanel" hidden><p>Manual refresh · Report contains local network identifiers. Review before sharing.</p><div class="actions"><button class="primary" id="refreshDiag">Refresh Information</button><button id="copyDiag" disabled>Copy Diagnostic Report</button><button id="downloadDiag" disabled>Download Report</button></div><p id="diagStatus" role="status">Ready</p><pre id="diagReport">No report loaded.</pre></section><footer style="border-top:1px solid #374151;padding-top:16px;margin-top:20px;color:#aab7c8;font-size:14px;text-align:center">Developed by Media4Kids<br><a href="https://media.song4kids.com/" target="_blank" rel="noopener noreferrer">https://media.song4kids.com/</a></footer></main><script>
const $=id=>document.getElementById(id);let raw=null,url=null,stamp='',busy=false;const img=$('preview');function controls(){ $('capture').disabled=busy;$('png').disabled=busy||!raw;$('bmp').disabled=busy||!raw;}function status(t){$('status').textContent=t;}function timestamp(){const d=new Date(),p=n=>String(n).padStart(2,'0');return d.getFullYear()+p(d.getMonth()+1)+p(d.getDate())+'_'+p(d.getHours())+p(d.getMinutes())+p(d.getSeconds());}function save(blob,ext){const u=URL.createObjectURL(blob),a=document.createElement('a');a.href=u;a.download='ESP32_'+stamp+'.'+ext;document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(u),30000);}
$('capture').onclick=async()=>{busy=true;controls();status('Capturing screen…');let next=null;try{const r=await fetch('/screenshot',{cache:'no-store'});if(!r.ok)throw Error(await r.text()||('HTTP '+r.status));const b=await r.blob();next=URL.createObjectURL(b);const test=new Image();await new Promise((ok,no)=>{test.onload=ok;test.onerror=()=>no(Error('Invalid screenshot image'));test.src=next;});if(test.naturalWidth!==1024||test.naturalHeight!==600)throw Error('Unexpected image dimensions');if(url)URL.revokeObjectURL(url);url=next;next=null;raw=b;stamp=timestamp();img.src=url;img.hidden=false;img.style.display='block';$('hint').style.display='none';status('Captured · 1024 × 600 · '+stamp);}catch(e){status('Capture failed: '+e.message+(raw?' (previous capture retained)':''));}finally{if(next)URL.revokeObjectURL(next);busy=false;controls();}};
$('bmp').onclick=()=>{if(raw)save(raw,'bmp');};$('png').onclick=async()=>{if(!raw)return;busy=true;controls();try{const c=document.createElement('canvas');c.width=1024;c.height=600;const im=new Image();await new Promise((ok,no)=>{im.onload=ok;im.onerror=no;im.src=url;});c.getContext('2d').drawImage(im,0,0);const b=await new Promise(ok=>c.toBlob(ok,'image/png'));if(!b)throw Error('PNG conversion failed');save(b,'png');status('PNG ready · '+stamp);}catch(e){status('PNG conversion failed. Save BMP instead.');}finally{busy=false;controls();}};

let diagReport='',diagBusy=false;
function diagControls(){ $('refreshDiag').disabled=diagBusy; $('copyDiag').disabled=diagBusy||!diagReport; $('downloadDiag').disabled=diagBusy||!diagReport; }
async function refreshDiag(){ if(diagBusy)return; diagBusy=true;diagControls();$('diagStatus').textContent='Loading…';try{const r=await fetch('/diagnostics',{cache:'no-store'});if(!r.ok)throw Error('HTTP '+r.status);diagReport=await r.text();$('diagReport').textContent=diagReport;$('diagStatus').textContent='Updated '+new Date().toLocaleTimeString();}catch(e){$('diagStatus').textContent='Refresh failed: '+e.message;}finally{diagBusy=false;diagControls();}}
function tab(diag){$('capturePanel').hidden=diag;$('diagPanel').hidden=!diag;$('captureTab').setAttribute('aria-selected',String(!diag));$('diagTab').setAttribute('aria-selected',String(diag));if(diag&&!diagReport)refreshDiag();}
$('captureTab').onclick=()=>tab(false);$('diagTab').onclick=()=>tab(true);$('refreshDiag').onclick=refreshDiag;
$('copyDiag').onclick=async()=>{try{if(navigator.clipboard&&window.isSecureContext){await navigator.clipboard.writeText(diagReport);}else{const t=document.createElement('textarea');t.value=diagReport;document.body.appendChild(t);t.select();let ok=false;try{ok=document.execCommand('copy');}finally{t.remove();}if(!ok)throw Error('Copy unavailable');}$('diagStatus').textContent='Report copied';}catch(e){$('diagStatus').textContent='Select the report text and copy manually, or download it.';}};
$('downloadDiag').onclick=()=>{const u=URL.createObjectURL(new Blob([diagReport],{type:'text/plain;charset=utf-8'})),a=document.createElement('a');a.href=u;a.download='ESP32_Diagnostics_'+timestamp()+'.txt';document.body.appendChild(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(u),30000);};
</script></body></html>)CAPWEB";
  page.replace("NETWORK_PLACEHOLDER", useWifi ? "Wi-Fi" : "Ethernet");
  page.replace("IP_PLACEHOLDER", (useWifi ? WiFi.localIP() : ETH.localIP()).toString());
  page.replace("MDNS_PLACEHOLDER", mdnsStarted ? mdnsHost + ".local" : configuredMdnsHost + ".local (unavailable)");
  page.replace("DEVICE_PLACEHOLDER", captureHtmlEscape(deviceID));
  captureServer.sendHeader("Cache-Control", "no-store");
  captureServer.send(200, "text/html; charset=utf-8", page);
}

static void handleScreenshot() {
  if (!capturePixels || !captureReady) {
    captureServer.send(503, "text/plain", "Screen capture not ready");
    return;
  }
  // Do not capture a potentially visible password while Settings is open
  // and the password field is actively being edited.
  if (settingsOpen && passwordField && (lv_obj_has_state(passwordField, LV_STATE_FOCUSED) || lv_keyboard_get_textarea(keyboard)==passwordField)) {
    captureServer.send(403, "text/plain", "Leave the password field before capturing");
    return;
  }
  constexpr size_t stride = (LCD_H_RES*3+3)&~size_t(3);
  constexpr size_t bytes = 54 + stride*LCD_V_RES;
  uint8_t *bmp = (uint8_t*)heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
  if (!bmp) { captureServer.send(503,"text/plain","Not enough PSRAM"); return; }
  memset(bmp,0,54);
  bmp[0]='B'; bmp[1]='M'; bmpLE(bmp+2,bytes,4); bmpLE(bmp+10,54,4);
  bmpLE(bmp+14,40,4); bmpLE(bmp+18,LCD_H_RES,4); bmpLE(bmp+22,LCD_V_RES,4);
  bmpLE(bmp+26,1,2); bmpLE(bmp+28,24,2); bmpLE(bmp+34,stride*LCD_V_RES,4);
  for (int y=0;y<LCD_V_RES;++y) {
    uint8_t *row=bmp+54+size_t(LCD_V_RES-1-y)*stride;
    for(int x=0;x<LCD_H_RES;++x) {
      uint16_t c=capturePixels[size_t(y)*LCD_H_RES+x];
      uint8_t r=(c>>11)&31, g=(c>>5)&63, b=c&31;
      row[x*3]=(b<<3)|(b>>2); row[x*3+1]=(g<<2)|(g>>4); row[x*3+2]=(r<<3)|(r>>2);
    }
    memset(row+LCD_H_RES*3,0,stride-LCD_H_RES*3);
  }
  captureServer.sendHeader("Cache-Control","no-store");
  captureServer.sendHeader("Content-Disposition","inline; filename=\"screenshot.bmp\"");
  captureServer.setContentLength(bytes);
  captureServer.send(200,"image/bmp","");
  // Synchronous test implementation; no LVGL calls during transfer.
  captureServer.sendContent(reinterpret_cast<const char*>(bmp),bytes);
  heap_caps_free(bmp);
  Serial.printf("[CAP] BMP response attempted: %u bytes\n",(unsigned)bytes);
}

static void serviceCaptureServer() {
  if (!networkOnline()) {
    if (captureServerStarted) { captureServer.stop(); captureServerStarted=false; }
    return;
  }
  if (!captureServerStarted) {
    captureServer.begin(); captureServerStarted=true;
    Serial.printf("[CAP] http://%s/\n",(useWifi?WiFi.localIP():ETH.localIP()).toString().c_str());
  }
  captureServer.handleClient();
}
#endif

void setup()
{
  Serial.begin(115200);
  Serial.println("ESP32 Companion v0.13.2 - Diagnostics");

  i2c_master_bus_handle_t i2c_handle = NULL;

  i2c_master_bus_config_t i2c_bus_conf = {
    .i2c_port = I2C_NUM_1,
    .sda_io_num = (gpio_num_t)TP_I2C_SDA,
    .scl_io_num = (gpio_num_t)TP_I2C_SCL,
    .clk_source = I2C_CLK_SRC_DEFAULT,
    .glitch_ignore_cnt = 7,
    .intr_priority = 0,
    .trans_queue_depth = 0,
    .flags = {
      .enable_internal_pullup = 1,
    },
  };

  i2c_new_master_bus(&i2c_bus_conf, &i2c_handle);

  lcd.begin();
  touch.begin();

  lcd.get_handle(&lcd_panels);

  lv_init();
#if ENABLE_HTTP_SCREENSHOT
  capturePixels=(uint16_t*)heap_caps_calloc(size_t(LCD_H_RES)*LCD_V_RES,sizeof(uint16_t),MALLOC_CAP_SPIRAM);
  if (!capturePixels) Serial.println("[CAP] PSRAM allocation failed");
  captureServer.on("/",HTTP_GET,handleCaptureHome);
  captureServer.on("/screenshot",HTTP_GET,handleScreenshot);
  captureServer.on("/diagnostics",HTTP_GET,handleDiagnostics);
#endif

  size_t buffer_size =
    sizeof(lv_color_t) * LCD_H_RES * LCD_V_RES;

  buf = (lv_color_t *)heap_caps_malloc(
    buffer_size, MALLOC_CAP_SPIRAM
  );

  buf1 = (lv_color_t *)heap_caps_malloc(
    buffer_size, MALLOC_CAP_SPIRAM
  );

  assert(buf);
  assert(buf1);

  lv_disp_draw_buf_init(
    &draw_buf, buf, buf1, LCD_H_RES * LCD_V_RES
  );

  static lv_disp_drv_t disp_drv;

  lv_disp_drv_init(&disp_drv);

  disp_drv.hor_res = LCD_H_RES;
  disp_drv.ver_res = LCD_V_RES;
  disp_drv.flush_cb = my_disp_flush;
  disp_drv.draw_buf = &draw_buf;
  disp_drv.full_refresh = false;

  lv_disp_drv_register(&disp_drv);

  static lv_indev_drv_t indev_drv;

  lv_indev_drv_init(&indev_drv);
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = my_touchpad_read;

  lv_indev_drv_register(&indev_drv);

  esp_lcd_dpi_panel_event_callbacks_t cbs = {0};

  cbs.on_color_trans_done =
    lvgl_port_flush_dpi_panel_ready_callback;

  esp_lcd_dpi_panel_register_event_callbacks(
    lcd_panels.panel, &cbs, &disp_drv
  );

  loadConfig();
  applyBrightness(savedBrightness);
  createUI();
  if (!configured) openSettings(nullptr);

  lv_timer_handler();

  Network.onEvent(onEvent);
  if (useWifi) {
    wifiInitialAt=millis();
    Serial.println("Starting Wi-Fi...");
    if (wifiSSID.isEmpty()) {
      Serial.println("[WiFi] Set Wi-Fi SSID in Settings");
    } else {
      wifiStarted = WiFi.mode(WIFI_STA);
      if (wifiStarted) {
        WiFi.setAutoReconnect(false); // Retry explicitly in serviceWiFi().
        bool sleepOK = WiFi.setSleep(!WIFI_DISABLE_SLEEP);
        Serial.printf("[WiFi] setSleep(%s): %s\n", WIFI_DISABLE_SLEEP ? "false" : "true", sleepOK ? "OK" : "FAILED");
        WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());
        lastWifiAttempt = millis();
      }
    }
  } else {
    Serial.println("Starting Ethernet...");
    ethernetStarted = ETH.begin(
      ETH_PHY_TYPE, ETH_PHY_ADDR, ETH_PHY_MDC,
      ETH_PHY_MDIO, ETH_PHY_POWER, ETH_CLK_MODE);
    Serial.println(ethernetStarted ? "Ethernet initialization OK" : "Ethernet initialization FAILED");
  }
  updateNetworkUI();
}

// ========================================
// Main Loop
// ========================================

void loop()
{
  uint32_t t=micros();
  lv_timer_handler();
  uint32_t d=micros()-t;
  if(d>lvglMaxUs) lvglMaxUs=d;
  t=micros();
  if (restartPending) {
    if (millis()-restartAt >= 500) ESP.restart();
    delay(5); return;
  }
  serviceScan();
  serviceWiFi();
  serviceWifiError();
  serviceSatellite();
  const bool netNow=networkOnline();
  const bool satNow=netNow && registeredSurface && satellite.connected();
  if(netNow && !netWasOnline) { if(netSeen) ++netReconnects; netSeen=true; }
  if(satNow && !satWasOnline) { if(satSeen) ++satReconnects; satSeen=true; }
  netWasOnline=netNow; satWasOnline=satNow;
#if ENABLE_HTTP_SCREENSHOT
  serviceMdns();
  serviceCaptureServer();
#endif
  d=micros()-t;
  if(d>serviceMaxUs) serviceMaxUs=d;
  if(batchCount && micros()-batchLastUs>2000000UL && !rxLine.length() && !satellite.available()) reportBatch();

  if (millis() - lastUpdate >= 1000) {
    lastUpdate = millis();
    updateNetworkUI();
    positionPerformanceMonitor();
  }

  delay(5);
}
