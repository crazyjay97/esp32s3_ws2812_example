# ESP32-S3 WS2812 Matrix — Web 控制版

PlatformIO 工程, ESP32-S3 N32R16V + 16x16 WS2812 点阵, FastLED 驱动, 自建 Wi-Fi 热点后在网页上控制灯效、滚动文字、emoji 特效、自定义像素画。

## 硬件

- 板子: ESP32-S3 N32R16V
- 点阵: 16 x 16 WS2812 (GRB, serpentine 布线)
- 数据脚: GPIO40
- 电源: 外接 5V, 建议 >= 1.5A
- GND: ESP32-S3 GND 必须与灯板电源 GND 共地

## 构建

```sh
pio run
```

## 烧录

```sh
pio run -t upload
```

## 上传网页资源 (首次 + 每次改 data/)

```sh
pio run -t uploadfs
```

> 注意: 中文显示需要 `data/hzk16.bin` (HZK16 GB2312 16x16 点阵字库, ~256KB) 和 `data/gb2312_utf8.bin` (UTF-8 -> GB2312 索引)。
> 1. `data/gb2312_utf8.bin` 已可由脚本生成: `python3 scripts/build_font_table.py`
> 2. HZK16 字库需自行准备, 将文件放到 `data/hzk16.bin`
> 3. 再 `pio run -t uploadfs`

## 使用

1. 上电后, ESP32 会自建 Wi-Fi 热点 `ws2812-matrix` (无密码)
2. 手机或电脑连上该热点
3. 浏览器打开 `http://192.168.4.1`
4. 四个 Tab:
   - **Effects**: 内置炫酷动画 (rainbow / comet / ripple / confetti / auto)
   - **Text**: 中英文滚动字幕 (颜色 / 速度可调)
   - **Emoji**: 16 个内置 emoji + 动画 (爱心跳动 / 火焰闪烁 / 彩虹 / 星光 / 闪电…)
   - **Paint**: 在 16x16 网格上点击或拖动绘制像素画, 选择显示方式 (常亮 / 呼吸 / 彩虹色相 / 闪烁)
5. 所有设置自动存 NVS, 断电重启后恢复

## 串口调试

```sh
pio device monitor
```
