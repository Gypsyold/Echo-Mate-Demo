#include "camera_capture.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <opencv2/core/core.hpp>
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

static pthread_t camera_thread;
static bool camera_running = false;
static bool camera_stop = false;
static uint8_t* camera_frame_buf = NULL;
static pthread_mutex_t frame_mutex = PTHREAD_MUTEX_INITIALIZER;

static void* _camera_capture_loop(void* arg) 
{
    printf("[CameraOnly] Thread started\n");
    
    cv::VideoCapture cap;
    cv::Mat bgr(CAMERA_HEIGHT, CAMERA_WIDTH, CV_8UC3);
    cv::Mat disp(CAMERA_HEIGHT, CAMERA_WIDTH, CV_16UC1);
    
    cap.set(cv::CAP_PROP_FRAME_WIDTH, CAMERA_WIDTH * 2);
    cap.set(cv::CAP_PROP_FRAME_HEIGHT, CAMERA_HEIGHT * 2);
    
    if (!cap.open(0)) {
        printf("[CameraOnly] ERROR: Failed to open camera!\n");
        camera_running = false;
        return NULL;
    }
    
    printf("[CameraOnly] Camera opened successfully\n");
    
    while (!camera_stop) {
        cap >> bgr;
        if (bgr.empty()) continue;
        
        cv::resize(bgr, bgr, cv::Size(CAMERA_WIDTH, CAMERA_HEIGHT), 0, 0, cv::INTER_LINEAR);
        cv::cvtColor(bgr, disp, cv::COLOR_BGR2BGR565);
        
        pthread_mutex_lock(&frame_mutex);
        if (camera_frame_buf) {
            memcpy(camera_frame_buf, disp.data, CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_PIXEL_SIZE);
        }
        pthread_mutex_unlock(&frame_mutex);
        
        usleep(33000);  // ~30fps
    }
    
    cap.release();
    printf("[CameraOnly] Thread stopped\n");
    return NULL;
}


int camera_init(void)
{
    if (camera_running) {
        printf("[CameraOnly] Already running\n");
        return -1;
    }
    
    camera_frame_buf = (uint8_t*)malloc(CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_PIXEL_SIZE);
    if (!camera_frame_buf) {
        printf("[CameraOnly] Failed to allocate buffer\n");
        return -1;
    }
    
    memset(camera_frame_buf, 0, CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_PIXEL_SIZE);
    camera_stop = false;
    
    if (pthread_create(&camera_thread, NULL, _camera_capture_loop, NULL) != 0) {
        printf("[CameraOnly] Failed to create thread\n");
        free(camera_frame_buf);
        camera_frame_buf = NULL;
        return -1;
    }
    
    camera_running = true;
    printf("[CameraOnly] Initialized successfully\n");
    return 0;
}

void camera_get_frame(uint8_t* buffer)
{
    if (!camera_running || !buffer) return;
    
    pthread_mutex_lock(&frame_mutex);
    memcpy(buffer, camera_frame_buf, CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_PIXEL_SIZE);
    pthread_mutex_unlock(&frame_mutex);
}

void camera_deinit(void)
{
    if (!camera_running) return;
    
    printf("[CameraOnly] Stopping...\n");
    camera_stop = true;
    pthread_join(camera_thread, NULL);
    
    if (camera_frame_buf) {
        free(camera_frame_buf);
        camera_frame_buf = NULL;
    }
    
    camera_running = false;
    printf("[CameraOnly] Deinitialized\n");
}

bool camera_is_running(void)
{
    return camera_running;
}
