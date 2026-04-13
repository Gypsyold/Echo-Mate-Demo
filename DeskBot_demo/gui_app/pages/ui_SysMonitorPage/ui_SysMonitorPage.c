#include "ui_SysMonitorPage.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/sysinfo.h>

///////////////////// VARIABLES ////////////////////

extern lv_lib_pm_t page_manager;

// 页面组件
static lv_obj_t *main_page = NULL;
static lv_obj_t *info_panel = NULL;        // 信息显示面板（作为容器）
static lv_obj_t *info_label = NULL;        // 信息文本标签（可滚动）
static lv_obj_t *uptime_label = NULL;      // 运行时间标签
static lv_timer_t *update_timer = NULL;    // 定时器

// 5个模式切换按钮
static lv_obj_t *btn_cpu = NULL;
static lv_obj_t *btn_mem = NULL;
static lv_obj_t *btn_load = NULL;
static lv_obj_t *btn_disk = NULL;
static lv_obj_t *btn_net = NULL;

// 当前显示模式
enum display_mode_t {
    MODE_CPU = 0,
    MODE_MEM,
    MODE_LOAD,
    MODE_DISK,
    MODE_NET,
    MODE_COUNT
};

static enum display_mode_t current_mode = MODE_CPU;

///////////////////// HELPER FUNCTIONS ////////////////////

// 读取文件第一行
static char* read_file_line(const char* path, char* buf, int size) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        snprintf(buf, size, "N/A");
        return buf;
    }
    
    if (fgets(buf, size, fp) == NULL) {
        snprintf(buf, size, "read error");
    }
    fclose(fp);
    
    char *p = strchr(buf, '\n');
    if (p) *p = '\0';
    return buf;
}

// 获取CPU使用率
static int get_cpu_usage(void) {
    static long long prev_idle = 0, prev_total = 0;
    long long idle, total;
    char buf[256];
    long long user, nice, system, idle_ticks, iowait, irq, softirq;
    
    FILE *fp = fopen("/proc/stat", "r");
    if (!fp) return -1;
    
    fgets(buf, sizeof(buf), fp);
    fclose(fp);
    
    sscanf(buf, "cpu  %lld %lld %lld %lld %lld %lld %lld",
           &user, &nice, &system, &idle_ticks, &iowait, &irq, &softirq);
    
    idle = idle_ticks + iowait;
    total = user + nice + system + idle + irq + softirq;
    
    if (prev_total == 0) {
        prev_idle = idle;
        prev_total = total;
        return 0;
    }
    
    long long diff_idle = idle - prev_idle;
    long long diff_total = total - prev_total;
    
    prev_idle = idle;
    prev_total = total;
    
    if (diff_total == 0) return 0;
    return (int)((diff_total - diff_idle) * 100 / diff_total);
}

// 获取CPU温度
static int get_cpu_temp(void) {
    char buf[32];
    FILE *fp = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (!fp) return -1;
    
    if (fgets(buf, sizeof(buf), fp) == NULL) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    
    return atoi(buf) / 1000;
}

// 获取CPU频率
static int get_cpu_freq(void) {
    char buf[32];
    FILE *fp = fopen("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_cur_freq", "r");
    if (!fp) return -1;
    
    if (fgets(buf, sizeof(buf), fp) == NULL) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    
    return atoi(buf) / 1000;
}

// 获取CPU型号
static void get_cpu_model(char *buf, int size) {
    FILE *fp = fopen("/proc/cpuinfo", "r");
    if (!fp) {
        snprintf(buf, size, "Unknown");
        return;
    }
    
    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "model name", 10) == 0) {
            char *p = strchr(line, ':');
            if (p) {
                p += 2;
                char *nl = strchr(p, '\n');
                if (nl) *nl = '\0';
                strncpy(buf, p, size - 1);
                buf[size - 1] = '\0';
            }
            break;
        }
    }
    fclose(fp);
}

// 获取运行时间字符串
static void get_uptime_str(char *buf, int size) {
    struct sysinfo info;
    if (sysinfo(&info) != 0) {
        snprintf(buf, size, "Uptime: N/A");
        return;
    }
    
    long uptime = info.uptime;
    int days = uptime / 86400;
    int hours = (uptime % 86400) / 3600;
    int minutes = (uptime % 3600) / 60;
    
    snprintf(buf, size, "Uptime: %dd %dh %dm", days, hours, minutes);
}

