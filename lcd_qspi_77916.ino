/**
 * Detailed usage of the example can be found in the [README.md](./README.md) file
 */

#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>

using namespace esp_panel::drivers;

/* The following default configurations are for the board 'Espressif: Custom, ST77922' */
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/**
 * Currently, the library supports the following QSPI LCDs:
 *      - AXS15231B
 *      - GC9B71
 *      - SH8601
 *      - SPD2010
 *      - ST77916, ST77922
 */
#define EXAMPLE_LCD_NAME                ST77916
#define EXAMPLE_LCD_WIDTH               (360)
#define EXAMPLE_LCD_HEIGHT              (360)
#define EXAMPLE_LCD_COLOR_BITS          (16)
#define EXAMPLE_LCD_QSPI_FREQ_HZ        (40 * 1000 * 1000)
#define EXAMPLE_LCD_USE_EXTERNAL_CMD    (0)
#if EXAMPLE_LCD_USE_EXTERNAL_CMD
/**
 * @brief LCD vendor initialization commands
 *
 * Vendor specific initialization can be different between manufacturers, should consult the LCD supplier for
 * initialization sequence code. Please uncomment and change the following macro definitions. Otherwise, the LCD driver
 * will use the default initialization sequence code.
 *
 * The initialization sequence can be specified in two formats:
 * 1. Raw format:
 *    {command, (uint8_t []){data0, data1, ...}, data_size, delay_ms}
 * 2. Helper macros:
 *    - ESP_PANEL_LCD_CMD_WITH_8BIT_PARAM(delay_ms, command, {data0, data1, ...})
 *    - ESP_PANEL_LCD_CMD_WITH_NONE_PARAM(delay_ms, command)
 */
const esp_panel_lcd_vendor_init_cmd_t lcd_init_cmd[] = {
    // ESP_PANEL_LCD_CMD_WITH_8BIT_PARAM(0, 0xFF, {0x77, 0x01, 0x00, 0x00, 0x10}),
    // ESP_PANEL_LCD_CMD_WITH_8BIT_PARAM(0, 0xC0, {0x3B, 0x00}),
    // ESP_PANEL_LCD_CMD_WITH_8BIT_PARAM(0, 0xC1, {0x0D, 0x02}),
    // ESP_PANEL_LCD_CMD_WITH_NONE_PARAM(120, 0x29),
};
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your board spec ////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXAMPLE_LCD_QSPI_IO_CS          (14)
#define EXAMPLE_LCD_QSPI_IO_SCK         (10)
#define EXAMPLE_LCD_QSPI_IO_DATA0       (11)
#define EXAMPLE_LCD_QSPI_IO_DATA1       (12)
#define EXAMPLE_LCD_QSPI_IO_DATA2       (-1)
#define EXAMPLE_LCD_QSPI_IO_DATA3       (-1)
#define EXAMPLE_LCD_RST_IO              (13)     // Set to -1 if not used
#define EXAMPLE_LCD_BL_IO               (-1)    // Set to -1 if not used
#define EXAMPLE_LCD_BL_ON_LEVEL         (1)
#define EXAMPLE_LCD_BL_OFF_LEVEL        (!EXAMPLE_LCD_BL_ON_LEVEL)

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////// Please update the following configuration according to your test ///////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXAMPLE_LCD_ENABLE_CREATE_WITH_CONFIG   (0)
#define EXAMPLE_LCD_ENABLE_DRAW_FINISH_CALLBACK (1)

// LVGL 相关定义
#define LVGL_BUFFER_SIZE (EXAMPLE_LCD_WIDTH * EXAMPLE_LCD_HEIGHT / 3)
static lv_display_t *display;
static lv_color_t *buf1;
static lv_color_t *buf2;

#define _EXAMPLE_LCD_CLASS(name, ...)   LCD_##name(__VA_ARGS__)
#define EXAMPLE_LCD_CLASS(name, ...)    _EXAMPLE_LCD_CLASS(name, ##__VA_ARGS__)

static LCD *create_lcd_without_config(void)
{
    BusQSPI *bus = new BusQSPI(
        EXAMPLE_LCD_QSPI_IO_CS, EXAMPLE_LCD_QSPI_IO_SCK,
        EXAMPLE_LCD_QSPI_IO_DATA0, EXAMPLE_LCD_QSPI_IO_DATA1, EXAMPLE_LCD_QSPI_IO_DATA2, EXAMPLE_LCD_QSPI_IO_DATA3
    );

    /**
     * Take `ST77922` as an example, the following is the actual code after macro expansion:
     *      LCD_ST77922(bus, 532, 300, 16, 3);
     */
    return new EXAMPLE_LCD_CLASS(
        EXAMPLE_LCD_NAME, bus, EXAMPLE_LCD_WIDTH, EXAMPLE_LCD_HEIGHT, EXAMPLE_LCD_COLOR_BITS, EXAMPLE_LCD_RST_IO
    );
}

