// #include <lvgl.h>
// #include <TFT_eSPI.h>
// #include <WiFi.h>
// #include <WebServer.h>
// #include <NTPClient.h>
// #include <WiFiUdp.h>
// #include "conf.h"


// TFT_eSPI tft = TFT_eSPI();
// const char* ssid = "CGRG5G";
// const char* password = "qwerty@123";

// WebServer server(80);
// WiFiUDP ntpUDP;
// NTPClient timeClient(ntpUDP, "pool.ntp.org", 0, 60000);

// enum Screen { HOME, LAUNCHER, CYCLIST, MAPS, ALERTS, SYSTEM };
// Screen current_screen = HOME;

// enum Button { NONE, TOP_LEFT, BOTTOM_LEFT, TOP_RIGHT, BOTTOM_RIGHT };
// Button buttonPressed = NONE;

// lv_obj_t *time_label;
// lv_obj_t *bottom_label;

// void updateDisplay();

// static lv_disp_draw_buf_t draw_buf;
// static lv_color_t buf[240 * 10]; // buffer (10 lines)

// void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
// {
//     uint16_t w = area->x2 - area->x1 + 1;
//     uint16_t h = area->y2 - area->y1 + 1;

//     tft.startWrite();
//     tft.setAddrWindow(area->x1, area->y1, w, h);
//     tft.pushColors((uint16_t *)&color_p->full, w * h, true);
//     tft.endWrite();

//     lv_disp_flush_ready(disp); // IMPORTANT
// }

// void my_touchpad_read(lv_indev_drv_t *indev_driver, lv_indev_data_t *data)
// {
//     uint16_t x, y;
//     if (tft.getTouch(&x, &y, 600)) {
//         data->state = LV_INDEV_STATE_PR;
//         data->point.x = x;
//         data->point.y = y;
//     } else {
//         data->state = LV_INDEV_STATE_REL;
//     }
// }

// void update_time_cb(lv_timer_t *timer)
// {
//     if (current_screen == HOME) {
//         timeClient.update();
//         String timeStr = timeClient.getFormattedTime().substring(0, 5); // HH:MM
//         lv_label_set_text(time_label, timeStr.c_str());
//     }
// }

// void icon_event_cb(lv_event_t *e)
// {
//     Screen s = (Screen)(uintptr_t)lv_event_get_user_data(e);
//     current_screen = s;
//     updateDisplay();
// }

// void createHomeScreen()
// {
//     lv_obj_clean(lv_scr_act());
//     time_label = lv_label_create(lv_scr_act());
//     lv_obj_set_style_text_font(time_label, TIME_FONT, 0);
//     lv_obj_center(time_label);
//     bottom_label = lv_label_create(lv_scr_act());
//     lv_label_set_text(bottom_label, "Ready to ride");
//     lv_obj_align(bottom_label, LV_ALIGN_BOTTOM_MID, 0, -10);
// }

// void createLauncher()
// {
//     lv_obj_clean(lv_scr_act());
//     lv_obj_t *cyclist = lv_label_create(lv_scr_act());
//     lv_label_set_text(cyclist, "Cyclist");
//     lv_obj_set_style_text_font(cyclist, ICON_FONT, 0);
//     lv_obj_align(cyclist, LV_ALIGN_TOP_LEFT, 10, 10);
//     lv_obj_add_event_cb(cyclist, icon_event_cb, LV_EVENT_CLICKED, (void*)CYCLIST);

//     lv_obj_t *maps = lv_label_create(lv_scr_act());
//     lv_label_set_text(maps, "Maps");
//     lv_obj_set_style_text_font(maps, ICON_FONT, 0);
//     lv_obj_align(maps, LV_ALIGN_TOP_RIGHT, -10, 10);
//     lv_obj_add_event_cb(maps, icon_event_cb, LV_EVENT_CLICKED, (void*)MAPS);

//     lv_obj_t *alerts = lv_label_create(lv_scr_act());
//     lv_label_set_text(alerts, "Alerts");
//     lv_obj_set_style_text_font(alerts, ICON_FONT, 0);
//     lv_obj_align(alerts, LV_ALIGN_BOTTOM_LEFT, 10, -10);
//     lv_obj_add_event_cb(alerts, icon_event_cb, LV_EVENT_CLICKED, (void*)ALERTS);

