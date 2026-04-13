#include "ui_CameraDisplayPage.h"
#include "camera_capture.h"  // 调用纯摄像头模块

///////////////////// VARIABLES ////////////////////

static lv_obj_t *img_cam;
static lv_timer_t *timer;
static bool _first_into = true;

// 图像描述结构
static lv_image_dsc_t img_dsc = {
    .header.w = CAMERA_WIDTH,
    .header.h = CAMERA_HEIGHT,
    .data_size = CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_PIXEL_SIZE,
    .header.cf = LV_COLOR_FORMAT_RGB565,
    .data = NULL,
};

///////////////////// FUNCTIONS ////////////////////

// 手势事件：左右滑动退出
static void ui_event_Gesture(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_GESTURE)
    {
        lv_dir_t gesture_dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        if(gesture_dir == LV_DIR_LEFT || gesture_dir == LV_DIR_RIGHT)
        {
            lv_lib_pm_OpenPrePage(&page_manager);
        }
    }
}

// 定时器回调：刷新画面
static void timer_flash_cb(lv_timer_t * timer)
{
    if(_first_into)
    {
        _first_into = false;
        
        // 分配内存给图像数据
        img_dsc.data = (uint8_t *)malloc(CAMERA_WIDTH * CAMERA_HEIGHT * CAMERA_PIXEL_SIZE);
        if (!img_dsc.data) {
            printf("[CameraPage] Failed to allocate memory\n");
            ui_msgbox_info("Error", "Failed to allocate memory");
            lv_lib_pm_OpenPrePage(&page_manager);
            return;
        }
        
        // 初始化摄像头（纯摄像头，无AI）
        if (camera_init() != 0) {
            printf("[CameraPage] Failed to init camera\n");
            ui_msgbox_info("Error", "Failed to init camera");
            lv_lib_pm_OpenPrePage(&page_manager);
            return;
        }
        
        printf("[CameraPage] Camera initialized, starting display\n");
    }
    
    // 获取并显示画面
    camera_get_frame((uint8_t *)img_dsc.data);
    lv_image_set_src(img_cam, &img_dsc);
}

///////////////////// SCREEN init ////////////////////

void ui_CameraDisplayPage_init(void)
{
    _first_into = true;
    
    // 创建页面
    lv_obj_t *ui_CameraPage = lv_obj_create(NULL);
    lv_obj_remove_flag(ui_CameraPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_CameraPage, lv_color_hex(0x000000), LV_PART_MAIN);
    
    // 创建图像控件（全屏显示摄像头画面）
    img_cam = lv_image_create(ui_CameraPage);
    lv_obj_set_pos(img_cam, 0, 0);
    lv_obj_set_size(img_cam, CAMERA_WIDTH, CAMERA_HEIGHT);
    
    // 添加手势事件（滑动退出）
    lv_obj_add_event_cb(ui_CameraPage, ui_event_Gesture, LV_EVENT_GESTURE, NULL);
    
    // 添加返回提示（半透明，不遮挡画面）
    // lv_obj_t *tip_label = lv_label_create(ui_CameraPage);
    // lv_label_set_text(tip_label, "back");
    // lv_obj_set_style_text_color(tip_label, lv_color_hex(0xFFFFFF), LV_PART_MAIN);
    // lv_obj_set_style_text_opa(tip_label, LV_OPA_70, LV_PART_MAIN);
    // lv_obj_set_style_text_font(tip_label, &lv_font_montserrat_14, LV_PART_MAIN);
    // lv_obj_align(tip_label, LV_ALIGN_TOP_LEFT, 10, 10);
    
    // // 可选：添加返回按钮
    // lv_obj_t *back_btn = lv_btn_create(ui_CameraPage);
    // lv_obj_set_size(back_btn, 50, 30);
    // lv_obj_align(back_btn, LV_ALIGN_TOP_RIGHT, -10, 10);
    // lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x000000), LV_PART_MAIN);
    // lv_obj_set_style_bg_opa(back_btn, LV_OPA_50, LV_PART_MAIN);
    
    // lv_obj_t *back_label = lv_label_create(back_btn);
    // lv_label_set_text(back_label, "back");
    // lv_obj_center(back_label);
    // lv_obj_add_event_cb(back_btn, ui_event_Gesture, LV_EVENT_CLICKED, NULL);
    
    // 创建定时器（33ms ≈ 30fps）
    timer = lv_timer_create(timer_flash_cb, 33, NULL);
    
    // 加载页面
    lv_scr_load_anim(ui_CameraPage, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 100, 0, true);
    
    printf("[CameraPage] Page initialized\n");
}

///////////////////// SCREEN deinit ////////////////////

void ui_CameraDisplayPage_deinit(void)
{
    if(timer) {
        lv_timer_del(timer);
        timer = NULL;
    }
    
    // 停止摄像头
    camera_deinit();
    
    // 释放图像内存
    if(img_dsc.data) {
        free((void*)img_dsc.data);
        img_dsc.data = NULL;
    }
    
    printf("[CameraPage] Page deinitialized\n");
}