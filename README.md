# LittlePie · 第八版增强版 V8.1

面向 BearPi-HM Nano 的 OpenHarmony 轻量系统 LVGL 8.3.11 移植。沿用 studio8_oled 工程路径，串口版本标记为 STUDIO81。第八版的[原始实验记录](results/studio8/第八版实板记录.md)只作对照。

[V8.1 实板验收与复核数据](results/studio81/README.md)

## 上板与操作

1. 使用已安装课程工具链的 Ubuntu，确认存在 ~/bearpi-os-course/env.sh 和 bearpi-hm_nano 工程。示例选择应为 lvgl_oled、studio6_oled、studio6pig_oled、studio7_oled 或 studio8_oled。先保存本地对同名示例的修改。
2. 仓库根目录执行 `bash build8.sh`。脚本复制当前源码，备份已有同名示例，退出时恢复 sample/BUILD.gn 选择。没有共享文件夹时，在本机运行 `python work/pack8.py`，仅复制生成的 eight81-local.sh 到 Ubuntu 主目录，执行 `bash ~/eight81-local.sh`。
3. 看到 STUDIO81 EXPORT OK 后，使用打印路径中的 Hi3861_wifiiot_app_allinone.bin 烧录。串口 115200 8N1。OLED 的 SCL 接 GPIO9，SDA 接 GPIO10，GPIO11 留给 F1，断开 DHT11。
4. F2 短按选择、长按约一秒松开进入或返回。菜单短按 F1 进入小猪彩蛋，F1 跳跃、F2 喂食、长按退出。
5. HiBurn 显示两次 Execution Successful 后断开连接。在 Windows 仓库根目录运行 `./work/capture81.ps1 -Port COM3`。出现 Listening 后短按 RESET。确认 STUDIO81、keypad ready 和 BUS hz=400000 packet=32 rc=0。
6. 菜单选中 9/12，长按 F1 约 1 秒后松开。自动完成三轮刷新、九档压测、一次软件故障注入和 30 分钟循环显示。预计共 37～40 分钟。期间按任一键会取消。脚本在收到结束标记后释放串口，默认最长 55 分钟。若掉线，保留原日志并重新采集。
7. 运行 `python -X utf8 work/results81.py 日志路径`。脚本检查最后一次实验。请保留原始记录，拒绝汇总时核对提示，不拼接不同实验的数据。

## 实验设计

- **显示**　I²C 以 100 kHz 初始化，再请求 400 kHz。高速探测失败或连续写入失败触发恢复时回到 100 kHz；参数为驱动配置值。单包数据上限由 16 提到 32 字节，分段代价同步为 5 + L + 2 × ceil(L / 32)。编译时可定义 STUDIO_RATE=100000U 和 STUDIO_PACKET=16U 复现兼容配置。
- **对照**　每轮测试进度、双点和波形三种场景，逐一轮换全屏、单段、分段、自适应顺序，共 144 条计时记录，1728 帧。每轮取同一策略四次每帧耗时的中位数。三轮自适应双点目标各不超过 4.4 ms，波形各不超过 35 ms。
- **流控**　前七档保留原策略。第八档 B-F 和第九档 B-A 每 200 ms 暂停前 30 ms 的压测队列消费，按键和 GUI 仍工作。两者分别使用固定分批和自适应等待。记录 blocked（跳过消费的次数）和 holds（生产者额外等待 10 ms 的次数），同时比较吞吐量、失败率与延迟。两种自适应档每轮失败率目标均低于 1%，暂停档应实际触发等待并改善失败率。
- **内存**　LVGL 默认池从 16 降到 12 KiB。GUI 栈由 10 降到 6 KiB，两个按键和生产任务的栈各由 3 降到 2 KiB。合计配置减少 11 KiB，整机净节省以链接和运行时数据为准。
- **持续运行**　注入一次软件写屏故障后进入长测。每分钟依次显示波形、任务、队列、轨迹、小猪、波形。第 0～30 分钟采样内存池、碎片、帧计数与四个任务栈峰值。验收脚本保留至少 20% 栈余量，要求最低空闲 1024 B，末次空闲量相对第 1 分钟下降不超过 256 B。这是本次项目采用的筛查阈值，短期稳定不能排除所有内存泄漏。

## 主机复现

安装 Python 3.8+ 和 GCC，在仓库根目录运行 `python -X utf8 work/check8.py`。覆盖两种内存配置、队列阻塞和超时、I²C 分包及回退、画面、穷举划分、日志完整性和虚拟时间循环。模拟耗时不能作实板成绩。

[LVGL 许可](studio8_oled/lvgl/LICENCE.txt) · [字体许可](studio8_oled/OFL.txt)
