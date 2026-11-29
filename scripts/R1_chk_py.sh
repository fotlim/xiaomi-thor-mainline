#!/bin/bash
python3 - <<'PY'
try:
    import numpy
    print('numpy', numpy.__version__)
except Exception as e:
    print('no numpy:', e)
try:
    import PIL
    print('PIL ok', PIL.__version__)
except Exception as e:
    print('no PIL:', e)
PY