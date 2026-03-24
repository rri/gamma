# README

This application is a standalone binary that can be used to set the display to a "warm" color.

## INSTRUCTIONS

- Get `musl` if necessary and install it locally somewhere (see below).

If you need to install `musl` (you probably will), fetch the source code to a local location and
build it from source configured with a suitable prefix. Avoid a system installation as that will
mess up your system badly unless you know what you're doing. (NOTE: Why `musl`? Because it generates
a much smaller binary.)

```
cd /tmp/musl
git pull --rebase
./configure --prefix=/tmp/musl/generated
make -j8
make install
```

- Use `musl-gcc` from above to compile the C file in this directory.
- Move the generated binary `gamma` to a suitable location from which to execute it.
- Execute `gamma` at a suitable time.

```
musl-gcc -static -isystem /usr/include -Os -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables gamma.c -o gamma -lm
strip -s gamma
```
