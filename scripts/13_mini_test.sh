#!/bin/bash
# 最小复现：看看 $ref uint32-array + minItems 到底会不会报 "is too long"
set -o pipefail
T=/tmp/dtbtest
rm -rf "$T"; mkdir -p "$T"
cd "$T" || exit 1

mk() {  # $1=名字 $2=schema 片段
cat > "$T/$1.yaml" <<EOF
%YAML 1.2
---
\$id: http://devicetree.org/schemas/$1.yaml#
\$schema: http://devicetree.org/meta-schemas/base.yaml#
title: test
maintainers:
  - name: Test
    email: test@example.com
properties:
  compatible:
    const: t,t
$2
required:
  - compatible
additionalProperties: false
...
EOF
cat > "$T/$1.dts" <<'EOF'
/dts-v1/;
/ {
	compatible = "t,t";
	foo = <1 2 3 4>;
};
EOF
"$T/../dtbtest" 2>/dev/null
/home/builder/thor-mainline/linux/build/scripts/dtc/dtc -I dts -O dtb "$T/$1.dts" -o "$T/$1.dtb" 2>/dev/null
echo "===== $1 ====="
dt-validate -s "$T/$1.yaml" "$T/$1.dtb" 2>&1 | head -8
}

export PATH=/home/builder/.local/bin:$PATH

mk case_a "  foo:
    \$ref: /schemas/types.yaml#/definitions/uint32-array"

mk case_b "  foo:
    \$ref: /schemas/types.yaml#/definitions/uint32-array
    minItems: 2"

mk case_c "  foo:
    \$ref: /schemas/types.yaml#/definitions/uint32-array
    minItems: 2
    maxItems: 8"

mk case_d "  foo:
    type: array
    minItems: 2
    items:
      maximum: 4294967295"