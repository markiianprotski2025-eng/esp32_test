#ifndef CAMERA_H
#define CAMERA_H

#include <Arduino.h>
#include <esp_camera.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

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

class ICamera {
public:
    virtual ~ICamera() {}
    virtual bool begin() = 0;
    virtual camera_fb_t* getFrame() = 0;
    virtual void releaseFrame(camera_fb_t* fb) = 0;
};

class CameraHandler : public ICamera {
private:
    TaskHandle_t _captureTaskHandle;
    static const int QUEUE_SIZE = 3;

public:
    QueueHandle_t _frameQueue;
    CameraHandler();
    ~CameraHandler();
    bool begin() override;
    camera_fb_t* getFrame() override;
    void releaseFrame(camera_fb_t* fb) override;
};

#endif