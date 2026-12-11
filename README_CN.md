# 别想了

[English](README.md)

这是 ESP-Mosaico 上的离线触摸决策玩具。点「吃什么」「做什么」「和朋友」或「待在家里」，横滑抽卡给出一个小决定。文案、活动、菜系和菜品都在固件里。没有网络、账号、定位、广告或用户资料。机身上的 AI 键回到首页。

许可证是 Apache-2.0，见 [LICENSE](LICENSE)。

## 硬件

ESP-Mosaico，芯片目标 `esp32s31`。ESP-IDF `>= 6.2`。

## 目录

```text
main/                          只负责按顺序启动
components/app_decision/       决策流程、文案、语言和图片切换
components/app_feedback/       扬声器提示
components/app_input/          AI 键和 Boot 键
components/app_board/          显示、触摸、界面资源包和屏幕镜像
components/app_decision/host/  电脑预览后端
components/app_decision/test/  文案和语言的电脑测试
ui/                            场景、图片和字体
docs/build.md                  编译和安装步骤
third_party/                   锁定版本的 utils 和 BSP 子模块
```

## 依赖

工具和 BSP 都是本仓库的子模块。

- `third_party/esp-mosaico-utils`：https://github.com/esp-mosaico/esp-mosaico-utils.git ，提交 `f58f4f9e5363f908b17a8e1ea8fdf4dd77561ef1`
- `third_party/esp-mosaico-bsp`：https://github.com/esp-mosaico/esp-mosaico-bsp.git ，提交 `b17251faaa9ef904c8d8ad010759c63ff1f73ad0`

`main/idf_component.yml` 将 ESP-GSP 固定为 `==1.4.0`，LVGL 固定为 `==9.5.0`，子模块里的 `esp-mosaico-bsp` 和 `esp_iris` 固定为 `==0.2.0`。

```sh
git submodule update --init
```

## 配置

默认配置是 `sdkconfig.defaults` 和 `sdkconfig.application.defaults`。芯片目标写在下面的编译命令里，不沿用终端里已经存在的 `IDF_TARGET`。

`ESP_IRIS_PYTHON` 必须指向为本仓库准备的解释器。需要 Python 3.8 或更高版本。在仓库根目录执行：

Windows：

```bat
python -m venv .venv
.venv\Scripts\python -m pip install -r third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\requirements.lock
set ESP_IRIS_PYTHON=%CD%\.venv\Scripts\python.exe
```

POSIX：

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r third_party/esp-mosaico-utils/ESP-Iris/components/esp_iris/tools/requirements.lock
export ESP_IRIS_PYTHON="$PWD/.venv/bin/python"
```

## 编译

导出 ESP-IDF 环境后，在仓库根目录执行：

```sh
idf.py -DIDF_TARGET=esp32s31 -DESP_IRIS_PYTHON=%ESP_IRIS_PYTHON% build system-update-bundle
```

POSIX shell 改为 `-DESP_IRIS_PYTHON="$ESP_IRIS_PYTHON"`。

可安装的包是 `build/biexiangliao-system-update.irisfw`。同样的步骤写在 [docs/build.md](docs/build.md)。

## 安装到已经运行 Vibe Mode 的设备

使用 utils 子模块里的 ESP-Iris 工具。它写入应用程序和 `ui_apps`，不替换 Vibe Mode 固件。

```bat
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py web
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py ctl devices
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py ctl system-update DEVICE_ID build\biexiangliao-system-update.irisfw --wait
```

把 `DEVICE_ID` 换成 `ctl devices` 列出的设备号。

## 电脑预览

在本仓库根目录完成一次 `idf.py build` 之后：

```sh
python3 third_party/esp-mosaico-utils/mosaico-tools/tools/gsp-sim/run.py --pc-project components/app_decision/host
```

文案和语言测试不需要设备：

```sh
cmake -S components/app_decision/test -B components/app_decision/test/build
cmake --build components/app_decision/test/build
```

在该 build 目录里运行 `decision_data_test`。

电脑预览里扬声器、振动和 AI 键不起作用。
