#!/bin/sh
# Screenshot of the virtual display: docker exec hapanel-esp-virt /src/../shot -> /data/shot.png
import -window root -crop 480x480+160+60 /data/shot.png
