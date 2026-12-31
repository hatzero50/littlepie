# LittlePie V9 · 星光桌面

BearPi-HM Nano，OpenHarmony，LVGL 8.3.11，128×64 单色 OLED。桌面软件渲染使用 LVGL 的分块绘图回调，图形资源按每像素 1 位存储，80 个背景或动画帧占 80 KiB 常量空间，合成工作区为 1 KiB。12 KiB LVGL 堆之外还需要系统栈和静态存储。保留 studio8_oled 路径兼容已有工程。

## 编译与检查

Ubuntu 在仓库根执行 `bash build8.sh`，或在 Windows 执行 `python work/pack8.py`，把 nine-local.sh 复制到 Ubuntu 主目录后执行 `bash ~/nine-local.sh`。编译脚本会更新同名示例并在临时目录备份旧示例，先保存本地改动。找到 STUDIO9 EXPORT OK 对应的 allinone.bin。串口 115200 8N1，确认启动行 BearPi STUDIO9。实验协议保留 STUDIO81 前缀，避免破坏已有解析器。GPIO9/10 接 SCL/SDA，GPIO11/12 接 F1/F2，断开 DHT11。

## 双键操作

开机动画约 1.2 秒。桌面及选择页短按 F2 向后，短按 F1 向前，长按 F2 约一秒松开进入，长按 F1 返回。

| 应用 | 用法 |
|---|---|
| 星光画廊 | 四组预先生成的 12 帧循环，F2 下一幅，F1 暂停或继续。 |
| 随身工具 · 时钟 | 上电从零计时，横线表示未校时。长按 F2 依次进入调时、调分、确认，短按 F2 增、F1 减。无联网或掉电保存。 |
| 秒表 | F1 开始或暂停，F2 运行中计次，暂停时清零。离开页面继续计时，100 分钟回绕。 |
| 计算器 | 双键短按选择，长按 F2 输入。C 清空，< 退格。按输入顺序计算，保留两位小数并向零截断，除零或结果溢出显示 E，再确认清空。 |
| 草帽小猪 | F1 跳跃，F2 喂苹果，长按退出。 |
| 控件工坊 | F2 切换焦点，F1 操作 LVGL 原生开关或每次增加 5 的滑杆，超过 100 回绕。控件仅作交互展示。 |
| 系统实验 | 直接运行双点刷新对比、查看 GUI/F2/F1 活动、切换队列压力档、查看内存使用率和空闲字节。压测页显示接收数 + 失败数、失败占两者之和的比例、平均 / 最大延迟。正式实验以串口 attempted 和 failed 为准。 |
| 系统实验第 5、6 项 | 第 5 项进入原版菜单，原版菜单长按 F1 返回桌面（第 9 项例外，先切换选项）。第 6 项长按 F2 直接开始完整验收，任何按键将取消。 |
| 桌面设置 | F2 选项，F1 修改对比度、桌面切换动效或返回。设置不持久化。 |

## 验证

主机运行 `python -X utf8 work/check8.py`，需要 GCC。测试覆盖桌面导航、计时、计算、控件、实验入口和旧版回归。已包含 scenes.h，固件编译无需生成资源。需要修改美术时，可在 Windows 仓库根目录使用 Pillow 运行 work/art9.py，依赖系统中文字体及 Consolas。

V9 已在 BearPi-HM Nano 上烧录启动，现场确认星光桌面显示正常。串口记录显示 I²C 初始化成功（400 kHz，32 字节分包），按键驱动就绪，LVGL 首帧错误数为 0。完整自动验收结果待补，尚未确认长时间运行稳定性。

本次实板固件 `Hi3861_wifiiot_app_allinone.bin` 的 SHA-256 为 `ad8e2d5d0cc08ccdb541cc19195456adb23339ff5fb7892169cbe98e68e786e0`。

实板采集沿用 `work/capture81.ps1` 和 `work/results81.py`。以下保留历史基线，旧版本命令和数据仅适用于对应分支。

---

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
