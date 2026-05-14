#!/bin/bash
# 交叉编译静态 curl 二进制文件 (ARM GEC6818)
# 在虚拟机中运行: bash build_static_curl.sh
# 然后把生成的 curl-static 复制到板子上

set -e

CROSS=arm-linux-
CC=${CROSS}gcc
STRIP=${CROSS}strip
OUT=curl-static
TMPDIR=/tmp/curl_build_$$

echo "========================================="
echo "  Build static curl for GEC6818 (ARM)"
echo "========================================="
echo "CC: $CC"

# Check toolchain
which $CC >/dev/null 2>&1 || { echo "ERROR: $CC not found!"; exit 1; }

mkdir -p $TMPDIR
cd $TMPDIR

# Download curl source (use GitHub mirror)
echo "[*] Downloading curl..."
if [ ! -f curl-8.11.0.tar.xz ]; then
    wget -q "https://github.com/curl/curl/releases/download/curl-8.11.0/curl-8.11.0.tar.xz" || \
    wget -q "https://curl.se/download/curl-8.11.0.tar.xz" || \
    { echo "ERROR: Cannot download curl source"; rm -rf $TMPDIR; exit 1; }
fi

tar xf curl-8.11.0.tar.xz
cd curl-8.11.0

# Configure for static build with minimal features (no TLS deps needed - use --insecure)
echo "[*] Configuring..."
./configure --host=arm-linux \
    --disable-shared --enable-static \
    --without-ssl --without-gnutls --without-mbedtls --without-nss \
    --without-libssh2 --without-zlib --without-brotli --without-zstd \
    --disable-ldap --disable-ldaps --disable-rtsp --disable-dict \
    --disable-telnet --disable-tftp --disable-pop3 --disable-imap \
    --disable-smtp --disable-gopher --disable-smb --disable-mime \
    --prefix=$TMPDIR/install \
    CC="$CC" STRIP="$STRIP" \
    CFLAGS="-O2" LDFLAGS="-static"

echo "[*] Building..."
make -j$(nproc)

# Copy the static binary
cp src/curl ../$OUT
$STRIP ../$OUT
ls -lh ../$OUT
file ../$OUT

cd /tmp
cp $TMPDIR/$OUT /mnt/hgfs/vmshared/7-lvgl/lvgl8.3/ 2>/dev/null || true
rm -rf $TMPDIR

echo ""
echo "========================================="
echo "  BUILD SUCCESS!"
echo "========================================="
echo "Output: $OUT"
echo ""
echo "Deploy to board:"
echo "  scp $OUT root@<BOARD_IP>:/usr/bin/curl"
echo "  ssh root@<BOARD_IP> 'chmod +x /usr/bin/curl'"
echo ""
echo "Verify on board:"
echo "  curl --version"
echo "  curl -s https://api.deepseek.com | head -5"
echo ""
