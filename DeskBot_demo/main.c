#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>  // 需要添加这个头文件
#include <string.h>  // 需要添加这个头文件

#include "gui_app/common/lv_lib.h"
#include "gui_app/ui.h"

// 杀死其他 main 进程的函数
static void kill_other_main_processes(void)
{
    // 获取当前进程PID
    pid_t my_pid = getpid();
    
    // 执行命令查找所有 main 进程
    FILE *fp = popen("pidof main", "r");
    if (!fp) {
        return;  // 无法执行命令，直接返回
    }
    
    char line[128];
    if (fgets(line, sizeof(line), fp)) {
        // 解析出所有PID（可能多个，用空格分隔）
        char *token = strtok(line, " \n");
        while (token) {
            pid_t other_pid = atoi(token);
            // 如果是其他进程（不是自己），杀掉它
            if (other_pid > 0 && other_pid != my_pid) {
                // 手动运行时才显示调试信息
                if (isatty(STDOUT_FILENO)) {
                    printf("[Main] Killing old process: PID=%d\n", other_pid);
                }
                kill(other_pid, SIGTERM);  // 发送终止信号
                usleep(50000);  // 等50ms
            }
            token = strtok(NULL, " \n");
        }
    }
    pclose(fp);
    
    // 再等一会儿确保旧进程完全退出
    usleep(100000);  // 100ms
}

static const char *getenv_default(const char *name, const char *dflt)
{
    return getenv(name) ? : dflt;
}

#if LV_USE_EVDEV
static void lv_linux_indev_init(void)
{
    lv_indev_t * touch;
    touch = lv_evdev_create(LV_INDEV_TYPE_POINTER, "/dev/input/event0");
}
#endif

#if LV_USE_LINUX_FBDEV
static void lv_linux_disp_init(void)
{
    const char *device = getenv_default("LV_LINUX_FBDEV_DEVICE", "/dev/fb0");
    lv_display_t * disp = lv_linux_fbdev_create();

    lv_linux_fbdev_set_file(disp, device);
}
#elif LV_USE_LINUX_DRM
static void lv_linux_disp_init(void)
{
    const char *device = getenv_default("LV_LINUX_DRM_CARD", "/dev/dri/card0");
    lv_display_t * disp = lv_linux_drm_create();

    lv_linux_drm_set_file(disp, device, -1);
}
#elif LV_USE_SDL
static void lv_linux_disp_init(void)
{
    const int width = atoi(getenv("LV_SDL_VIDEO_WIDTH") ? : "320");
    const int height = atoi(getenv("LV_SDL_VIDEO_HEIGHT") ? : "240");

    lv_sdl_window_create(width, height);
}

static void lv_linux_indev_init(void)
{
    lv_sdl_mouse_create();
}

#else
#error Unsupported configuration
#endif

int main(void)
{
    // ===== 第一步：杀死其他 main 进程 =====
    // 这个函数会杀掉已经存在的 main 进程（包括开机自启动的那个）
    kill_other_main_processes();
    
    // ===== 第二步：设置调试输出 =====
    if (isatty(STDOUT_FILENO)) {
        // 有终端 = 手动运行 = 调试模式
        printf("\n================================\n");
        printf("System Monitor (Manual Debug Mode)\n");
        printf("================================\n");
        // 保持正常输出
    } else {
        // 无终端 = 后台自启动 = 静默模式
        // 重定向所有输出到 /dev/null
        freopen("/dev/null", "w", stdout);
        freopen("/dev/null", "w", stderr);
    }
    
    // ===== 第三步：正常的初始化流程 =====
    lv_init();

    /*Linux display device init*/
    lv_linux_disp_init();           

    lv_linux_indev_init();

    /*Create a Demo*/
    // lv_demo_widgets();
    // lv_demo_widgets_start_slideshow();
    ui_init();
    
    /*Handle LVGL tasks*/
    while(1) {
        lv_timer_handler();
        usleep(1000);
    }

    return 0;
}