///////////////////// MODE INFORMATION FUNCTIONS ////////////////////

static void get_cpu_info(char *buf, int size) {
    char cpu_model[64] = "Unknown";
    get_cpu_model(cpu_model, sizeof(cpu_model));
    
    int cpu_usage = get_cpu_usage();
    if (cpu_usage < 0) cpu_usage = 0;
    
    int cpu_temp = get_cpu_temp();
    int cpu_freq = get_cpu_freq();
    
    if (cpu_temp > 0 && cpu_freq > 0) {
        snprintf(buf, size,
            "CPU Information\n"
            "----------------\n"
            "Model: %s\n"
            "Usage: %d%%\n"
            "Freq:  %d MHz\n"
            "Temp:  %d C\n"
            "\n\n"
            "The end\n"
            "----------------\n",
            cpu_model, cpu_usage, cpu_freq, cpu_temp);
            
            printf("%s\n",buf);
        

    } else {
        snprintf(buf, size,
            "CPU Information\n"
            "----------------\n"
            "Model: %s\n"
            "Usage: %d%%\n"
            "Freq:  N/A\n"
            "Temp:  N/A\n"
            "\n\n"
            "The end\n"
            "----------------\n",        
            cpu_model, cpu_usage);

        printf("%s\n",buf);      
    }
}

static void get_mem_info(char *buf, int size) {
    unsigned long mem_total = 0, mem_free = 0, mem_avail = 0;
    unsigned long mem_buffers = 0, mem_cached = 0;
    
    FILE *fp = fopen("/proc/meminfo", "r");
    if (!fp) {
        snprintf(buf, size, "Cannot open /proc/meminfo");
        return;
    }
    
    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "MemTotal:", 9) == 0) {
            sscanf(line, "MemTotal: %lu kB", &mem_total);
        }
        else if (strncmp(line, "MemFree:", 8) == 0) {
            sscanf(line, "MemFree: %lu kB", &mem_free);
        }
        else if (strncmp(line, "MemAvailable:", 13) == 0) {
            sscanf(line, "MemAvailable: %lu kB", &mem_avail);
        }
        else if (strncmp(line, "Buffers:", 8) == 0) {
            sscanf(line, "Buffers: %lu kB", &mem_buffers);
        }
        else if (strncmp(line, "Cached:", 7) == 0) {
            sscanf(line, "Cached: %lu kB", &mem_cached);
        }
    }
    fclose(fp);
    
    // 如果 MemAvailable 不存在，用 MemFree + Buffers + Cached 估算
    if (mem_avail == 0) {
        mem_avail = mem_free + mem_buffers + mem_cached;
    }
    
    // 安全检查
    if (mem_total == 0) {
        snprintf(buf, size, "Memory Information\n-------------------\nFailed to read MemTotal");
        return;
    }
    
    unsigned long mem_used = mem_total - mem_avail;
    int mem_used_percent = (int)(mem_used * 100 / mem_total);
    
    snprintf(buf, size,
        "Memory Information\n"
        "-------------------\n"
        "Total:    %lu MB\n"
        "Available: %lu MB\n"
        "Used:     %lu MB (%d%%)\n"
        "\n"
        "Free:     %lu MB\n"
        "Buffers:  %lu MB\n"
        "Cached:   %lu MB"
        "\n\n"
        "The end\n"
        "----------------\n", 
        mem_total / 1024, 
        mem_avail / 1024,
        mem_used / 1024, 
        mem_used_percent,
        mem_free / 1024,
        mem_buffers / 1024,
        mem_cached / 1024);
        
        printf("%s\n",buf);


}
static void get_load_info(char *buf, int size) {
    char load_str[64];
    read_file_line("/proc/loadavg", load_str, sizeof(load_str));
    
    float load1, load5, load15;
    int running, total, last_pid;
    sscanf(load_str, "%f %f %f %d/%d %d", 
           &load1, &load5, &load15, &running, &total, &last_pid);
    
    struct sysinfo info;
    int procs = 0;
    if (sysinfo(&info) == 0) {
        procs = info.procs;
    }
    
    snprintf(buf, size,
        "System Load\n"
        "-------------\n"
        "1 min:   %.2f\n"
        "5 min:   %.2f\n"
        "15 min:  %.2f\n"
        "Processes: %d\n"
        "Running: %d\n"
        "Last PID: %d\n"
        "\n\n"
        "The end\n"
        "----------------\n", 
        load1, load5, load15, procs, running, last_pid);
    
    printf("%s\n",buf);
}