//     lv_obj_t *system = lv_label_create(lv_scr_act());
//     lv_label_set_text(system, "System");
//     lv_obj_set_style_text_font(system, ICON_FONT, 0);
//     lv_obj_align(system, LV_ALIGN_BOTTOM_RIGHT, -10, -10);
//     lv_obj_add_event_cb(system, icon_event_cb, LV_EVENT_CLICKED, (void*)SYSTEM);

//     lv_obj_t *home = lv_label_create(lv_scr_act());
//     lv_label_set_text(home, "Home");
//     lv_obj_set_style_text_font(home, ICON_FONT, 0);
//     lv_obj_align(home, LV_ALIGN_CENTER, 0, 0);
//     lv_obj_add_event_cb(home, icon_event_cb, LV_EVENT_CLICKED, (void*)HOME);
// }

// void createAppScreen(const char* name)
// {
//     lv_obj_clean(lv_scr_act());
//     lv_obj_t *label = lv_label_create(lv_scr_act());
//     lv_label_set_text(label, name);
//     lv_obj_set_style_text_font(label, APP_FONT, 0);
//     lv_obj_center(label);
// }

// void updateDisplay()
// {
//     switch (current_screen) {
//         case HOME: createHomeScreen(); break;
//         case LAUNCHER: createLauncher(); break;
//         case CYCLIST: createAppScreen("Cyclist"); break;
//         case MAPS: createAppScreen("Maps"); break;
//         case ALERTS: createAppScreen("Alerts"); break;
//         case SYSTEM: createAppScreen("System"); break;
//     }
// }

// void handleButton(Button btn)
// {
//     if (current_screen == HOME && btn == TOP_RIGHT) {
//         current_screen = LAUNCHER;
//         updateDisplay();
//     }
//     // Add more logic if needed
// }

// void setup()
// {
//     Serial.begin(115200);
//     tft.begin();
//     tft.setRotation(2);

//     Serial.println("Starting Execution...");

//     WiFi.begin(ssid, password);
//     while (WiFi.status() != WL_CONNECTED) {
//         delay(1000);
//     }
//     Serial.println("Connected to WiFi");
//     Serial.println(WiFi.localIP());
//     timeClient.begin();

//     lv_init();

//     lv_disp_draw_buf_init(&draw_buf, buf, NULL, 240 * 10);

//     static lv_disp_drv_t disp_drv;
//     lv_disp_drv_init(&disp_drv);

//     disp_drv.hor_res = 240;
//     disp_drv.ver_res = 320;
//     disp_drv.flush_cb = my_disp_flush;
//     disp_drv.draw_buf = &draw_buf;

//     lv_disp_drv_register(&disp_drv);

//     lv_indev_drv_t indev_drv;
//     lv_indev_drv_init(&indev_drv);
//     indev_drv.type = LV_INDEV_TYPE_POINTER;
//     indev_drv.read_cb = my_touchpad_read;
//     lv_indev_drv_register(&indev_drv);

//     lv_timer_create(update_time_cb, 1000, NULL);

//     server.on("/", HTTP_GET, [](){
//         String html = "<html><head><title>Watch Controls</title></head><body><h1>Watch Controls</h1>"
//                       "<button onclick=\"fetch('/button/topleft')\">Top Left</button><br><br>"
//                       "<button onclick=\"fetch('/button/bottomleft')\">Bottom Left</button><br><br>"
//                       "<button onclick=\"fetch('/button/topright')\">Top Right</button><br><br>"
//                       "<button onclick=\"fetch('/button/bottomright')\">Bottom Right</button>"
//                       "</body></html>";
//         server.send(200, "text/html", html);
//     });

//     server.on("/button/topleft", HTTP_GET, [](){ buttonPressed = TOP_LEFT; server.send(200, "text/plain", "OK"); });
//     server.on("/button/bottomleft", HTTP_GET, [](){ buttonPressed = BOTTOM_LEFT; server.send(200, "text/plain", "OK"); });
//     server.on("/button/topright", HTTP_GET, [](){ buttonPressed = TOP_RIGHT; server.send(200, "text/plain", "OK"); });
//     server.on("/button/bottomright", HTTP_GET, [](){ buttonPressed = BOTTOM_RIGHT; server.send(200, "text/plain", "OK"); });

//     server.begin();

//     updateDisplay();
// }

// void loop()
// {
//     server.handleClient();
//     if (buttonPressed != NONE) {
//         handleButton(buttonPressed);
//         buttonPressed = NONE;
//     }
//     lv_timer_handler();   // LVGL task handler
//     delay(5);
// }