#include "ui_HelloWorld.h"
#include <stdio.h>
#include <string.h>

///////////////////// VARIABLES ////////////////////

// 添加这两行
extern lv_lib_pm_t page_manager;  // 页面管理器


// 页面组件 - 全部声明为全局，方便事件处理函数访问
static lv_obj_t *main_page = NULL;        // 主页面对象
static lv_obj_t *hello_panel = NULL;      // Hello World 显示面板
static lv_obj_t *hello_label = NULL;      // Hello World 文字标签
static lv_obj_t *status_label = NULL;     // 状态提示标签
static lv_obj_t *btn_show = NULL;         // 显示按钮
static lv_obj_t *btn_clear = NULL;        // 清除按钮

// 页面数据 - 使用静态结构体管理状态
struct helloworld_data_t {
    bool is_showing;           // 是否正在显示
    int click_count;           // 显示按钮点击次数
};

static struct helloworld_data_t page_data = {
    .is_showing = false,
    .click_count = 0
};

///////////////////// FUNCTIONS ////////////////////

// 显示按钮点击事件
static void btn_show_event_handler(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_CLICKED) {
        printf("HelloApp show be Click\n");
        
        if (!page_data.is_showing) {
            // 如果还没有显示，创建Hello World显示区域
            if (hello_panel == NULL) {
                // 创建背景面板
                hello_panel = lv_obj_create(main_page);
                lv_obj_set_size(hello_panel, 220, 100);
                lv_obj_align(hello_panel, LV_ALIGN_CENTER, 0, -40);
                lv_obj_set_style_bg_color(hello_panel, lv_color_hex(0x2196F3), 0);
                lv_obj_set_style_bg_opa(hello_panel, 255, 0);
                lv_obj_set_style_radius(hello_panel, 15, 0);
                lv_obj_set_style_border_width(hello_panel, 2, 0);
                lv_obj_set_style_border_color(hello_panel, lv_color_hex(0xFFFFFF), 0);
                lv_obj_set_style_shadow_width(hello_panel, 20, 0);
                lv_obj_set_style_shadow_color(hello_panel, lv_color_hex(0x2196F3), 0);
                
                // 创建Hello World标签
                hello_label = lv_label_create(hello_panel);
                lv_label_set_text(hello_label, "Hello World!");
                lv_obj_set_style_text_color(hello_label, lv_color_hex(0xFFFFFF), 0);
                lv_obj_set_style_text_font(hello_label, &lv_font_montserrat_28, 0);
                lv_obj_center(hello_label);
            }
            
            page_data.is_showing = true;
            page_data.click_count++;
            
            // 更新状态标签
            char status_str[48];
            snprintf(status_str, sizeof(status_str), "show (Clickde %d num)", page_data.click_count);
            lv_label_set_text(status_label, status_str);
            
            printf("[HelloApp] Hello World Already displayed, total number of clicks:%d\n", page_data.click_count);
        } else {
            printf("[HelloApp] Hello World Already displayed, do not create again\n");
            lv_label_set_text(status_label, "already been displayed");
        }
    }
}

// 清除按钮点击事件
static void btn_clear_event_handler(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_CLICKED) {
        printf("[HelloApp] Clear button was clicked\n");
        
        if (page_data.is_showing && hello_panel != NULL) {
            // 删除Hello World面板
            lv_obj_del(hello_panel);
            hello_panel = NULL;
            hello_label = NULL;
            page_data.is_showing = false;
            
            // 更新状态标签
            lv_label_set_text(status_label, "Cleared");
            
            printf("[HelloApp] Hello World Cleared\n");
        } else {
            printf("[HelloApp] There is currently nothing to clear\n");
            lv_label_set_text(status_label, "No content to clear");
        }
    }
}

// 手势处理 
static void gesture_event_handler(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_GESTURE) {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        if(dir == LV_DIR_LEFT || dir == LV_DIR_RIGHT) {  // 左右滑动都返回
            printf("[HelloApp] Slide detected, returning...\n");
            lv_lib_pm_OpenPrePage(&page_manager);  // 使用页面管理器返回
        }
    }
}
///////////////////// SCREEN INIT ////////////////////

