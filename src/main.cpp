#include <lvgl.h>
#include <TFT_eSPI.h>
#include <WiFi.h>
#include <WebServer.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include "conf.h"


TFT_eSPI tft = TFT_eSPI();
const char* ssid = "charanz";
const char* password = "charan123";

WebServer server(80);
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 0, 60000);
const long LOCAL_TIME_OFFSET_SECONDS = 2 * 60 * 60; // Europe/Berlin summer time (CEST)

enum Screen { HOME, LAUNCHER, CYCLIST, MAPS, ALERTS, SYSTEM };
Screen current_screen = HOME;

enum Button { NONE, TOP_LEFT, BOTTOM_LEFT, TOP_RIGHT, BOTTOM_RIGHT };
Button buttonPressed = NONE;

const char* app_names[] = {"Cyclist", "Maps", "Alerts", "System"};
const char* app_icons[] = {LV_SYMBOL_REFRESH, LV_SYMBOL_GPS, LV_SYMBOL_WARNING, LV_SYMBOL_SETTINGS};
const Screen app_screens[] = {CYCLIST, MAPS, ALERTS, SYSTEM};
int launcher_selected_index = 0;
uint32_t last_lv_tick_ms = 0;

lv_obj_t *time_label;
lv_obj_t *bottom_label;
lv_obj_t *launcher_items[4];

void updateDisplay();

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[240 * 10]; // buffer (10 lines)
static lv_disp_drv_t disp_drv;
static lv_indev_drv_t indev_drv;

void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
{
    uint16_t w = area->x2 - area->x1 + 1;
    uint16_t h = area->y2 - area->y1 + 1;

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t *)&color_p->full, w * h, true);
    tft.endWrite();

    lv_disp_flush_ready(disp); // IMPORTANT
}

void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data)
{
    uint16_t x, y;
    if (tft.getTouch(&x, &y, 600)) {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = x;
        data->point.y = y;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }
}

void update_time_cb(lv_timer_t *timer)
{
    if (current_screen == HOME && time_label != NULL) {
        timeClient.update();
        String timeStr = timeClient.getFormattedTime(); // HH:MM:SS
        lv_label_set_text(time_label, timeStr.c_str());
        lv_obj_invalidate(time_label);
    }
}

void icon_event_cb(lv_event_t *e)
{
    Screen s = (Screen)(uintptr_t)lv_event_get_user_data(e);
    current_screen = s;
    updateDisplay();
}

void createHomeScreen()
{
    lv_obj_clean(lv_scr_act());
    timeClient.update();
    String timeStr = timeClient.getFormattedTime(); // HH:MM:SS
    time_label = lv_label_create(lv_scr_act());
    lv_label_set_text(time_label, timeStr.c_str());
    lv_obj_set_style_text_font(time_label, TIME_FONT, 0);
    lv_obj_set_style_text_color(time_label, lv_color_hex(0x00BFFF), 0);
    lv_obj_center(time_label);
    bottom_label = lv_label_create(lv_scr_act());
    lv_label_set_text(bottom_label, "ready to ride");
    lv_obj_align(bottom_label, LV_ALIGN_BOTTOM_MID, 0, -10);
}

