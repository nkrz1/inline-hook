# inline-hook

A small Windows kernel driver that patches the prologue of a function to redirect it to a handler.

`inline-hook` saves the first 12 bytes of a target function, writes a `mov rax, handler; jmp rax` patch there, and can restore the saved bytes on demand. Writes temporarily clear the write-protect bit of CR0 with interrupts disabled so read-only code pages can be changed.

The demo is read-only. It reads a function inside the driver itself (`demo_add`) and prints its address and first bytes. It installs no patch.

## How it works

| Step | Call |
| --- | --- |
| Save 12 original bytes | `inline_hook::install(Target, Handler)` |
| Write the jump | inside `install` via `write_bytes` (CR0.WP toggle) |
| Restore one target | `inline_hook::remove(Target)` |
| Restore everything | `inline_hook::remove_all()` |

The patch is 12 bytes: `48 B8 <handler 8 bytes> FF E0` (`mov rax, imm64` then `jmp rax`). It is absolute, so it reaches any handler address.

`install` and `remove` keep a small table of active patches so restore is possible. A failed write restores nothing because the table entry is only marked when the write succeeds.

## Demo

`demo/demo.h`:

1. Calls `demo_add(2, 3)` and prints the result.
2. Reads the first 12 bytes of `demo_add` and prints them.
3. Installs no hook. `install` and `remove` stay available in `core/inline.h` if you want to patch your own target.

A hook handler that needs the original function needs a trampoline that copies the overwritten bytes and jumps back after them. That is not included here.

## Usage

```cpp
#include "core/inline.h"

static int my_handler( int a, int b ) { return 0; }

// install
inline_hook::install( ( PVOID )target_function, ( PVOID )my_handler );

// restore
inline_hook::remove( ( PVOID )target_function );
```

`read_bytes` and `write_bytes` are exposed if you need to read or patch bytes yourself.

## Build

Requirements:

- Visual Studio 2022 or newer with the C++ workload
- Windows Driver Kit (WDK) with kernel headers (`km` folder)
- Windows SDK 10.0.28000.0 (or set `WindowsTargetPlatformVersion` in the `.vcxproj` to your installed WDK version)

Open `inline-hook.vcxproj`, select `Release | x64`, then Build. The output is `x64\Release\inline-hook.sys`.

The `.vcxproj` disables signing and API validation so it builds without a certificate. Sign the driver before you load it.

## Requirements to run it

- **The `.sys` must be signed.** Windows loads a kernel driver only if its signature is valid on the machine (test signing with a test certificate or a real signed driver with an EV / WHQL certificate).
- **The driver must be started as a Windows service.** Register it with the Service Control Manager (`sc create` or `CreateService`) and start it (`sc start` or `StartService`). The SCM loads the `.sys` and calls `DriverEntry`.

Example:

```
sc create inline-hook type= kernel binPath= C:\path\inline-hook.sys
sc start inline-hook
sc stop inline-hook
```

## Test it

1. Build and sign `inline-hook.sys`.
2. Load it with a kernel debugger or the service commands above.
3. Read the debug output (`DbgView`, `WinDbg`, or `DebugView` with the filter set to `inline-hook`).
4. Unload it with `sc stop inline-hook`.

## Notes

- The target function must be at least 12 bytes long. A shorter function makes the jump overwrite the next function.
- Never patch a function while another CPU may be running inside the bytes you overwrite. Suspend or pick an idle target.
- A handler that must call the original needs a trampoline. Without one the original code is lost while the hook is active.
- `remove_all` must run on unload. Leaving a patch active when the driver image is removed causes a bugcheck on the next call.
- With VBS / memory integrity (HVCI) enabled, code pages are read-only at the hypervisor level. Clear CR0.WP then raises a privileged instruction bugcheck. Code patching cannot work on such a machine. Check `Win32_DeviceGuard` before you call `install`.
- `write_bytes` disables interrupts and clears CR0.WP. Do not call it from a context that cannot take the latency and never call it with a bad target address.
- Patching a system driver changes executable memory. Integrity checks and PatchGuard can detect it. The demo avoids this by not patching anything.

## Disclaimer

This project is published for education and research only. I am not responsible for what you do with it. I am not responsible for any ban, ban evasion, damage, data loss, system instability or legal consequence caused by using this code or a modified version of it. You load it on your own machine at your own risk and you are responsible for following the law and the terms of any software or service you use it with.
