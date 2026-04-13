#ifndef CAMERA_CAPTURE_H
#define CAMERA_CAPTURE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define CAMERA_WIDTH  320
#define CAMERA_HEIGHT 240
#define CAMERA_PIXEL_SIZE 2

// 去掉 _only 后缀
int camera_init(void);
void camera_get_frame(uint8_t* buffer);
void camera_deinit(void);
bool camera_is_running(void);

#ifdef __cplusplus
}
#endif

#endif