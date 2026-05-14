#!/bin/sh
# GEC6818 安装 curl 脚本
# 在板子终端运行: sh install_curl.sh

echo "========================================="
echo "  GEC6818 - Install curl for HTTPS API"
echo "========================================="

# Check if already installed
if which curl >/dev/null 2>&1; then
    echo "[OK] curl already installed!"
    curl --version | head -1
    exit 0
fi

echo "[*] curl not found, trying to install..."

# Method 1: opkg (OpenWrt/Buildroot)
if which opkg >/dev/null 2>&1; then
    echo "[*] Trying opkg..."
    opkg update && opkg install curl
    if [ $? -eq 0 ]; then
        echo "[OK] Installed via opkg!"
        exit 0
    fi
fi

# Method 2: apt-get (Debian/Ubuntu)
if which apt-get >/dev/null 2>&1; then
    echo "[*] Trying apt-get..."
    apt-get update && apt-get install -y curl
    if [ $? -eq 0 ]; then
        echo "[OK] Installed via apt-get!"
        exit 0
    fi
fi

# Method 3: yum (if somehow RHEL-based)
if which yum >/dev/null 2>&1; then
    echo "[*] Trying yum..."
    yum install -y curl
    if [ $? -eq 0 ]; then
        echo "[OK] Installed via yum!"
        exit 0
    fi
fi

# Method 4: Download static binary
echo "[*] Package manager not available or failed."
echo "[*] Trying to download static curl binary..."

# Try common architectures for ARM
ARCH_URLS="
https://github.com/moparisthebest/static-curl/releases/download/v8.11.0/curl-amd64-linux-musl
https://github.com/moparisthebest/static-curl/releases/download/v8.11.0/curl-arm-linux-gnueabihf-musl
https://github.com/moparisthebest/static-curl/releases/download/v8.11.0/curl-armv7l-linux-musleabi
"

for URL in $ARCH_URLS; do
    echo "[*] Trying: $URL"
    wget -q -O /usr/bin/curl "$URL" 2>/dev/null && chmod +x /usr/bin/curl && \
        echo "[OK] Static curl downloaded!" && exit 0
done

# Fallback: use busybox wget to download
if busybox wget --help >/dev/null 2>&1; then
    echo "[*] Using busybox wget to download..."
    busybox wget -O /usr/bin/curl \
        "https://github.com/moparisthebest/static-curl/releases/download/v8.11.0/curl-arm-linux-gnueabihf-musl" 2>/dev/null
    if [ -f /usr/bin/curl ]; then
        chmod +x /usr/bin/curl
        echo "[OK] curl installed (static binary)!"
        exit 0
    fi
fi

echo ""
echo "========================================="
echo "  FAILED - Manual installation needed"
echo "========================================="
echo ""
echo "Your board has no package manager and no network download worked."
echo ""
echo "Options:"
echo "  1. Copy curl binary from VM to board:"
echo "     On VM:   file \$(which curl)           # check architecture"
echo "             scp \$(which curl) root@BOARD:/usr/bin/curl"
echo "     On board: chmod +x /usr/bin/curl"
echo ""
echo "  2. Cross-compile static curl (see build_static_curl.sh)"
echo "  3. Rebuild filesystem with curl included"
echo ""
exit 1
