#ifndef UI_SYSMONITORPAGE_H
#define UI_SYSMONITORPAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "../../../lvgl/lvgl.h"  // 从当前文件向上三级到项目根目录
#include "../../ui.h"

// 页面初始化函数 - 页面管理器会调用这个函数进入页面
void ui_SysMonitorApp_init(void);

// 页面清理函数 - 页面管理器会调用这个函数离开页面
void ui_SysMonitorApp_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_HELLOWORLDAPP_H */