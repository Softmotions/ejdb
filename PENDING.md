# Pending

- Emscripten reports an unsupported `madvise` syscall when iowow 1.8.2 maps
  files. Skip this optional hint in iowow on wasm32. The EJDB2 tests pass.
- Review GCC Release `-Wclobbered` diagnostics around `setjmp` in
  `src/iwtests.h` and `src/jbi/jbi_sorter_consumer.c`.
- Triage the existing clang-tidy nullability and indirect call warnings in
  `src/ejdb2.c`. The same diagnostics occur in v2.104.
