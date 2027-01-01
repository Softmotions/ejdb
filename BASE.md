# EJDB 2.0

**NOTE: Issues tracker is disabled. You are welcome to contribute, pull requests accepted.**

[![license](https://img.shields.io/github/license/Softmotions/ejdb.svg)](https://github.com/Softmotions/ejdb/blob/master/LICENSE)
![maintained](https://img.shields.io/maintenance/yes/2026.svg)

EJDB2 is an embeddable JSON database engine published under MIT license.

[The Story of the IT-depression, birds and EJDB 2.0](https://medium.com/@adamansky/ejdb2-41670e80897c)

* C11 API
* Single file database
* Online backups support
* [Simple but powerful query language](#jql)
* [Support of collection joins](#jql-collection-joins)
* Powered by [IOWOW](https://github.com/Softmotions/iowow) - The persistent key/value storage engine
* HTTP REST/Websockets endpoints powered by [IWNET](https://github.com/Softmotions/iwnet)

---
* [Native language bindings](#native-language-bindings)
* Supported platforms
  * [macOS](#osx)
  * [iOS](https://github.com/Softmotions/EJDB2Swift)
  * [Linux](#linux)
  * [Windows](#windows)
  * [Emscripten (wasm32)](#emscripten-wasm32)
* **[JQL query language](#jql)**
  * [Grammar](#jql-grammar)
  * [Quick into](#jql-quick-introduction)
  * [Data modification](#jql-data-modification)
  * [Projections](#jql-projections)
  * [Collection joins](#jql-collection-joins)
  * [Sorting](#jql-sorting)
  * [Query options](#jql-options)
* [Indexes and performance](#jql-indexes-and-performance-tips)
* [Network API](#http-restwebsocket-api-endpoint)
  * [HTTP API](#http-api)
  * [Websockets API](#websocket-api)
* [C API](#c-api)
* [License](#license)
---

## Status

* **EJDB 2.0 core engine is well tested and used in various heavily loaded deployments**
* Tested on `Linux`, `macOS`, `FreeBSD` and `Windows` (MinGW-w64).


## Building from sources 

**Prerequisites**

* Linux, macOS, FreeBSD or Windows (MinGW-w64)
* gcc or clang compiler
* pkgconf or pkg-config

## Build by [Autark](https://github.com/Softmotions/autark)

```sh
./build.sh
```

**Testing and sanitizers**

```sh
# Build and run the test cases
./build.sh -DEJDB_RUN_TESTS=1

# Address sanitizer / undefined behavior sanitizer builds
./build.sh -DENABLE_ASAN=1 -DEJDB_RUN_TESTS=1
./build.sh -DENABLE_UBSAN=1 -DEJDB_RUN_TESTS=1
```

`ENABLE_ASAN` and `ENABLE_UBSAN` can be enabled together.

**Installation**

```sh
./build.sh --prefix=$HOME/.local
```

## Windows

Windows builds use MinGW-w64 (GCC or clang) with winpthreads, as provided by
MSYS2 or a Linux cross toolchain. No external libraries are required beyond
the MinGW-w64 runtime.

### Native build (MSYS2 / MinGW64 shell)

Install the MinGW-w64 toolchain in an MSYS2 MINGW64 shell and build with GCC:

```sh
pacman -S --needed mingw-w64-x86_64-gcc mingw-w64-x86_64-pkgconf unzip curl
CC=gcc ./build.sh
```

### Cross compilation from Linux

With the `x86_64-w64-mingw32` toolchain installed (for example
`gcc-mingw-w64-x86-64` and `binutils-mingw-w64-x86-64` on Debian/Ubuntu):

```sh
./build.sh --toolchain=toolchains/windows-x86_64.autark -H autark-cache/windows-x86_64
```

Add `EJDB_BUILD_SHARED_LIBS=1` to build `libejdb2.dll` together with its
import library `libejdb2.dll.a`.

### Testing under Wine

Build the Windows test executables on Linux with the MinGW-w64 toolchain and run
them on the build host through Wine:

```sh
export WINEPREFIX=/tmp/wineprefix WINEDEBUG=-all DISPLAY=
AUTARK_TOOLCHAIN=toolchains/windows-x86_64.autark \
  BUILD_TYPE=Debug EJDB_RUN_TESTS=1 \
  ./build.sh -c -H autark-cache/windows-x86_64
```

Use `-f`/`IW_TEST_FILTER` or `--no-log` to control the test runner as usual.
The fork-based crash/corruption tests (`ejdb_test6`) and the libcurl-based
`jbr_test1` HTTP client test are not built on Windows. The `jbs` server is
built as `jbs.exe`.

## Emscripten (wasm32)

Static wasm32 builds use the Emscripten SDK and run the tests in Node.js:

```sh
BUILD_TYPE=Debug EJDB_RUN_TESTS=1 ./build.sh \
  --toolchain=toolchains/emscripten-wasm32.autark -H autark-cache/wasm32
```

The Emscripten target is single-threaded. HTTP/WebSocket server support is
disabled by default (`EJDB_ENABLE_HTTP=0`), and databases use direct writes
without the WAL background checkpoint thread. The fork-based `ejdb_test6` and
libcurl-based `jbr_test1` tests are not built.

Link applications with `emcc` and `pkg-config --static --cflags --libs libejdb2`
from the wasm32 installation to include the required `-Wl,--wrap=mmap` flag.
The default filesystem stores data in memory. For persistence, mount NODEFS in
Node.js or IDBFS in a browser. With IDBFS, wait for `FS.syncfs(true, callback)`
before opening the database and for `FS.syncfs(false, callback)` after closing it.