static void get_disk_info(char *buf, int size) {
    unsigned long rd_sectors = 0, wr_sectors = 0;
    
    FILE *fp = fopen("/proc/diskstats", "r");
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            if (strstr(line, "mmcblk0") || strstr(line, "sda") || strstr(line, "mmcblk1")) {
                // 格式: 主设备号 次设备号 名称 读完成 读合并 读扇区 读耗时 ...
                unsigned long rd_ios, rd_merges, rd_sectors_tmp, rd_ticks;
                unsigned long wr_ios, wr_merges, wr_sectors_tmp, wr_ticks;
                sscanf(line, "%*d %*d %*s %lu %lu %lu %lu %lu %lu %lu %lu",
                       &rd_ios, &rd_merges, &rd_sectors_tmp, &rd_ticks,
                       &wr_ios, &wr_merges, &wr_sectors_tmp, &wr_ticks);
                
                // 这里需要计算速率，简化起见先显示总扇区数
                rd_sectors = rd_sectors_tmp;
                wr_sectors = wr_sectors_tmp;
                break;
            }
        }
        fclose(fp);
    }
    
    unsigned long blocks_total = 0, blocks_used = 0;
    fp = popen("df / | tail -1 | awk '{print $2,$3}'", "r");
    if (fp) {
        fscanf(fp, "%lu %lu", &blocks_total, &blocks_used);
        pclose(fp);
    }
    
    int root_used_percent = 0;
    if (blocks_total > 0) {
        root_used_percent = (int)(blocks_used * 100 / blocks_total);
    }
    
    unsigned long blocks_userdata_total = 0, blocks_userdata_used = 0;
    fp = popen("df /userdata | tail -1 | awk '{print $2,$3}' 2>/dev/null || echo 0 0", "r");
    if (fp) {
        fscanf(fp, "%lu %lu", &blocks_userdata_total, &blocks_userdata_used);
        pclose(fp);
    }
    
    int userdata_used_percent = 0;
    if (blocks_userdata_total > 0) {
        userdata_used_percent = (int)(blocks_userdata_used * 100 / blocks_userdata_total);
    }
    
    snprintf(buf, size,
        "Disk I/O & Storage\n"
        "--------------------\n"
        "Read:  %lu KB/s\n"
        "Write: %lu KB/s\n"
        "\n"
        "/:  %d%% used\n"
        "/userdata: %d%% used\n"
        "\n\n"
        "The end\n"
        "----------------\n", 
        rd_sectors / 2, wr_sectors / 2,
        root_used_percent, userdata_used_percent);

    printf("%s\n",buf);


}

static void get_net_info(char *buf, int size) {
    unsigned long rx_bytes = 0, tx_bytes = 0;
    char iface[16] = "N/A";
    FILE *fp = fopen("/proc/net/dev", "r");
    if (fp) {
        char line[256];
        fgets(line, sizeof(line), fp);
        fgets(line, sizeof(line), fp);
        
        while (fgets(line, sizeof(line), fp)) {
            if (!strstr(line, "lo:")) {
                sscanf(line, "%[^:]: %lu %*u %*u %*u %*u %*u %*u %*u %lu",
                       iface, &rx_bytes, &tx_bytes);
                break;
            }
        }
        fclose(fp);
    }
    
    char ip_addr[32] = "N/A";
    fp = popen("ip -4 addr show | grep inet | grep -v 127.0.0.1 | head -1 | awk '{print $2}' | cut -d/ -f1", "r");
    if (fp) {
        fgets(ip_addr, sizeof(ip_addr), fp);
        char *nl = strchr(ip_addr, '\n');
        if (nl) *nl = '\0';
        pclose(fp);
    }
    
    snprintf(buf, size,
        "Network\n"
        "--------\n"
        "Iface: %s\n"
        "RX:    %lu KB/s\n"
        "TX:    %lu KB/s\n"
        "IP:    %s\n"
        "\n"
        "Packets RX: %lu\n"
        "Packets TX: %lu\n"
        "\n\n"
        "The end\n"
        "----------------\n", 
        iface, rx_bytes / 1024, tx_bytes / 1024, ip_addr,
        0UL, 0UL);

    printf("%s\n",buf);
}

