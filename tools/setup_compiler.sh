#!/bin/sh
# Build the two C compilers of the game into build/gcc/:
#   cc1     GCC 3.4.1 (arm-elf) with the qsort of Windows, for the USA, Europe and September 2004 builds
#   agbcc   the GCC 2.9 of Nintendo's kit, for the voxel prototype
# Needs curl, git, make and a gcc that can make 32-bit programs (Debian and
# Ubuntu: apt-get install gcc-multilib bison flex).
set -e
cd "$(dirname "$0")/.."
OUT="$PWD/build/gcc"; W="$OUT/work"
GCC=3.4.1
SHA=f65aa36c8ea17ef25397477cd1d6682c7196956496b01ae19fa1b57ae68450f3
AGBCC=da598c1d918402c42c0c0d7128ba14567f3175e9
HOST="gcc -m32 -std=gnu89 -fcommon -w -fno-strict-aliasing"
mkdir -p "$W"; cd "$W"

if [ ! "$OUT/cc1" -nt ../../../tools/cc1_qsort.c ] || [ ! "$OUT/cc1" -nt ../../../tools/setup_compiler.sh ]; then
	T=gcc-core-$GCC.tar.bz2
	[ -f $T ] || curl -fL -o $T "https://ftp.gnu.org/gnu/gcc/gcc-$GCC/gcc-core-$GCC.tar.bz2"
	echo "$SHA  $T" | sha256sum -c
	tar xjf $T
	rm -rf obj
	mkdir -p obj; cd obj
	CC="$HOST" CFLAGS=-O1 ../gcc-$GCC/configure --host=i686-pc-linux-gnu --build=i686-pc-linux-gnu \
		--target=arm-elf --enable-languages=c --disable-nls --disable-shared --disable-threads >log 2>&1
	make -j2 MAKEINFO=true CC="$HOST" CC_FOR_BUILD="$HOST" CFLAGS=-O1 \
		all-build-libiberty all-libiberty configure-gcc >>log 2>&1
	[ -d intl ] || make MAKEINFO=true CC="$HOST" CFLAGS=-O1 all-intl >>log 2>&1
	make -j2 -C gcc MAKEINFO=true CC="$HOST" CFLAGS=-O1 cc1 >>log 2>&1 || { tail -20 log; exit 1; }
	# link it again with the qsort of Windows, see tools/cc1_qsort.c
	$HOST -O1 -c ../../../../tools/cc1_qsort.c -o qsort.o
	rm gcc/cc1
	make -C gcc MAKEINFO=true CC="$HOST" CFLAGS=-O1 LDFLAGS="$PWD/qsort.o" cc1 >>log 2>&1 || { tail -20 log; exit 1; }
	cp gcc/cc1 "$OUT/cc1.new"
	mv "$OUT/cc1.new" "$OUT/cc1"
	cd ..
fi

if [ ! -x "$OUT/agbcc" ]; then
	[ -d agbcc ] || git clone -q https://github.com/pret/agbcc.git
	git -C agbcc checkout -q $AGBCC
	make -C agbcc/gcc CC=gcc >agbcc.log 2>&1 || { tail -20 agbcc.log; exit 1; }
	cp agbcc/gcc/agbcc "$OUT/agbcc"
fi
ls -l "$OUT/cc1" "$OUT/agbcc"
