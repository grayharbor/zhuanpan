# Build and install

Run every command from the root of this repository. Do not enter a Vibe Mode
checkout, and do not pass a `projects/<name>` path.

## Dependencies

```sh
git submodule update --init
```

- `third_party/esp-mosaico-utils` at `f58f4f9e5363f908b17a8e1ea8fdf4dd77561ef1`
- `third_party/esp-mosaico-bsp` at `b17251faaa9ef904c8d8ad010759c63ff1f73ad0`

## ESP-Iris Python

The bundle builder needs the interpreter named by `ESP_IRIS_PYTHON`. Create it
in this repository and install the lock file shipped with the utils submodule.
Python 3.8 or newer is required.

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

## Configure and build

Hardware is an ESP-Mosaico board. The chip target is `esp32s31`. ESP-IDF must
be `>= 6.2`. Defaults are `sdkconfig.defaults` and
`sdkconfig.application.defaults`. Pass the target on the command line so a
leftover `IDF_TARGET` in the shell is not reused.

```sh
idf.py -DIDF_TARGET=esp32s31 -DESP_IRIS_PYTHON=%ESP_IRIS_PYTHON% build system-update-bundle
```

On a POSIX shell, use `-DESP_IRIS_PYTHON="$ESP_IRIS_PYTHON"` instead of the
Windows `%ESP_IRIS_PYTHON%` form.

Success is a non-empty `build/biexiangliao-system-update.irisfw`.

## Install on a device that already runs Vibe Mode

Start the ESP-Iris gateway from this repository, then send the bundle. This
writes the application and `ui_apps`. It does not replace Vibe Mode and it
does not run recovery.

```bat
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py web
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py ctl devices
%ESP_IRIS_PYTHON% third_party\esp-mosaico-utils\ESP-Iris\components\esp_iris\tools\esp_iris.py ctl system-update DEVICE_ID build\biexiangliao-system-update.irisfw --wait
```

Replace `DEVICE_ID` with an id printed by `ctl devices`. When only the
application changed and `ui_apps` already matches, `ctl` can take the
application image instead; if that path asks for recovery, use the
`system-update` command above.
