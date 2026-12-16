# ESP32 三天天气站 · P14

ESP32 从 [Open-Meteo Forecast API](https://open-meteo.com/en/docs) 获取所选坐标的当前天气和含今天在内的三天预报。显示的是气象模型数据，不代表开发板所在房间的实测温湿度。可用于个人非商业演示，无需申请 API 密钥。

> 经纬度与网络时间 → HTTPS 获取预报 → 校验数据 → 串口或屏幕显示

[主程序](P14_Weather/P14_Weather.ino) · [完整工程](P14_Weather/) · [PlatformIO 配置](P14_Weather/platformio.ini) · [编译方式](#编译方式)

## 工作原理

1. **按坐标查询当地天气**　`configTime()` 启动网络校时，让 ESP32 能判断服务器证书是否在有效期内。`weather::download()` 用经纬度发起 HTTPS 请求，参数 `timezone=auto` 让服务按查询地点的时区返回日期，`forecast_days=3` 指定从当地今天起的三天。
2. **先检查整份预报**　`parse()` 把当前天气和逐日数据读入临时变量 `next`。若某天最低温高于最高温，程序就放弃这次更新，避免把新旧预报拼在一起。降水概率允许缺失，程序用 `-1` 标记，屏幕显示 `--`，这样就能与明确的零概率区分开。
3. **把联网更新和屏幕翻页分开**　请求成功后，`lastSuccess` 记下获取时间。`drawWeather()` 每约 6 秒切换当前天气和预报页，两页共用同一份数据。网络正常时约 15 分钟才重新请求一次，既方便阅读，也减少重复下载。

**动手验证**　首次成功获取天气后同时观察屏幕和串口约一分钟。屏幕应多次翻页，底部距上次获取的时间应从 `0M AGO` 变为 `1M AGO`，串口不会每翻一页就打印一次新的 HTTP 状态。

## 器材和接线

使用 ESP32-WROOM-32 开发板、四针 I²C SSD1306 128×64 OLED、2.4 GHz 无线网络和 USB 供电。断电后按屏幕标识连接，不要根据接口排列猜测电源极性。

| OLED | ESP32 |
| --- | --- |
| VCC | 3V3，模块须支持 3.3 V 供电和 I²C 电平 |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

屏幕默认地址为 0x3C。若模块是 0x3D，在主程序修改 `oled.begin` 参数。没有屏幕也可通过串口查看结果。

## 设置

1. Arduino IDE 安装 Espressif 的 esp32 开发板包 3.x 或 4.0.0，选择 ESP32 Dev Module。4 MB Flash 可选 Huge APP 分区，给 HTTPS 留足程序空间。打开 `P14_Weather.ino`，同目录的三个头文件需保留。所有通信和 JSON 库均由开发板包提供。
2. 在主程序开头填写自己的 `WIFI_NAME`、`WIFI_PASS`，选择可直接上网、不需要网页登录的网络。填写后的代码和二进制包含密码，分享前请清空并重新编译。
3. 修改 `LATITUDE` 和 `LONGITUDE`，北纬、东经为正，示例为上海。坐标会通过 HTTPS 发送给 Open-Meteo，使用城市中心坐标即可。将 `PLACE` 改成最多 8 位的英文标签，它只影响屏幕文字。日期时间按 API 返回的查询地点时区显示。
4. 上传并打开 115200 波特率串口监视器。联网后先用 NTP 校时，再校验 HTTPS 服务器证书并获取数据。首次成功后约每 15 分钟刷新一次，失败后约 60 秒重试。请求期间显示可能短暂停留在上一帧。

## 怎么看和验证

- 屏幕约每 6 秒换页。第一页是地点、当地月日与天气数据时刻、气温（℃）、相对湿度 RH 和天气描述。图标作简化示意，雨雪等细分情况以文字为准。
- 第二页的 DATE、LO、HI、RAIN 分别是月日、最低温、最高温和当天最大小时降水概率。概率缺失时显示 `--`。串口还能看到各天的天气描述。
- 正常时底行显示数据来源和距上次获取成功的分钟数。临时关闭路由器后，旧数据应带有 STALE 标记。恢复网络并等候再次请求，标记应消失。首次请求尚未成功时只显示状态，不显示示例读数。
- 可用浏览器核对[上海示例请求](https://api.open-meteo.com/v1/forecast?latitude=31.2304&longitude=121.4737&current=temperature_2m,relative_humidity_2m,weather_code&daily=temperature_2m_min,temperature_2m_max,weather_code,precipitation_probability_max&timezone=auto&forecast_days=3)。核对时确认坐标和更新时刻相同，屏幕上的每日温度取整。

## 排错

| 状态 | 检查项 |
| --- | --- |
| CHECK WIFI / COORDS | Wi-Fi 名称为空，或纬度超出 ±90、经度超出 ±180 |
| WIFI CONNECTING | 检查 2.4 GHz、密码、信号强度和路由器 |
| WAIT FOR NTP | 确认 DNS、互联网和 UDP 123 可用。可修改 `configTime` 中的时间服务器 |
| NETWORK/TLS ERROR | 检查网络和时间，更新开发板包。优先使用内置根证书包，没有该包时 `Trust.h` 仅信任 ISRG Root X1。若服务更换证书链，请更新可信根，保留证书验证 |
| HTTP ERROR 或 BAD WEATHER DATA | 看串口 HTTP 状态码及网络错误，检查接口字段和服务限额。429 时先延长请求间隔 |

天气数据由 [Open-Meteo](https://open-meteo.com/) 提供，按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 署名。程序对数值取整、翻译天气代码并重新排版。公开展示请保留来源，商业用途请先查阅服务条款。

## 编译方式

下载仓库并解压，保留 [P14_Weather](P14_Weather/) 目录名和内部结构。本文中的工程目录均指这个子目录。

配套文件　[Forecast.h](P14_Weather/Forecast.h) · [Mono.h](P14_Weather/Mono.h) · [Trust.h](P14_Weather/Trust.h)

- **Arduino IDE**　在开发板管理器安装 Espressif 的 esp32 4.0.0，打开 [P14_Weather.ino](P14_Weather/P14_Weather.ino)，选择 ESP32 Dev Module、4 MB Flash 和 Huge APP 分区，点击“验证”。
- **PlatformIO**　在 VS Code 单独打开含有 [platformio.ini](P14_Weather/platformio.ini) 的工程目录并点击 Build，或在该目录执行 `pio run`。[pio/main.cpp](P14_Weather/pio/main.cpp) 引入同一份主程序。
- **串口**　选择本次识别的 USB 串口，波特率为 115200。同一时刻只允许一个程序占用串口。

个人配置只在本机填写，提交代码前请移除真实凭据。

本项目已按经典 ESP32-WROOM-32 的目标配置完成编译检查，尚未在具体底板上完整实测。烧录会替换当前应用。接线前请断电，按实物确认引脚和驱动型号，ESP32 的 GPIO 使用 3.3 V 逻辑。
