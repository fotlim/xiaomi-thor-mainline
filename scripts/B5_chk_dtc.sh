#!/bin/bash
echo "=== pylibfdt / dtc 可用性 ==="
python3 -c "import libfdt, sys; print('libfdt ok:', libfdt.__file__)" 2>&1 | head -3
which dtc fdtput fdtget 2>&1
ls /home/builder/thor-mainline/linux/build/scripts/dtc/ 2>/dev/null | head