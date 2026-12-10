#!/bin/sh
# The shared development host reserves its default preview port range.
# Request an explicit loopback port for this project's browser preview.
exec /home/lifangze/.cache/esp-mosaico/sim/1.4.0/sim "$@" --visual-listen 127.0.0.1:41778
