# PS4 port

Base: this repository + [the-drk/ps4-kit](https://github.com/the-drk/ps4-kit). No game files, ever.
`kit-test` passed all checks on a console (5 Dec 2026). None of the port's own code has run there.

## Done
- `runtime/ps4/guest_memory_ps4.cpp`: guest address space on direct memory. Host test with a faked kernel:
  `clang++ -std=c++20 -DMW3_TITLE=1 -Itests/ps4/fake -Iruntime tests/ps4/guest_memory_ps4_test.cpp runtime/ps4/guest_memory_ps4.cpp -pthread -o gm && ./gm`
- `memory_watch.h`: 16 KB watch pages on PS4.

## Next
1. Test the guest memory layout on the console. `kit-test` passed; CI builds the package (`.github/workflows/ps4-kit-test.yml`, SMB/NFS off).
2. CMake PS4 target (`ps4_kit_app`, `ps4_kit_link_mesa`), x86 level `btver2`, no SDL, no LTO/PGO at first.
3. `platform.cpp`: threads, priorities (strict on PS4), no `/proc`.
4. `crash.cpp`, `watchpoint.cpp`, write-watch fault handling: Orbis signal context.
5. Vulkan loader through `ps4kit::vk_get_instance_proc_addr()`; check required extensions.
6. Audio (`SceAudioOut`) and pad (`ScePad`) in place of SDL.
7. Game build from the user's own disc, locally only.

## To verify on hardware
- Direct memory may be mapped twice (the aliased physical windows).
- The 4 GiB reservation succeeds.
- `mprotect` write-watch works on direct memory.
