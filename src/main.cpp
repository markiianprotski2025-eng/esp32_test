#include <WiFi.h>
#include <WebServer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "camera.h"

class StreamServer {
private:
    WebServer _server;
    ICamera* _cam;
    SemaphoreHandle_t _mutex;

    void handleStream() {
        WiFiClient client = _server.client();
        
        client.print("HTTP/1.1 200 OK\r\n");
        client.print("Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n");

        while (client.connected()) {
            camera_fb_t* fb = _cam->getFrame();
            if (!fb) break;

            if (xSemaphoreTake(_mutex, portMAX_DELAY)) {
                client.printf("--frame\r\nContent-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n", fb->len);
                int written = 0;
                while (written < (int)fb->len) {
                    written += client.write(fb->buf + written, fb->len - written);
                }
                client.print("\r\n");
                xSemaphoreGive(_mutex);
            }

            _cam->releaseFrame(fb);
        }
    }

public:
    StreamServer(ICamera* cam) : _server(80), _cam(cam) {
        _mutex = xSemaphoreCreateMutex();
    }

    void setup() {
        _server.on("/", [this]() { handleStream(); });
        _server.begin();
    }

    void handleClients() {
        _server.handleClient();
    }
};

const char* ssid = "Markiian";
const char* password = "m_prots_2007";

CameraHandler myCam;
StreamServer server(&myCam);

void captureTaskFn(void* param) {
    CameraHandler* cam = (CameraHandler*)param;
    while (true) {
        camera_fb_t* fb = esp_camera_fb_get();
        if (fb) {
            xQueueSend(cam->_frameQueue, &fb, portMAX_DELAY);
        }
        vTaskDelay(1 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

   
    if (!myCam.begin()) {
        Serial.println("Camera init failed!");
        return;
    }

   
    WiFi.begin(ssid, password);
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
        delay(500);
        Serial.print(".");
    }
    if (WiFi.status() == WL_CONNECTED) {
        WiFi.setSleep(false);
        Serial.println("\nWiFi Connected!");
        Serial.print("Stream URL: http://");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nWiFi connection failed!");
    }

    
    server.setup();
    
    // Запуск задачи захоплення кадрів на ядрі 0
    xTaskCreatePinnedToCore(
        captureTaskFn,
        "CaptureTask",
        4096,
        &myCam,
        5,
        nullptr,
        0
    );
}

void loop() {
    server.handleClients();
}