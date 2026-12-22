#!/bin/sh
# Build the two C compilers of the game into build/gcc/:
#   cc1     GCC 3.4.6 (arm-elf), for the USA, Europe and September 2004 builds
#   agbcc   the GCC 2.9 of Nintendo's kit, for the voxel prototype
# Needs curl, git, make and a gcc that can make 32-bit programs (Debian and
# Ubuntu: apt-get install gcc-multilib bison flex).
set -e
cd "$(dirname "$0")/.."
OUT="$PWD/build/gcc"; W="$OUT/work"
GCC=3.4.6
SHA=3aab171d86e5a6c14cb9de35467a0472a7d5ef1d5b79a1df72ca533f8e82a133
AGBCC=da598c1d918402c42c0c0d7128ba14567f3175e9
HOST="gcc -m32 -std=gnu89 -fcommon -w -fno-strict-aliasing"
mkdir -p "$W"; cd "$W"

if [ ! -x "$OUT/cc1" ]; then
	[ -f gcc.tar.bz2 ] || curl -fL -o gcc.tar.bz2 "https://ftp.gnu.org/gnu/gcc/gcc-$GCC/gcc-core-$GCC.tar.bz2"
	echo "$SHA  gcc.tar.bz2" | sha256sum -c
	tar xjf gcc.tar.bz2
	mkdir -p obj; cd obj
	CC="$HOST" CFLAGS=-O1 ../gcc-$GCC/configure --host=i686-pc-linux-gnu --build=i686-pc-linux-gnu \
		--target=arm-elf --enable-languages=c --disable-nls --disable-shared --disable-threads >log 2>&1
	make -j2 MAKEINFO=true CC="$HOST" CC_FOR_BUILD="$HOST" CFLAGS=-O1 \
		all-build-libiberty all-libiberty configure-gcc >>log 2>&1
	[ -d intl ] || make MAKEINFO=true CC="$HOST" CFLAGS=-O1 all-intl >>log 2>&1
	make -j2 -C gcc MAKEINFO=true CC="$HOST" CFLAGS=-O1 cc1 >>log 2>&1 || { tail -20 log; exit 1; }
	cp gcc/cc1 "$OUT/cc1"
	cd ..
fi

if [ ! -x "$OUT/agbcc" ]; then
	[ -d agbcc ] || git clone -q https://github.com/pret/agbcc.git
	git -C agbcc checkout -q $AGBCC
	make -C agbcc/gcc CC=gcc >agbcc.log 2>&1 || { tail -20 agbcc.log; exit 1; }
	cp agbcc/gcc/agbcc "$OUT/agbcc"
fi
ls -l "$OUT/cc1" "$OUT/agbcc"
