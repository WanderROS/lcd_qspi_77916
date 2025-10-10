/**
 * Detailed usage of the example can be found in the [README.md](./README.md) file
 */

#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>
#include <LittleFS.h>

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
#define EXAMPLE_LCD_QSPI_FREQ_HZ        (30 * 1000 * 1000)
#define EXAMPLE_LCD_USE_EXTERNAL_CMD    (0)
#if EXAMPLE_LCD_USE_EXTERNAL_CMD
const esp_panel_lcd_vendor_init_cmd_t lcd_init_cmd[] = {
    // 暂时保持空白，使用默认初始化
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

// Touch definitions
#define TOUCH_SDA_PIN    8
#define TOUCH_SCL_PIN    18
#define TOUCH_INT_PIN    3
#define TOUCH_RST_PIN    17
#define ILI2117A_I2C_ADDRESS  0x26

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////// Please update the following configuration according to your test ///////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define EXAMPLE_LCD_ENABLE_CREATE_WITH_CONFIG   (0)
#define EXAMPLE_LCD_ENABLE_DRAW_FINISH_CALLBACK (0)

// LVGL 相关定义
#define LVGL_BUFFER_SIZE (EXAMPLE_LCD_WIDTH * 60)
static lv_display_t *display;
static lv_color_t *buf1;
static lv_color_t *buf2;
static std::shared_ptr<Touch> touch = nullptr;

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
    
    int x1 = area->x1;
    int y1 = area->y1;
    int x2 = area->x2;
    int y2 = area->y2;
    
    int width = x2 - x1 + 1;
    int height = y2 - y1 + 1;
    
    if (width > 0 && height > 0) {
        // 转换32位XRGB8888到RGB565
        uint32_t *src = (uint32_t *)px_map;
        uint16_t *dst = (uint16_t *)heap_caps_malloc(width * height * 2, MALLOC_CAP_SPIRAM);
        
        for (int i = 0; i < width * height; i++) {
            uint32_t color = src[i];
            uint8_t r = (color >> 16) & 0xFF;
            uint8_t g = (color >> 8) & 0xFF;
            uint8_t b = color & 0xFF;
            uint16_t rgb565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
            dst[i] = (rgb565 >> 8) | (rgb565 << 8); // 交换字节序
        }
        
        lcd->drawBitmap(x1, y1, width, height, (uint8_t *)dst);
        heap_caps_free(dst);
    }
    
    lv_display_flush_ready(disp);
}

// LVGL 触摸输入回调
void lvgl_touch_read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    static lv_indev_data_t last_data = {.state = LV_INDEV_STATE_RELEASED};
    
    if (!touch) {
        data->state = LV_INDEV_STATE_RELEASED;
        return;
    }
    
    if (touch->readRawData(-1, -1, 50)) {
        std::vector<TouchPoint> points;
        touch->getPoints(points);
        
        if (!points.empty()) {
            last_data.point.x = points[0].x;
            last_data.point.y = points[0].y;
            last_data.state = LV_INDEV_STATE_PRESSED;
        } else {
            last_data.state = LV_INDEV_STATE_RELEASED;
        }
    }
    
    *data = last_data;
}

// 初始化 LVGL
void lvgl_init(LCD *lcd)
{
    lv_init();
    
    size_t buf_size = LVGL_BUFFER_SIZE * sizeof(lv_color_t);
    buf1 = (lv_color_t *)heap_caps_aligned_alloc(64, buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    buf2 = (lv_color_t *)heap_caps_aligned_alloc(64, buf_size, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    
    display = lv_display_create(EXAMPLE_LCD_WIDTH, EXAMPLE_LCD_HEIGHT);
    lv_display_set_flush_cb(display, lvgl_flush_cb);
    lv_display_set_buffers(display, buf1, buf2, buf_size, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_user_data(display, lcd);
    
    // 创建触摸输入设备
    lv_indev_t *indev = lv_indev_create();
           // 长按的时间配置
    lv_indev_set_long_press_time(indev, 2000);
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, lvgl_touch_read_cb);
}

// 颜色数组
static const lv_color_t colors[] = {
    // lv_color_hex(0xFF0000), // 红色
    // lv_color_hex(0x00FF00), // 绿色
    // lv_color_hex(0x0000FF), // 蓝色
    // lv_color_hex(0xFFFF00), // 黄色
    // lv_color_hex(0xFF00FF), // 紫色
    // lv_color_hex(0x00FFFF), // 青色
    lv_color_hex(0xFFFFFF), // 白色
};
static uint8_t color_index = 0;

// 定时器回调函数
void color_timer_cb(lv_timer_t *timer)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, colors[color_index], 0);
    color_index = (color_index + 1) % (sizeof(colors) / sizeof(colors[0]));
}

bool long_pressed = false;

