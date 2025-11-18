/*******************************************************************************
 * CLEAN & RELIABLE ESP32-CAM MJPEG STREAMER
 * - For AI-Thinker ESP32-CAM
 * - Streams at http://<IP>/stream
 * - Simple HTML viewer at http://<IP>
 *******************************************************************************/

#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

// -------------------- CAMERA PIN CONFIG --------------------
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5

#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// -------------------- WIFI SETTINGS --------------------
const char* ssid     = "WINMACHINICA 4926";
const char* password = "v2057&J0";

WebServer server(80);

// --------------------------------------------------------
//  MJPEG STREAM HANDLER
// --------------------------------------------------------
void handle_stream() {
    WiFiClient client = server.client();
    //client.setTimeout(200);

    // Send MJPEG headers once
    client.print(
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n"
        "Cache-Control: no-cache\r\n"
        "Connection: keep-alive\r\n\r\n"
    );

    Serial.println("Client connected to /stream");

    while (client.connected()) {
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
            Serial.println("Camera frame failed!");
            continue;
        }

        // Boundary
        client.print("--frame\r\n");
        client.print("Content-Type: image/jpeg\r\n");
        client.print("Content-Length: ");
        client.print(fb->len);
        client.print("\r\n\r\n");

        // Send JPEG bytes
        client.write(fb->buf, fb->len);
        client.print("\r\n");

        esp_camera_fb_return(fb);

         // ⭐ Limit FPS (adjust as needed)
        delay(33);  // ~15 FPS
    }

    Serial.println("Stream client disconnected.");
}

// --------------------------------------------------------
//  SIMPLE HTML VIEW PAGE
// --------------------------------------------------------
void handle_index() {
    server.send(200, "text/html",
        "<html>"
        "<body style='margin:0;background:black;'>"
        "<img src=\"/stream\" style=\"width:50%;\">"
        "</body>"
        "</html>"
    );
}

// --------------------------------------------------------
//  SETUP: CAMERA + WIFI + SERVER
// --------------------------------------------------------
void setup() {
    Serial.begin(115200);
    Serial.println("\n[BOOT] ESP32-CAM Streamer");

    // Camera config
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer   = LEDC_TIMER_0;
    config.pin_d0       = Y2_GPIO_NUM;
    config.pin_d1       = Y3_GPIO_NUM;
    config.pin_d2       = Y4_GPIO_NUM;
    config.pin_d3       = Y5_GPIO_NUM;
    config.pin_d4       = Y6_GPIO_NUM;
    config.pin_d5       = Y7_GPIO_NUM;
    config.pin_d6       = Y8_GPIO_NUM;
    config.pin_d7       = Y9_GPIO_NUM;

    config.pin_xclk     = XCLK_GPIO_NUM;
    config.pin_pclk     = PCLK_GPIO_NUM;
    config.pin_vsync    = VSYNC_GPIO_NUM;
    config.pin_href     = HREF_GPIO_NUM;

    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn     = PWDN_GPIO_NUM;
    config.pin_reset    = RESET_GPIO_NUM;

    config.xclk_freq_hz = 16000000;
    config.pixel_format = PIXFORMAT_JPEG;

    // Recommended streaming settings
    config.frame_size   = FRAMESIZE_QVGA;
    config.jpeg_quality = 35;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
    config.fb_count     = 2;

    // Init camera
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera init FAILED (0x%x)\n", err);
        delay(5000);
        ESP.restart();
    }
    // Add filter.
    sensor_t *s = esp_camera_sensor_get();
    s->set_special_effect(s, 2);  // 2 = grayscale

    Serial.println("Camera initialized.");

    // Connect WiFi
    Serial.printf("Connecting to %s", ssid);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(500);
    }
    Serial.println("\nWiFi connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    // Register routes
    server.on("/", handle_index);
    server.on("/stream", handle_stream);

    server.begin();
    Serial.println("Web server started.");
    Serial.printf("Go to: http://%s\n", WiFi.localIP().toString().c_str());
}

// --------------------------------------------------------
//  LOOP
// --------------------------------------------------------
void loop() {
    server.handleClient();
}
