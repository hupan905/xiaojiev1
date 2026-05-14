#!/bin/bash
# ============================================================
# GEC6818 依赖库交叉编译 — 离线版
# 源码包放在当前目录或 /tmp/lvgl_build_deps/ 下
# ============================================================

set -e

export CC=arm-linux-gcc
export AR=arm-linux-ar
export RANLIB=arm-linux-ranlib
export CROSS_COMPILE=arm-linux-
export HOST=arm-linux
export PREFIX=/usr/local/arm/5.4.0/usr
export TMPDIR=/tmp/lvgl_build_deps

echo "============================================"
echo "  GEC6818 依赖库离线交叉编译"
echo "  CC: $CC"
echo "  PREFIX: $PREFIX"
echo "============================================"

mkdir -p $TMPDIR $PREFIX/lib $PREFIX/include

# ---- 找源码包的函数 ----
find_pkg() {
    # 先看 TMPDIR，再看当前目录（共享文件夹）
    if [ -f "$TMPDIR/$1" ]; then echo "$TMPDIR/$1"; return; fi
    if [ -f "./$1" ]; then echo "./$1"; return; fi
    # 也看看 lvgl8.3 目录
    if [ -f "../$1" ]; then echo "../$1"; return; fi
    echo ""
}

check_lib() {
    if [ -f "$PREFIX/lib/$1" ]; then
        echo "  ✅ $1 已有，跳过"
        return 0
    fi
    return 1
}

cd $TMPDIR

# ============================================================
# 1. zlib
# ============================================================
echo ""
echo ">>> [1/5] zlib ..."
if check_lib "libz.a"; then :; else
    PKG=$(find_pkg "zlib-*.tar.gz")
    if [ -z "$PKG" ]; then
        echo "  ❌ 找不到 zlib 源码包！"
        echo "     请下载: https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz"
        echo "     放到共享文件夹后重试"
        exit 1
    fi
    echo "  使用: $PKG"
    rm -rf zlib-1.3.1
    tar xzf "$PKG"
    cd zlib-1.3.1
    CHOST=$HOST ./configure --prefix=$PREFIX --static > /dev/null 2>&1
    make -j$(nproc) > /dev/null 2>&1
    make install > /dev/null 2>&1
    cd ..
    echo "  ✅ zlib done"
fi

# ============================================================
# 2. OpenSSL
# ============================================================
echo ""
echo ">>> [2/5] OpenSSL ..."
if check_lib "libssl.a"; then :; else
    PKG=$(find_pkg "openssl-*.tar.gz")
    if [ -z "$PKG" ]; then
        echo "  ❌ 找不到 OpenSSL 源码包！"
        echo "     请下载: https://github.com/openssl/openssl/releases/download/OpenSSL_1_1_1w/openssl-1.1.1w.tar.gz"
        echo "     放到共享文件夹后重试"
        exit 1
    fi
    echo "  使用: $PKG (编译较慢)"
    rm -rf openssl-1.1.1w
    tar xzf "$PKG"
    cd $(ls -d openssl-* | head -1)
    ./Configure linux-armv4 no-shared no-async \
        --prefix=$PREFIX \
        --cross-compile-prefix=${CROSS_COMPILE} > /dev/null 2>&1
    make -j$(nproc) > /dev/null 2>&1
    make install_sw > /dev/null 2>&1
    cd ..
    echo "  ✅ OpenSSL done"
fi

# ============================================================
# 3. libcurl
# ============================================================
echo ""
echo ">>> [3/5] libcurl ..."
if check_lib "libcurl.a"; then :; else
    PKG=$(find_pkg "curl-*.tar.gz")
    if [ -z "$PKG" ]; then
        echo "  ❌ 找不到 curl 源码包！"
        echo "     请下载: https://github.com/curl/curl/releases/download/curl-8_6_0/curl-8.6.0.tar.gz"
        echo "     放到共享文件夹后重试"
        exit 1
    fi
    echo "  使用: $PKG"
    rm -rf curl-8.6.0
    tar xzf "$PKG"
    cd curl-*
    ./configure --host=$HOST --prefix=$PREFIX \
        --enable-static --disable-shared \
        --with-openssl=$PREFIX --with-zlib=$PREFIX \
        --without-libidn2 --without-brotli --without-zstd \
        CFLAGS="-O2 -I$PREFIX/include" LDFLAGS="-L$PREFIX/lib" > /dev/null 2>&1
    make -j$(nproc) > /dev/null 2>&1
    make install > /dev/null 2>&1
    cd ..
    echo "  ✅ libcurl done"
fi

# ============================================================
# 4. libsndfile
# ============================================================
echo ""
echo ">>> [4/5] libsndfile ..."
if check_lib "libsndfile.a"; then :; else
    PKG=$(find_pkg "libsndfile-*.tar.gz")
    if [ -z "$PKG" ]; then
        echo "  ❌ 找不到 sndfile 源码包！"
        echo "     请下载: https://github.com/libsndfile/libsndfile/releases/download/1.2.2/libsndfile-1.2.2.tar.gz"
        echo "     放到共享文件夹后重试"
        exit 1
    fi
    echo "  使用: $PKG"
    rm -rf libsndfile-1.2.2
    tar xzf "$PKG"
    cd libsndfile-*
    ./configure --host=$HOST --prefix=$PREFIX \
        --enable-static --disable-shared --disable-external-libs \
        CFLAGS="-O2" > /dev/null 2>&1
    make -j$(nproc) > /dev/null 2>&1
    make install > /dev/null 2>&1
    cd ..
    echo "  ✅ libsndfile done"
fi

# ============================================================
# 5. alsa-lib
# ============================================================
echo ""
echo ">>> [5/5] alsa-lib ..."
if check_lib "libasound.a"; then :; else
    PKG=$(find_pkg "alsa-lib-*.tar.bz2") || $(find_pkg "alsa-lib-*.tar.xz")
    if [ -z "$PKG" ]; then
        echo "  ❌ 找不到 alsa-lib 源码包！"
        echo "     请下载: https://www.alsa-project.org/files/pub/lib/alsa-lib-1.2.11.tar.bz2"
        echo "     放到共享文件夹后重试"
        exit 1
    fi
    echo "  使用: $PKG"
    rm -rf alsa-lib-1.2.11
    if [[ "$PKG" == *.tar.bz2 ]]; then
        tar xjf "$PKG"
    else
        tar xJf "$PKG"
    fi
    cd alsa-lib-*
    ./configure --host=$HOST --prefix=$PREFIX \
        --enable-static --disable-shared --disable-python \
        CFLAGS="-O2" > /dev/null 2>&1
    make -j$(nproc) > /dev/null 2>&1
    make install > /dev/null 2>&1
    cd ..
    echo "  ✅ alsa-lib done"
fi

# ============================================================
echo ""
echo "============================================"
echo "  全部完成！产物检查："
echo "============================================"
for lib in libz.a libssl.a libcrypto.a libcurl.a libsndfile.a libasound.a; do
    if [ -f "$PREFIX/lib/$lib" ]; then
        size=$(ls -lh "$PREFIX/lib/$lib" | awk '{print $5}')
        echo "  ✅ $lib ($size)"
    else
        echo "  ❌ $lib MISSING"
    fi
done
echo ""
echo "============================================"
echo "  下一步:"
echo "  cd /mnt/hgfs/vmshared/7-lvgl/lvgl8.3 && make clean && make"
echo "============================================"