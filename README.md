# 别想了

面向 ESP-Mosaico 的离线中文触屏决策小装置。轻触“吃什么 / 今天干嘛 /
和朋友做什么 / 宅家做什么”，让横向抽卡动画替你完成小决定。

全部文案、活动、菜系与菜品均内置于固件；没有网络、账号、定位、广告或
用户资料。单击实体 AI 键可随时返回首页。

## 结构

```text
main/decision_data.c       所有可编辑的活动、菜系、菜品静态表
main/decision_ui.c         GSP 状态机、抽卡定时器与页面流转
main/decision_feedback.c   扬声器“叮”声与震动反馈（设备端）
main/decision_device_input.c  AI 按键返回首页
ui/scenes/                 启动、首页、抽卡、结果四个 GSP 场景
ui/charset.txt             动态中文文本与 emoji 的字体字符集
```

GSP 固定复用 11 张候选卡和轻量色彩图形；点击“开始抽取”时先确定最终结果，再以约 1.8 秒的
高速滑动与渐慢落定动画准确停在金色选中线。落定阶段配有逐渐放缓的轻柔滴答声，目标卡片仅在
停止时显示金色。动画期间不会动态创建卡片或分配业务内存。

## 编译

此项目要求 ESP-IDF `>= 6.2` 并使用 `esp32s31` target。依赖由
`idf_component.yml` 固定到 ESP-GSP 1.4.0 和 ESP-Mosaico 官方 BSP。

```sh
. /path/to/esp-idf/export.sh
idf.py build
```

首次构建会下载受管组件。构建成功后，主要产物为：

```text
build/biexiangliao.bin
build/ui_apps.bin
```

离线中文字体子集与 GSP 场景被打包到标准的 `ui_apps` 分区；首次安装及任何
UI 场景变更都必须执行系统更新。

## PC 预览

在工作区根目录执行（先完成一次 `idf.py build`）：

```sh
python3 submodule/esp-mosaico-utils/mosaico-tools/tools/gsp-sim/run.py projects/biexiangliao/ui/scenes/01_home.json --interactive
```

此预览会加载与设备相同的 `decision_ui.c` 后端，触摸首页卡片即可验证抽卡与
结果流程。设备专属的扬声器、震动马达和 AI 按键在 PC 上为安全的空实现。

## 安装到 ESP-Mosaico

请从工作区根目录运行，常规设备操作始终经 ESP-Iris：

```sh
# 新设备或 Recovery 状态未知时，仅需先执行一次
python mosaico.py recover

# 首装，或本项目 UI/分区资源变化时
python mosaico.py iris system-update --project projects/biexiangliao

# 仅修改 C 代码、且设备分区及 ui_apps 已匹配时
python mosaico.py iris app-update --project projects/biexiangliao
```

可用 `python mosaico.py iris list` 获取当前设备；运行时需要观察屏幕或操作记录时，
使用 Gateway Web workbench，并确认它与 CLI 显示相同的 Device ID、Boot ID 和记录。
安装后请实际验证：首页触摸、两层“吃什么”选择、抽卡震动和提示音、AI 键返回。
