# LittlePie · BearPi-HM Nano 上的 LVGL 移植

第七版在 OpenHarmony 轻量系统上运行 LVGL 8.3.11，驱动 Hi3861 上的 128 × 64 单色 OLED。GUI 任务集中处理 LVGL 调用，两个按键任务通过消息队列投递事件。独立的压测队列用于观察生产节奏和任务优先级对延迟、吞吐量的影响。

## 运行

1. 使用已配置课程工具链的 Ubuntu 环境，工程位于 `~/bearpi-os-course/bearpi-hm_nano`。先备份自行修改过的同名 sample 目录。构建脚本会复制示例到课程工程，退出时恢复原 sample/BUILD.gn 选择。
2. 在仓库根目录运行 `bash seven-local.sh`。脚本内嵌本次验收的源码快照，适合复现原版。修改代码后请将 [studio7_oled](studio7_oled) 复制到课程工程的 `applications/BearPi/BearPi-HM_Nano/sample/`，在 sample/BUILD.gn 中选用 `studio7_oled:studio_display`，在工程根目录运行 `python build.py BearPi-HM_Nano`。
3. 使用 HiBurn 烧录导出的 allinone.bin。串口配置为 115200 8N1。OLED 使用 I²C0，GPIO9 接 SCL，GPIO10 接 SDA。GPIO11 留给 F1，请断开 DHT11。
4. F2 短按切换、长按约一秒松开进入或返回。菜单短按 F1 进入草帽小猪彩蛋，F1 跳跃，F2 喂食。

## 实板结果

每项测试含四轮，每轮每种策略刷新 12 帧。下表为每帧耗时中位数，单位为 ms。

| 场景 | 全屏 | 单段 | 分段 | 自适应 |
|---|---:|---:|---:|---:|
| 进度条 | 122.14 | 8.83 | 8.84 | 8.84 |
| 双点 | 117.85 | 15.19 | 4.48 | 4.41 |
| 波形 | 129.86 | 57.26 | 42.39 | 39.93 |

共计 576 帧有效数据。另一次实验因写屏错误中止，驱动重试恢复，该批次未参与统计。

队列容量为 8。将每轮 12 条消息拆成三批后，本轮发送失败率从 33.72% 降至 0%，每秒接收量从 190.82 增至 280.76 条。分批档持续 18.45 秒，切档时仍有 4 条未计入接收量。各档实际发送速率不同，完整对照仅做了一轮。

- [接线、菜单与主机测试步骤](第七版操作与验证.md)
- [实板验收与异常记录](BearPiOut/seven-tfVxp8jQ/第七版实板验收.md)
- [串口日志、CSV 与离线图表](BearPiOut/seven-tfVxp8jQ) · 在本地打开实板数据.html，或在仓库根目录执行 `python work/board7.py` 重新生成。
- [LVGL 许可](studio7_oled/lvgl/LICENCE.txt) · [字体许可](studio7_oled/OFL.txt)