// 更新运行时间
static void update_uptime_display(void) {
    if (!uptime_label) return;
    char uptime_str[64];
    get_uptime_str(uptime_str, sizeof(uptime_str));
    lv_label_set_text(uptime_label, uptime_str);
}

// 更新信息显示
static void update_info_display(void) {
    if (!info_label) return;
    
    char info[1024];
    
    // 1. 先根据模式获取信息
    switch(current_mode) {
        case MODE_CPU:
            get_cpu_info(info, sizeof(info));
            break;
        case MODE_MEM:
            get_mem_info(info, sizeof(info));
            break;
        case MODE_LOAD:
            get_load_info(info, sizeof(info));
            break;
        case MODE_DISK:
            get_disk_info(info, sizeof(info));
            break;
        case MODE_NET:
            get_net_info(info, sizeof(info));
            break;
        default:
            snprintf(info, sizeof(info), "Unknown mode");
            break;
    }  // ? switch 在这里结束
    
    // 2. 设置文本
    lv_label_set_text(info_label, info);
    
    // 3. 强制更新布局（必须在设置文本之后！）
    lv_obj_update_layout(info_label);
    lv_obj_update_layout(info_panel);
    
    // 4. 获取高度并调试
    lv_coord_t label_h = lv_obj_get_height(info_label);
    lv_coord_t panel_h = lv_obj_get_height(info_panel);
    printf("[SysMonitor] Mode %d: label_h=%d, panel_h=%d, %s\n", 
           current_mode, label_h, panel_h,
           label_h > panel_h ? "SCROLLS" : "NO SCROLL");
    
    // 5. 重置滚动位置
    lv_obj_scroll_to_y(info_panel, 0, LV_ANIM_OFF);
}

