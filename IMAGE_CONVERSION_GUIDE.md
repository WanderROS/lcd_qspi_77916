# LVGL 图片转换指南

## 使用在线转换工具

1. 访问 https://lvgl.io/tools/imageconverter
2. 上传你的 PNG 文件（如 youtube.png）
3. 设置参数：
   - Color format: RGB565
   - Output format: C array
   - Name: youtube_img
4. 点击 Convert
5. 下载生成的 .c 文件

## 使用本地工具

### 安装 lv_img_conv
```bash
npm install -g lv_img_conv
```

### 转换命令
```bash
lv_img_conv youtube.png -f -c RGB565 -t c_array > youtube_img.c
```

## 集成步骤

### 1. 替换图片数据
将转换工具生成的数据替换 `youtube_img_data.inc` 中的内容

### 2. 更新图片描述符
在 `images.c` 中更新图片尺寸和数据大小：
```c
const lv_img_dsc_t youtube_img = {
    .header.magic = LV_IMG_HEADER_MAGIC,
    .header.cf = LV_COLOR_FORMAT_RGB565,
    .header.flags = 0,
    .header.w = 实际宽度,
    .header.h = 实际高度,
    .header.stride = 宽度 * 2,  // RGB565 = 2字节/像素
    .data_size = sizeof(youtube_img_data),
    .data = youtube_img_data,
};
```

### 3. 添加新图片
1. 在 `images.h` 中声明：`LV_IMG_DECLARE(new_img);`
2. 在 `images.c` 中定义数据和描述符
3. 在代码中使用：`lv_image_set_src(img, &new_img);`

## 优势

- 无需文件系统
- 更快的加载速度
- 减少运行时内存使用
- 编译时包含，无需外部文件

## 注意事项

- 增加固件大小
- 大图片会占用大量 Flash 空间
- 建议压缩图片或使用较小尺寸