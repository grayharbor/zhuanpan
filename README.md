# Don't Think

[中文说明](README_CN.md)

An offline touch decision toy for the ESP-Mosaico board. Tap “what to eat”,
“what to do”, “with friends”, or “stay in”, and a sideways card draw makes the
small choice. All copy, activities, cuisines, and dishes are in the firmware.
There is no network, account, location, advertising, or user profile. The
physical AI key returns to the home screen.

The license is Apache-2.0. See [LICENSE](LICENSE).

## Hardware

ESP-Mosaico, chip target `esp32s31`. ESP-IDF `>= 6.2`.

## Layout

```text
main/                          startup only
components/app_decision/       decision flow, copy, language, and art
components/app_feedback/       speaker cues
components/app_input/          AI key and Boot key
components/app_board/          display, touch, UI bundle, and screen mirror
components/app_decision/host/  PC preview backend
components/app_decision/test/  host test for copy and language
ui/                            scenes, pictures, and fonts
docs/build.md                  build and install steps
third_party/                   pinned utils and BSP submodules
```

## Dependencies

Tools and the BSP are submodules of this repository.

- `third_party/esp-mosaico-utils`: https://github.com/esp-mosaico/esp-mosaico-utils.git at `f58f4f9e5363f908b17a8e1ea8fdf4dd77561ef1`
- `third_party/esp-mosaico-bsp`: https://github.com/esp-mosaico/esp-mosaico-bsp.git at `b17251faaa9ef904c8d8ad010759c63ff1f73ad0`

`main/idf_component.yml` pins ESP-GSP `==1.4.0`, LVGL `==9.5.0`, and the
submodule copies of `esp-mosaico-bsp` and `esp_iris` at `==0.2.0`.

```sh
git submodule update --init
```

## Configure

Configuration defaults are `sdkconfig.defaults` and
`sdkconfig.application.defaults`. The chip target is set on the build command
below so an existing `IDF_TARGET` in the shell is not reused.

`ESP_IRIS_PYTHON` must point at an interpreter prepared for this repository.
Python 3.8 or newer is required. From the repository root:

Windows:

```bat
python -m venv .venv
.venv\Scripts\python -m pip install -r third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\requirements.lock
set ESP_IRIS_PYTHON=%CD%\.venv\Scripts\python.exe
```

POSIX:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r third_party/esp-mosaico-utils/ESP-Iris/components/esp_iris/tools/requirements.lock
export ESP_IRIS_PYTHON="$PWD/.venv/bin/python"
```

## Build

From the repository root, after the ESP-IDF environment is exported:

```sh
idf.py -DIDF_TARGET=esp32s31 -DESP_IRIS_PYTHON=%ESP_IRIS_PYTHON% build system-update-bundle
```

On a POSIX shell, pass `-DESP_IRIS_PYTHON="$ESP_IRIS_PYTHON"`.

The installable package is `build/biexiangliao-system-update.irisfw`. The same
steps are written in [docs/build.md](docs/build.md).

## Install on a device that already runs Vibe Mode

Use the ESP-Iris tool inside the utils submodule. This writes the application
and `ui_apps`. It does not replace the Vibe Mode firmware.

```bat
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py web
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py ctl devices
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py ctl system-update DEVICE_ID build\biexiangliao-system-update.irisfw --wait
```

Replace `DEVICE_ID` with an id from `ctl devices`.

## PC preview

After one `idf.py build`, from this repository root:

```sh
python3 third_party/esp-mosaico-utils/mosaico-tools/tools/gsp-sim/run.py --pc-project components/app_decision/host
```

The copy and language test does not need the device:

```sh
cmake -S components/app_decision/test -B components/app_decision/test/build
cmake --build components/app_decision/test/build
```

Run `decision_data_test` from that build directory.

Speaker, vibration, and the AI key are inert in the PC preview.
