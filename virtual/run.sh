#!/bin/sh
# Virtual HA Panel ESP display: compile the firmware for the host and show it on a virtual screen (:99).
rm -f /tmp/.X99-lock /tmp/.X11-unix/X99  # stale after a container restart
Xvfb :99 -screen 0 800x600x24 >/tmp/xvfb.log 2>&1 &
cd /src/boards
esphome compile host-480.yaml >/data/build.log 2>&1 || { echo "build failed, see /data/build.log"; sleep infinity; }
exec .esphome/build/hpesp-virtual/.pioenvs/hpesp-virtual/program
