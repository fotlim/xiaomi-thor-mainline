#!/bin/bash
K=/home/builder/thor-mainline/linux
echo "=== dd.c 275~310 行 ==="
sed -n '275,312p' "$K/drivers/base/dd.c"