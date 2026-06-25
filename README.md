# Weather_Station

基于 STM32F103 + DHT11 + ESP01s 的温湿度远程监控系统。

## 功能

- STM32 驱动 DHT11 采集温湿度数据，OLED 本地实时显示
- ESP01s WiFi 模块通过 MQTT 协议接入 OneNET 云平台，定时上报数据
- 支持平台端远程命令下发与断线自动重连机制
- 全链路：传感器采集 → 主控处理 → 无线传输 → 云平台可视化

## 硬件

| 组件   | 型号       |
| ------ | ---------- |
| 主控   | STM32F103  |
| 传感器 | DHT11      |
| WiFi   | ESP01s     |
| 显示   | 0.96" OLED |
| 平台   | OneNET     |

## 项目结构

```
├── App/          # 应用层代码
├── Hardware/     # 驱动（DHT11、OLED、ESP8266）
├── Library/      # 标准库
├── User/         # 用户配置
├── System/       # 系统启动配置
└── project.uvprojx  # Keil 项目文件
```

## 开发环境

- IDE: Keil MDK5
- MCU: STM32F103C8T6
- 协议: MQTT
- 云平台: OneNET