// 按钮点击回调
void button_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *btn = (lv_obj_t *)lv_event_get_target(e);
    
    if (code == LV_EVENT_PRESSED) {
        Serial.println("Button pressed");
    } else if (code == LV_EVENT_RELEASED) {
        Serial.println("Button released");
    } else if (code == LV_EVENT_CLICKED) {
        Serial.println("Button clicked");
    }
}

/*按钮事件处理*/
void btn_event_cb(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) {
        if(!long_pressed) {
            Serial.println("Button clicked!");
        }
        long_pressed = false;
    } else if(code == LV_EVENT_LONG_PRESSED) {
        long_pressed = true;
        Serial.println("Button long pressed!");
    }
}

// 读取 LittleFS 文件内容
String readFileContent(const char* path) {
    if (!LittleFS.exists(path)) {
        return "File not found";
    }
    
    File file = LittleFS.open(path, "r");
    if (!file) {
        return "Failed to open file";
    }
    
    String content = file.readString();
    file.close();
    return content;
}

// 加载 PNG 图片
lv_obj_t* loadPngImage(const char* path, lv_obj_t* parent) {
    lv_obj_t* img = lv_image_create(parent);
    lv_image_set_src(img, path);
    return img;
}

// 创建简单的 UI
void create_ui()
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, colors[0], 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    
    // 加载并显示 PNG 图片
    lv_obj_t *img = loadPngImage("S:/image.png", screen);
    if (img) {
        lv_obj_align(img, LV_ALIGN_CENTER, 0, -80);
    }
    
    // 读取文件内容并创建标签显示
    String fileContent = readFileContent("/hello.txt");
    lv_obj_t *file_label = lv_label_create(screen);
    lv_label_set_text(file_label, fileContent.c_str());
    lv_obj_set_style_text_font(file_label, &lv_font_montserrat_32, 0);
    lv_obj_align(file_label, LV_ALIGN_CENTER, 0, 100);
    
    lv_obj_t *btn = lv_button_create(screen);
    lv_obj_set_size(btn, 120, 50);
    lv_obj_align(btn, LV_ALIGN_CENTER, 0, 20);
    lv_obj_add_event_cb(btn, button_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(btn, btn_event_cb, LV_EVENT_LONG_PRESSED, NULL);
    
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, "Touch Me");
    lv_obj_center(label);
}

void Psram_Inquiry() {
  Serial.println("   Biggest /     Free /    Total");
  Serial.printf("\t  SRAM : [%8d / %8d / %8d]\n",
          heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
          heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
          heap_caps_get_total_size(MALLOC_CAP_INTERNAL));
  Serial.printf("\t PSRAM : [%8d / %8d / %8d]\n",
          heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM),
          heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
          heap_caps_get_total_size(MALLOC_CAP_SPIRAM));
}

void setup()
{
    Serial.begin(115200);
    delay(100);
    
    // 初始化 LittleFS
    if (!LittleFS.begin(true)) {
        Serial.println("LittleFS Mount Failed");
    } else {
        Serial.println("LittleFS Mount Successful");
        
        // 如果文件不存在，创建测试文件
        if (!LittleFS.exists("/hello.txt")) {
            File file = LittleFS.open("/hello.txt", "w");
            if (file) {
                file.println("hello world");
                file.close();
                Serial.println("Created hello.txt file");
            }
        }
        
        Serial.println("LVGL will use built-in Arduino ESP LittleFS driver");
    }
    
    Psram_Inquiry();

    // 初始化触摸
    Serial.println("Initializing touch");
    BusI2C::Config bus_config = {
        .host = BusI2C::HostPartialConfig{
            .sda_io_num = TOUCH_SDA_PIN,
            .scl_io_num = TOUCH_SCL_PIN,
            .clk_speed = 400000,
        },
        .control_panel = ESP_PANEL_TOUCH_I2C_CONTROL_PANEL_CONFIG_WITH_ADDR(ILI2117A, ILI2117A_I2C_ADDRESS),
    };
    Touch::Config touch_config = {
        .device = Touch::DevicePartialConfig{
            .x_max = EXAMPLE_LCD_WIDTH,
            .y_max = EXAMPLE_LCD_HEIGHT,
            .rst_gpio_num = TOUCH_RST_PIN,
            .int_gpio_num = TOUCH_INT_PIN,
            .levels_reset = 0,
        },
    };
    touch = TouchFactory::create("ILI2117A", bus_config, touch_config);
    if (!touch) {
        Serial.println("Failed to create touch device");
    } else if (!touch->init()) {
        Serial.println("Failed to init touch device");
        touch = nullptr;
    } else if (!touch->begin()) {
        Serial.println("Failed to begin touch device");
        touch = nullptr;
    } else {
        Serial.println("Touch initialized successfully");
    }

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
