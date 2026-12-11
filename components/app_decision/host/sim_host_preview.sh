#!/bin/sh
# Request an explicit loopback port for this project's browser preview.
if [ -z "${GSP_SIM_EXECUTABLE}" ]; then
    echo "Set GSP_SIM_EXECUTABLE to the GSP simulator." >&2
    exit 1
fi
exec "${GSP_SIM_EXECUTABLE}" "$@" --visual-listen 127.0.0.1:41778
