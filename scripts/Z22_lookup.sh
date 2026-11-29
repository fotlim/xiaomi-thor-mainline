#!/bin/bash
cd /home/builder/thor-mainline/linux || exit 1

echo "=== clk_change_rate 开头 ==="
awk '/^static int clk_change_rate\(/,0' drivers/clk/clk.c | head -60