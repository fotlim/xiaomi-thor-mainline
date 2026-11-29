#!/bin/bash
# ① aarch64 静态 glibc 能不能用（决定 init 好不好写）② 下载 kexec-tools 源码
set -o pipefail
W=/home/builder/thor-mainline/kexec
mkdir -p "$W"; cd "$W" || exit 1

echo "=== ① 测试静态链接（用 fork/exec/printf）==="
cat > t.c <<'EOF'
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
int main(void){ pid_t p = fork(); if (p==0) { execl("/bin/true","true",NULL); _exit(0);} int st; waitpid(p,&st,0); printf("fork+exec ok, status=%d\n", st); return 0; }
EOF
aarch64-linux-gnu-gcc -static -O2 -o t t.c 2>&1 | head -5
echo "gcc exit=$?"
file t 2>/dev/null

echo
echo "=== ② 下载 kexec-tools 源码 ==="
for u in \
  "https://mirrors.edge.kernel.org/pub/linux/utils/kernel/kexec/kexec-tools-2.0.29.tar.xz" \
  "https://gh-proxy.com/https://github.com/horms/kexec-tools/archive/refs/tags/v2.0.29.tar.gz" ; do
  echo "-- $u"
  curl -sSL --max-time 120 -o kexec-src.tar "$u" && tar tf kexec-src.tar >/dev/null 2>&1 && { echo "OK: $(stat -c%s kexec-src.tar) bytes"; break; }
done
ls -la kexec-src.tar 2>/dev/null