// 高亮当前按钮
static void highlight_button(int active_mode) {
    lv_obj_set_style_bg_color(btn_cpu, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_bg_color(btn_mem, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_bg_color(btn_load, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_bg_color(btn_disk, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_bg_color(btn_net, lv_color_hex(0x2196F3), 0);
    
    lv_color_t highlight = lv_color_hex(0xFF9800);
    switch(active_mode) {
        case MODE_CPU: lv_obj_set_style_bg_color(btn_cpu, highlight, 0); break;
        case MODE_MEM: lv_obj_set_style_bg_color(btn_mem, highlight, 0); break;
        case MODE_LOAD: lv_obj_set_style_bg_color(btn_load, highlight, 0); break;
        case MODE_DISK: lv_obj_set_style_bg_color(btn_disk, highlight, 0); break;
        case MODE_NET: lv_obj_set_style_bg_color(btn_net, highlight, 0); break;
    }
}

///////////////////// EVENT HANDLERS ////////////////////

static void btn_mode_cb(lv_event_t * e) {
    int mode = (int)(intptr_t)lv_event_get_user_data(e);
    if (mode < 0 || mode >= MODE_COUNT) return;
    
    current_mode = (enum display_mode_t)mode;
    update_info_display();
    highlight_button(mode);
}

static void gesture_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    
    if(code == LV_EVENT_GESTURE) {
        lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
        if(dir == LV_DIR_LEFT || dir == LV_DIR_RIGHT) {
            printf("[SysMonitor] Swipe detected, returning...\n");
            lv_lib_pm_OpenPrePage(&page_manager);
        }
    }
}

static void timer_cb(lv_timer_t *timer) {
    if (uptime_label) {
        update_uptime_display();
    }
}

///////////////////// UI CREATION ////////////////////

void ui_SysMonitorApp_init(void)
{
    printf("[SysMonitor] Initializing page...\n");
    
    // 1. 主页面
    main_page = lv_obj_create(NULL);
    lv_obj_remove_flag(main_page, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(main_page, lv_color_hex(0xF5F5F5), 0);
    
    // 2. 标题栏（更矮）
    lv_obj_t *title_bar = lv_obj_create(main_page);
    lv_obj_set_size(title_bar, lv_pct(100), 40);
    lv_obj_set_style_bg_color(title_bar, lv_color_hex(0x2196F3), 0);
    lv_obj_set_style_radius(title_bar, 0, 0);
    lv_obj_set_style_border_width(title_bar, 0, 0);
    lv_obj_align(title_bar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_clear_flag(title_bar, LV_OBJ_FLAG_SCROLLABLE);
    
    lv_obj_t *title_label = lv_label_create(title_bar);
    lv_label_set_text(title_label, "SYSTEM MONITOR");
    lv_obj_set_style_text_color(title_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_16, 0);
    lv_obj_align(title_label, LV_ALIGN_LEFT_MID, 10, 0);
    
    // 运行时间（标题栏右侧）
    uptime_label = lv_label_create(title_bar);
    lv_obj_set_style_text_color(uptime_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(uptime_label, &lv_font_montserrat_12, 0);
    lv_obj_align(uptime_label, LV_ALIGN_RIGHT_MID, -10, 0);
    update_uptime_display();
    
    // 3. 信息面板（占据中间大部分空间，可滑动）
    info_panel = lv_obj_create(main_page);
    lv_obj_set_size(info_panel, lv_pct(95), 160);  // 高度固定，内部滚动
    lv_obj_align(info_panel, LV_ALIGN_TOP_MID, 0, 45);  // 留出标题栏空间
    lv_obj_set_style_bg_color(info_panel, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_radius(info_panel, 10, 0);
    lv_obj_add_flag(info_panel, LV_OBJ_FLAG_SCROLLABLE);
    // 关键修复：关闭弹性滚动（回弹效果）
    lv_obj_clear_flag(info_panel, LV_OBJ_FLAG_SCROLL_ELASTIC);

    // 可选：只允许垂直滚动
    lv_obj_set_scroll_dir(info_panel, LV_DIR_VER);

    // 可选：显示滚动条
    lv_obj_set_scrollbar_mode(info_panel, LV_SCROLLBAR_MODE_ON);

    lv_obj_set_style_border_width(info_panel, 1, 0);
    lv_obj_set_style_border_color(info_panel, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_pad_all(info_panel, 10, 0);
    
    
    // 信息标签（可滚动）
    info_label = lv_label_create(info_panel);
    lv_obj_set_width(info_label, lv_pct(100));
    lv_obj_set_style_text_font(info_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(info_label, lv_color_hex(0x333333), 0);
    lv_label_set_long_mode(info_label, LV_LABEL_LONG_WRAP);  // 自动换行
    lv_obj_set_height(info_label, LV_SIZE_CONTENT);         // 不固定高度，让内容决定
    lv_obj_set_style_pad_all(info_label, 5, 0);
    
    // 4. 按钮容器（底部固定）
    lv_obj_t *btn_container = lv_obj_create(main_page);
    lv_obj_set_size(btn_container, lv_pct(100), 50);
    lv_obj_align(btn_container, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(btn_container, lv_color_hex(0xF0F0F0), 0);
    lv_obj_set_style_border_width(btn_container, 0, 0);
    lv_obj_set_style_pad_all(btn_container, 5, 0);
    lv_obj_clear_flag(btn_container, LV_OBJ_FLAG_SCROLLABLE);
    
    // 5. 按钮（更小，确保5个能放下）
    int btn_width = 50;   // 缩小按钮
    int btn_height = 30;
    int spacing = 3;
    int total_width = btn_width * 5 + spacing * 4;
    // int start_x = (lv_obj_get_width(btn_container) - total_width) / 2;
    lv_coord_t screen_width = lv_obj_get_width(lv_scr_act());
    if (screen_width < 100) screen_width = 480;  // 如果获取失败，假设480p

    int start_x = (screen_width - total_width) / 2;

    // 调试输出
    printf("Screen width: %d, Start_x: %d\n", screen_width, start_x);
    
    // CPU
    btn_cpu = lv_btn_create(btn_container);
    lv_obj_set_size(btn_cpu, btn_width, btn_height);
    lv_obj_set_pos(btn_cpu, start_x, 7);
    lv_obj_set_style_bg_color(btn_cpu, lv_color_hex(0x2196F3), 0);
    lv_obj_add_event_cb(btn_cpu, btn_mode_cb, LV_EVENT_CLICKED, (void*)MODE_CPU);
    lv_obj_t *cpu_label = lv_label_create(btn_cpu);
    lv_label_set_text(cpu_label, "CPU");
    lv_obj_set_style_text_color(cpu_label, lv_color_white(), 0);
    lv_obj_center(cpu_label);
    
    // MEM
    btn_mem = lv_btn_create(btn_container);
    lv_obj_set_size(btn_mem, btn_width, btn_height);
    lv_obj_set_pos(btn_mem, start_x + btn_width + spacing, 7);
    lv_obj_set_style_bg_color(btn_mem, lv_color_hex(0x2196F3), 0);
    lv_obj_add_event_cb(btn_mem, btn_mode_cb, LV_EVENT_CLICKED, (void*)MODE_MEM);
    lv_obj_t *mem_label = lv_label_create(btn_mem);
    lv_label_set_text(mem_label, "MEM");
    lv_obj_set_style_text_color(mem_label, lv_color_white(), 0);
    lv_obj_center(mem_label);
    
    // LOAD
    btn_load = lv_btn_create(btn_container);
    lv_obj_set_size(btn_load, btn_width, btn_height);
    lv_obj_set_pos(btn_load, start_x + (btn_width + spacing) * 2, 7);
    lv_obj_set_style_bg_color(btn_load, lv_color_hex(0x2196F3), 0);
    lv_obj_add_event_cb(btn_load, btn_mode_cb, LV_EVENT_CLICKED, (void*)MODE_LOAD);
    lv_obj_t *load_label = lv_label_create(btn_load);
    lv_label_set_text(load_label, "LOAD");
    lv_obj_set_style_text_color(load_label, lv_color_white(), 0);
    lv_obj_center(load_label);
    
    // DISK
    btn_disk = lv_btn_create(btn_container);
    lv_obj_set_size(btn_disk, btn_width, btn_height);
    lv_obj_set_pos(btn_disk, start_x + (btn_width + spacing) * 3, 7);
    lv_obj_set_style_bg_color(btn_disk, lv_color_hex(0x2196F3), 0);
    lv_obj_add_event_cb(btn_disk, btn_mode_cb, LV_EVENT_CLICKED, (void*)MODE_DISK);
    lv_obj_t *disk_label = lv_label_create(btn_disk);
    lv_label_set_text(disk_label, "DISK");
    lv_obj_set_style_text_color(disk_label, lv_color_white(), 0);
    lv_obj_center(disk_label);
    
    // NET
    btn_net = lv_btn_create(btn_container);
    lv_obj_set_size(btn_net, btn_width, btn_height);
    lv_obj_set_pos(btn_net, start_x + (btn_width + spacing) * 4, 7);
    lv_obj_set_style_bg_color(btn_net, lv_color_hex(0x2196F3), 0);
    lv_obj_add_event_cb(btn_net, btn_mode_cb, LV_EVENT_CLICKED, (void*)MODE_NET);
    lv_obj_t *net_label = lv_label_create(btn_net);
    lv_label_set_text(net_label, "NET");
    lv_obj_set_style_text_color(net_label, lv_color_white(), 0);
    lv_obj_center(net_label);
    
    // 6. 手势
    lv_obj_add_event_cb(main_page, gesture_event_handler, LV_EVENT_GESTURE, NULL);
    
    // 7. 默认显示
    current_mode = MODE_CPU;
    update_info_display();
    highlight_button(MODE_CPU);
    
    // 8. 定时器
    update_timer = lv_timer_create(timer_cb, 1000, NULL);
    
    // 9. 加载页面
    lv_scr_load(main_page);
    
    printf("[SysMonitor] Initialization complete\n");
}

///////////////////// SCREEN DEINIT ////////////////////

void ui_SysMonitorApp_deinit(void)
{
    printf("[SysMonitor] Cleaning up page...\n");
    
    if (update_timer) {
        lv_timer_del(update_timer);
        update_timer = NULL;
    }
    
    info_panel = NULL;
    info_label = NULL;
    uptime_label = NULL;
    btn_cpu = btn_mem = btn_load = btn_disk = btn_net = NULL;
    main_page = NULL;
    
    current_mode = MODE_CPU;
    
    printf("[SysMonitor] Cleanup complete\n");
}