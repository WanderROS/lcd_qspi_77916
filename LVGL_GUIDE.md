# LVGL 9.3 集成指南

## 概述

本项目已成功集成 LVGL 9.3 图形库，可以在 1.85 英寸 360x360 彩屏上显示丰富的用户界面。

## 文件说明

- `lcd_qspi_77916.ino` - 主程序，包含基本的 LVGL 集成
- `lvgl_demo.ino` - 演示程序，展示更多 LVGL 功能
- `lv_conf.h` - LVGL 配置文件
- `esp_panel_drivers_conf.h` - 显示面板驱动配置
- `esp_utils_conf.h` - 工具库配置

## 安装步骤

### 1. 安装必要的库

在 Arduino IDE 中安装以下库：

```
1. ESP32_Display_Panel (已有)
2. LVGL (版本 9.3.0)
```

安装方法：
- 打开 Arduino IDE
- 工具 -> 管理库
- 搜索 "lvgl"
- 安装 "lvgl by kisvegabor" 版本 9.3.0

### 2. 配置 Arduino IDE

- 选择开发板：ESP32 系列
- 设置 USB CDC On Boot：Enabled (如果使用 USB 端口)
- 分区方案：选择有足够 Flash 空间的方案
- PSRAM：如果可用，建议启用

### 3. 编译和上传

1. 打开 `lcd_qspi_77916.ino` 或 `lvgl_demo.ino`
2. 检查引脚配置是否与您的硬件匹配
3. 编译并上传到 ESP32

## 硬件连接

```
ESP32 引脚 -> LCD 引脚
CS   (14)  -> CS
SCK  (10)  -> SCK
D0   (11)  -> SDA
D1   (12)  -> 未使用 (设为 -1)
RST  (13)  -> RST
```

## 功能特性

### 已实现功能

- ✅ LVGL 9.3 基础集成
- ✅ 硬件加速显示驱动
- ✅ DMA 内存管理
- ✅ 基本 UI 组件（标签、按钮）
- ✅ 事件处理系统
- ✅ 部分刷新模式

### 可扩展功能

- 🔄 触摸屏支持（需要硬件）
- 🔄 动画效果
- 🔄 自定义主题
- 🔄 图片显示
- 🔄 图表和仪表盘
- 🔄 多页面导航

## 性能优化

### 内存配置

```c
#define LV_MEM_SIZE (128 * 1024U)  // LVGL 内存池
#define LVGL_BUFFER_SIZE (EXAMPLE_LCD_WIDTH * EXAMPLE_LCD_HEIGHT / 10)  // 显示缓冲区
```

### 刷新率配置

```c
#define LV_DEF_REFR_PERIOD  16  // 16ms = ~60FPS
```

## 故障排除

### 常见问题

1. **编译错误：找不到 lvgl.h**
   - 确保已安装 LVGL 9.3.0 库
   - 检查库版本是否正确

2. **显示异常或花屏**
   - 检查引脚连接
   - 确认 LCD 型号配置正确
   - 检查 SPI 频率设置

3. **内存不足**
   - 减少 `LV_MEM_SIZE` 或 `LVGL_BUFFER_SIZE`
   - 启用 PSRAM（如果可用）

4. **响应缓慢**
   - 调整 `LV_DEF_REFR_PERIOD`
   - 优化 UI 复杂度

### 调试技巧

1. 启用 LVGL 日志：
```c
#define LV_LOG_PRINTF 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_INFO
```

2. 监控内存使用：
```c
Serial.printf("Free heap: %d bytes\\n", ESP.getFreeHeap());
```

## 示例代码

### 创建简单按钮

```c
lv_obj_t *btn = lv_button_create(lv_screen_active());
lv_obj_set_size(btn, 100, 50);
lv_obj_center(btn);

lv_obj_t *label = lv_label_create(btn);
lv_label_set_text(label, "Click me");
lv_obj_center(label);
```

### 添加事件处理

```c
void btn_event_cb(lv_event_t *e) {
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
        Serial.println("Button clicked!");
    }
}

lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_CLICKED, NULL);
```

## 进阶开发

### 自定义样式

```c
static lv_style_t style_btn;
lv_style_init(&style_btn);
lv_style_set_bg_color(&style_btn, lv_color_hex(0x2196F3));
lv_style_set_border_width(&style_btn, 2);
lv_obj_add_style(btn, &style_btn, 0);
```

### 动画效果

```c
lv_anim_t a;
lv_anim_init(&a);
lv_anim_set_var(&a, obj);
lv_anim_set_values(&a, 0, 100);
lv_anim_set_time(&a, 1000);
lv_anim_set_exec_cb(&a, (lv_anim_exec_xcb_t)lv_obj_set_x);
lv_anim_start(&a);
```

## 参考资源

- [LVGL 官方文档](https://docs.lvgl.io/)
- [ESP32_Display_Panel 文档](https://github.com/esp-arduino-libs/ESP32_Display_Panel)
- [LVGL 示例代码](https://github.com/lvgl/lvgl/tree/master/examples)

## 技术支持

如遇问题，请检查：
1. 硬件连接是否正确
2. 库版本是否匹配
3. 配置文件是否正确
4. 串口输出的错误信息