void ui_HelloWorldApp_init(void)
{
    printf("[HelloApp] init page...\n");
    
    // 1. 创建主页面（注意：使用NULL表示这是一个独立页面）
    main_page = lv_obj_create(NULL);
    lv_obj_remove_flag(main_page, LV_OBJ_FLAG_SCROLLABLE);
    
    // 2. 设置背景色
    lv_obj_set_style_bg_color(main_page, lv_color_hex(0xF5F5F5), 0);
    
    // 3. 创建标题栏（模仿项目风格）
    lv_obj_t *title_bar = lv_obj_create(main_page);
    lv_obj_set_size(title_bar, lv_pct(100), 50);
    lv_obj_set_style_bg_color(title_bar, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_radius(title_bar, 0, 0);                           // 设置是否是圆角
    lv_obj_set_style_border_width(title_bar, 0, 0);                     // 设置边框宽度
    lv_obj_align(title_bar, LV_ALIGN_TOP_MID, 0, 0);        
    
    // 标题文字
    lv_obj_t *title_label = lv_label_create(title_bar);
    lv_label_set_text(title_label, "Hello World Demo");  // 用英文标题
    lv_obj_set_style_text_color(title_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_18, 0);  // 使用标准字体
    lv_obj_center(title_label);
    
    // 4. 创建状态标签
    status_label = lv_label_create(main_page);
    lv_label_set_text(status_label, "Click button to start");
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(status_label, lv_color_hex(0x666666), 0);
    lv_obj_align(status_label, LV_ALIGN_BOTTOM_MID, 0, -20);
    
    // 5. 创建显示按钮
    btn_show = lv_btn_create(main_page);
    lv_obj_set_size(btn_show, 140, 50);
    lv_obj_align(btn_show, LV_ALIGN_CENTER, -80, 50);
    lv_obj_set_style_bg_color(btn_show, lv_color_hex(0x4CAF50), 0);  // 绿色
    lv_obj_add_event_cb(btn_show, btn_show_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *show_label = lv_label_create(btn_show);
    lv_label_set_text(show_label, "SHOW");
    lv_obj_center(show_label);
    
    // 6. 创建清除按钮
    btn_clear = lv_btn_create(main_page);
    lv_obj_set_size(btn_clear, 140, 50);
    lv_obj_align(btn_clear, LV_ALIGN_CENTER, 80, 50);
    lv_obj_set_style_bg_color(btn_clear, lv_color_hex(0xF44336), 0);  // 红色
    lv_obj_add_event_cb(btn_clear, btn_clear_event_handler, LV_EVENT_CLICKED, NULL);
    
    lv_obj_t *clear_label = lv_label_create(btn_clear);
    lv_label_set_text(clear_label, "CLEAR");
    lv_obj_center(clear_label);
    
    // 7. 添加手势支持（让页面管理器可以处理返回手势）
    
    lv_obj_add_event_cb(main_page, gesture_event_handler, LV_EVENT_GESTURE, NULL);
    
    // 8. 初始化数据
    hello_panel = NULL;
    hello_label = NULL;
    page_data.is_showing = false;
    page_data.click_count = 0;
    
    // 9. 加载页面（页面管理器会处理动画）
    lv_scr_load(main_page);
    
    printf("[HelloApp] Initialization complete\n");
}

///////////////////// SCREEN DEINIT ////////////////////

void ui_HelloWorldApp_deinit(void)
{
    printf("[HelloApp] Clearing the page...\n");
    
    // 清理资源（页面管理器会在离开页面时调用这个函数）
    if (hello_panel != NULL) {
        lv_obj_del(hello_panel);
        hello_panel = NULL;
    }
    
    // 重置所有指针
    hello_label = NULL;
    status_label = NULL;
    btn_show = NULL;
    btn_clear = NULL;
    main_page = NULL;
    
    // 重置数据
    page_data.is_showing = false;
    page_data.click_count = 0;
    
    printf("[HelloApp] Cleaning completed\n");
}