void createLauncher()
{
    lv_obj_clean(lv_scr_act());

    const int cell_w = 120;
    const int cell_h = 145;
    const int start_y = 20;
    
    for (int i = 0; i < 4; i++) {
        int row = i / 2;
        int col = i % 2;

        launcher_items[i] = lv_obj_create(lv_scr_act());
        lv_obj_set_size(launcher_items[i], 104, 116);
        lv_obj_set_pos(launcher_items[i], col * cell_w + 8, start_y + row * cell_h);
        lv_obj_set_style_radius(launcher_items[i], 8, 0);
        lv_obj_set_style_pad_all(launcher_items[i], 0, 0);
        lv_obj_set_style_bg_color(launcher_items[i], lv_color_hex(0x101820), 0);
        lv_obj_set_style_bg_opa(launcher_items[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(launcher_items[i], 2, 0);
        lv_obj_set_style_border_color(launcher_items[i], lv_color_hex(0x1F2A34), 0);

        if (i == launcher_selected_index) {
            lv_obj_set_style_border_color(launcher_items[i], lv_color_hex(0x00BFFF), 0);
            lv_obj_set_style_bg_color(launcher_items[i], lv_color_hex(0x123040), 0);
        }

        lv_obj_t *icon = lv_label_create(launcher_items[i]);
        lv_label_set_text(icon, app_icons[i]);
        lv_obj_set_style_text_font(icon, TIME_FONT, 0);
        lv_obj_set_style_text_color(icon, lv_color_hex(0x00BFFF), 0);
        lv_obj_align(icon, LV_ALIGN_TOP_MID, 0, 18);

        lv_obj_t *name = lv_label_create(launcher_items[i]);
        lv_label_set_text(name, app_names[i]);
        lv_obj_set_style_text_font(name, ICON_FONT, 0);
        lv_obj_set_style_text_color(name, lv_color_hex(0xFFFFFF), 0);
        lv_obj_align(name, LV_ALIGN_BOTTOM_MID, 0, -16);
    }
}

void createAppScreen(const char* name)
{
    lv_obj_clean(lv_scr_act());
    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, name);
    lv_obj_set_style_text_font(label, APP_FONT, 0);
    lv_obj_center(label);
}

void updateDisplay()
{
    switch (current_screen) {
        case HOME: createHomeScreen(); break;
        case LAUNCHER: createLauncher(); break;
        case CYCLIST: createAppScreen("Cyclist"); break;
        case MAPS: createAppScreen("Maps"); break;
        case ALERTS: createAppScreen("Alerts"); break;
        case SYSTEM: createAppScreen("System"); break;
    }
    lv_refr_now(NULL); // Force display refresh
}

void handleButton(Button btn)
{
    Serial.print("Handling button: ");
    Serial.println(btn);
    Serial.print("Current screen: ");
    Serial.println(current_screen);
    
    if (btn == BOTTOM_LEFT && current_screen != HOME) {
        Serial.println("Back button pressed");
        current_screen = (current_screen == LAUNCHER) ? HOME : LAUNCHER;
        updateDisplay();
    }
    else if (current_screen == HOME && btn == TOP_RIGHT) {
        Serial.println("Switching to launcher");
        launcher_selected_index = 0;
        current_screen = LAUNCHER;
        updateDisplay();
    }
    else if (current_screen == LAUNCHER) {
        if (btn == TOP_LEFT) {
            Serial.println("Cycling to next app");
            launcher_selected_index = (launcher_selected_index + 1) % 4;
            Serial.print("Selected index: ");
            Serial.println(launcher_selected_index);
            updateDisplay();
        }
        else if (btn == BOTTOM_RIGHT) {
            Serial.println("Selecting app");
            current_screen = app_screens[launcher_selected_index];
            updateDisplay();
        }
        else if (btn == TOP_RIGHT) {
            Serial.println("Back to home");
            current_screen = HOME;
            updateDisplay();
        }
    }
    else if (current_screen != HOME && btn == TOP_RIGHT) {
        Serial.println("Back to home from app");
        current_screen = HOME;
        updateDisplay();
    }
}

void setup()
{
    Serial.begin(115200);
    tft.begin();
    tft.setRotation(2);

    Serial.println("Starting Execution...");

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.println("Connecting to WiFi...");
    }
    Serial.println("Connected to WiFi");
    Serial.println(WiFi.localIP());
    timeClient.begin();
    timeClient.setTimeOffset(LOCAL_TIME_OFFSET_SECONDS);
    timeClient.forceUpdate();

    lv_init();

    lv_disp_draw_buf_init(&draw_buf, buf, NULL, 240 * 10);

    lv_disp_drv_init(&disp_drv);

    disp_drv.hor_res = 240;
    disp_drv.ver_res = 320;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;

    lv_disp_drv_register(&disp_drv);

    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register(&indev_drv);

    lv_timer_create(update_time_cb, 1000, NULL); // Update home clock once per second

    server.on("/", HTTP_GET, [](){
        String html = "<html><head><title>Watch Controls</title>"
                      "<style>"
                      "body { font-family: Arial, sans-serif; background-color: #222; color: white; text-align: center; padding: 20px; }"
                      "h1 { font-size: 2em; margin-bottom: 30px; }"
                      ".button-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 20px; max-width: 400px; margin: 0 auto; }"
                      "button { font-size: 18px; padding: 40px; background-color: #00AA00; color: white; border: none; border-radius: 10px; cursor: pointer; font-weight: bold; }"
                      "button:hover { background-color: #00DD00; }"
                      "button:active { background-color: #008800; }"
                      ".top-left { grid-column: 1; grid-row: 1; }"
                      ".top-right { grid-column: 2; grid-row: 1; }"
                      ".bottom-left { grid-column: 1; grid-row: 2; }"
                      ".bottom-right { grid-column: 2; grid-row: 2; }"
                      "</style>"
                      "</head><body><h1>Watch Controls</h1>"
                      "<div class='button-grid'>"
                      "<button class='top-left' onclick=\"this.disabled=true; fetch('/button/topleft').then(()=>this.disabled=false)\">Top Left</button>"
                      "<button class='top-right' onclick=\"this.disabled=true; fetch('/button/topright').then(()=>this.disabled=false)\">Top Right</button>"
                      "<button class='bottom-left' onclick=\"this.disabled=true; fetch('/button/bottomleft').then(()=>this.disabled=false)\">Bottom Left</button>"
                      "<button class='bottom-right' onclick=\"this.disabled=true; fetch('/button/bottomright').then(()=>this.disabled=false)\">Bottom Right</button>"
                      "</div>"
                      "</body></html>";
        server.send(200, "text/html", html);
    });

    server.on("/button/topleft", HTTP_GET, [](){ buttonPressed = TOP_LEFT; Serial.println("Top left button pressed"); server.send(200, "text/plain", "OK"); });
    server.on("/button/bottomleft", HTTP_GET, [](){ buttonPressed = BOTTOM_LEFT; Serial.println("Bottom left button pressed"); server.send(200, "text/plain", "OK"); });
    server.on("/button/topright", HTTP_GET, [](){ buttonPressed = TOP_RIGHT; Serial.println("Top right button pressed"); server.send(200, "text/plain", "OK"); });
    server.on("/button/bottomright", HTTP_GET, [](){ buttonPressed = BOTTOM_RIGHT; Serial.println("Bottom right button pressed"); server.send(200, "text/plain", "OK"); });

    server.onNotFound([](){ server.send(404, "text/plain", "Not found"); });

    server.begin();

    last_lv_tick_ms = millis();
    updateDisplay();
}

void loop()
{
    uint32_t now = millis();
    lv_tick_inc(now - last_lv_tick_ms);
    last_lv_tick_ms = now;

    server.handleClient();
    if (buttonPressed != NONE) {
        handleButton(buttonPressed);
        buttonPressed = NONE;
    }
    lv_timer_handler();   // LVGL task handler
    delay(1); // Reduced delay for faster display updates
}