static LCD *create_lcd_with_config(void)
{
    BusQSPI::Config bus_config = {
        .host = BusQSPI::HostPartialConfig{
            .sclk_io_num = EXAMPLE_LCD_QSPI_IO_SCK,
            .data0_io_num = EXAMPLE_LCD_QSPI_IO_DATA0,
            .data1_io_num = EXAMPLE_LCD_QSPI_IO_DATA1,
            .data2_io_num = EXAMPLE_LCD_QSPI_IO_DATA2,
            .data3_io_num = EXAMPLE_LCD_QSPI_IO_DATA3,
        },
        .control_panel = BusQSPI::ControlPanelPartialConfig{
            .cs_gpio_num = EXAMPLE_LCD_QSPI_IO_CS,
            .pclk_hz = EXAMPLE_LCD_QSPI_FREQ_HZ,
        },
    };
    LCD::Config lcd_config = {
        .device = LCD::DevicePartialConfig{
            .reset_gpio_num = EXAMPLE_LCD_RST_IO,
            .bits_per_pixel = EXAMPLE_LCD_COLOR_BITS,
        },
        .vendor = LCD::VendorPartialConfig{
            .hor_res = EXAMPLE_LCD_WIDTH,
            .ver_res = EXAMPLE_LCD_HEIGHT,
#if EXAMPLE_LCD_USE_EXTERNAL_CMD
            .init_cmds = lcd_init_cmd,
            .init_cmds_size = sizeof(lcd_init_cmd) / sizeof(lcd_init_cmd[0]),
#endif
        },
    };

    /**
     * Take `ST77922` as an example, the following is the actual code after macro expansion:
     *      LCD_ST77922(bus_config, lcd_config);
     */
    return new EXAMPLE_LCD_CLASS(EXAMPLE_LCD_NAME, bus_config, lcd_config);
}

#if EXAMPLE_LCD_ENABLE_DRAW_FINISH_CALLBACK
IRAM_ATTR bool onLCD_DrawFinishCallback(void *user_data)
{
    esp_rom_printf("LCD draw finish callback\n");

    return false;
}
#endif

// LVGL 显示驱动函数
void lvgl_flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    auto lcd = (LCD *)lv_display_get_user_data(disp);
    int x = area->x1;
    int y = area->y1;
    int w = area->x2 - area->x1 + 1;
    int h = area->y2 - area->y1 + 1;
    
    // 获取 y 坐标对齐要求
    auto y_align = lcd->getBasicAttributes().basic_bus_spec.y_coord_align;
    
    // 对齐高度
    int h_aligned = (h + y_align - 1) & ~(y_align - 1);
    
    // 如果需要对齐且不会超出屏幕，则使用对齐后的高度
    if (h_aligned != h && y + h_aligned <= EXAMPLE_LCD_HEIGHT) {
        h = h_aligned;
    }
    
    lcd->drawBitmap(x, y, w, h, (const uint8_t *)px_map, -1);
    lv_display_flush_ready(disp);
}

// 初始化 LVGL
void lvgl_init(LCD *lcd)
{
    lv_init();
    
    size_t buf_size = LVGL_BUFFER_SIZE * sizeof(lv_color_t);
    buf1 = (lv_color_t *)heap_caps_aligned_alloc(8, buf_size, MALLOC_CAP_SPIRAM);
    buf2 = (lv_color_t *)heap_caps_aligned_alloc(8, buf_size, MALLOC_CAP_SPIRAM);
    
    display = lv_display_create(EXAMPLE_LCD_WIDTH, EXAMPLE_LCD_HEIGHT);
    lv_display_set_flush_cb(display, lvgl_flush_cb);
    lv_display_set_buffers(display, buf1, buf2, buf_size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_user_data(display, lcd);
}

// 创建简单的 UI
void create_ui()
{
    lv_obj_t *label = lv_label_create(lv_screen_active());
    lv_label_set_text(label, "Hello World");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_32, 0);
    lv_obj_center(label);
    
    lv_obj_t *btn = lv_button_create(lv_screen_active());
    lv_obj_set_size(btn, 120, 60);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 70);
    
    lv_obj_t *btn_label = lv_label_create(btn);
    lv_label_set_text(btn_label, "OK");
    lv_obj_set_style_text_font(btn_label, &lv_font_montserrat_24, 0);
    lv_obj_center(btn_label);
}

void setup()
{
    Serial.begin(115200);

#if EXAMPLE_LCD_BL_IO >= 0
    Serial.println("Initializing backlight and turn it off");
    BacklightPWM_LEDC *backlight = new BacklightPWM_LEDC(EXAMPLE_LCD_BL_IO, EXAMPLE_LCD_BL_ON_LEVEL);
    backlight->begin();
    backlight->off();
#endif

#if EXAMPLE_LCD_ENABLE_CREATE_WITH_CONFIG
    Serial.println("Initializing \"QSPI\" LCD with config");
    auto lcd = create_lcd_with_config();
#else
    Serial.println("Initializing \"QSPI\" LCD without config");
    auto lcd = create_lcd_without_config();
#endif

    /* Configure bus and lcd before startup */
    auto bus = static_cast<BusQSPI *>(lcd->getBus());
    bus->configQSPI_FreqHz(EXAMPLE_LCD_QSPI_FREQ_HZ);
#if EXAMPLE_LCD_USE_EXTERNAL_CMD && !EXAMPLE_LCD_ENABLE_CREATE_WITH_CONFIG
    // Configure external LCD initialization commands
    lcd->configVendorCommands(lcd_init_cmd, sizeof(lcd_init_cmd)/sizeof(lcd_init_cmd[0]));
#endif
#if EXAMPLE_LCD_ENABLE_DRAW_FINISH_CALLBACK
    // Attach a callback function which will be called when every bitmap drawing is completed
    lcd->attachDrawBitmapFinishCallback(onLCD_DrawFinishCallback);
#endif

    /* Startup the LCD and operate it */
    assert(lcd->begin());
    lcd->displayOn();
    lcd->colorBarTest();
    delay(2000);

    // 初始化 LVGL
    Serial.println("Initializing LVGL");
    lvgl_init(lcd);
    // Initialize LVGL tick
    lv_tick_set_cb([]() -> uint32_t { return millis(); });
    
    // 创建 UI
    Serial.println("Creating UI");
    create_ui();

#if EXAMPLE_LCD_BL_IO >= 0
    Serial.println("Turn on the backlight");
    backlight->on();
#endif
}

void loop()
{
    lv_timer_handler(); // 处理 LVGL 任务
    delay(5);
}
