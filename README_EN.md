# LumiSDK

**Unified LumiOS application framework with a C core library, language bindings, and a higher-level UI toolkit**

[中文](README.md) | English

## Overview

LumiSDK is the native application layer for LumiOS and is built around three main pieces:

- `liblumiapp`: the core C API for app lifecycle, view trees, storage, notifications, intents, files, and timers
- `bindings/`: C++ and Rust wrappers over the same core API
- `toolkit/`: liquid-glass themed UI helpers and motion presets

This unstable snapshot expands the SDK in several important areas:

- manifest permission declarations and permission query helpers
- explicit `pause` / `resume` lifecycle control and runtime state inspection
- a storage v1 persistence format with headers, temp files, lock files, and legacy migration
- reserved `system.*` storage namespace guards with dedicated reserved-write helpers
- a lightweight event bus via `lumi_event_publish` and `lumi_event_subscribe`
- advanced visual styling primitives: opacity, blur, saturation, highlight, refraction, noise, border, shadow, and motion
- new toolkit building blocks for liquid-glass layouts and controls
- updated C++ and Rust bindings for the new lifecycle and permission APIs
- a root workspace `Makefile` so `make` and `make test` can run from the repository root

## Project Structure

```text
LumiSDK/
├── Makefile                 Workspace entrypoint forwarding to liblumiapp
├── liblumiapp/              Core C library
│   ├── include/lumiapp.h    Public API
│   ├── src/
│   │   ├── app.c            Lifecycle and manifest handling
│   │   ├── view.c           View tree and styling primitives
│   │   ├── storage.c        Persistent storage
│   │   ├── service.c        Event bus
│   │   ├── notify.c         Notifications
│   │   ├── intent.c         Intents / IPC
│   │   ├── file.c           File helpers
│   │   ├── timer.c          Timers
│   │   └── log.c            Logging
│   └── Makefile
├── bindings/
│   ├── cpp/lumiapp.hpp      C++ RAII wrapper
│   └── rust/src/lib.rs      Rust FFI crate
├── toolkit/
│   ├── include/lumi_toolkit.h
│   └── src/toolkit.c
├── tests/
│   └── test_sdk.c           Unit tests (21 tests)
└── pkg-config/lumiapp.pc
```

## Key Capabilities

### 1. Lifecycle and Permissions

`lumi_manifest_t` now carries declared permissions:

```c
const char *permissions[] = {
    LUMI_PERMISSION_SYSTEM_SESSION_WRITE,
    LUMI_PERMISSION_SYSTEM_DISPLAY_WRITE,
};
```

New helper APIs:

- `lumi_app_pause`
- `lumi_app_resume`
- `lumi_app_is_running`
- `lumi_app_is_paused`
- `lumi_app_has_permission`
- `lumi_manifest_has_permission`
- `lumi_manifest_get_permission_count`

### 2. Storage and Service Integration

The storage layer now supports:

- a `#LUMI_STORAGE_V1` file header
- temp-file and lock-file based writes
- automatic compatibility with the legacy hex-encoded format
- protected reserved keys under the `system.*` namespace

New storage APIs:

- `lumi_storage_set_reserved`
- `lumi_storage_remove_reserved`
- `lumi_storage_clear_all`

New event bus APIs:

- `lumi_event_publish`
- `lumi_event_subscribe`
- default system channel: `LUMI_EVENT_CHANNEL_SYSTEM`

### 3. Liquid-Glass UI Surface

The base view API now exposes richer styling controls:

- opacity, blur, saturation
- corner smoothness
- glass highlight, refraction, backdrop zoom, chromatic shift, and noise
- border and shadow
- motion tuning

The toolkit now includes or expands these higher-level components:

- `lumi_tk_hero_banner`
- `lumi_tk_stat_card`
- `lumi_tk_toggle_tile`
- `lumi_tk_setting_row`
- `lumi_tk_status_pill`
- `lumi_tk_status_strip`
- `lumi_tk_navigation_dock`
- `lumi_tk_bottom_nav`
- `lumi_tk_tab_bar`

It also formalizes:

- `lumi_glass_variant_t`
- `lumi_motion_preset_t`
- `lumi_glass_personalization_t`

## Supported Languages

| Language | Form | Notes |
|----------|------|-------|
| C | direct `liblumiapp` API | lowest-level and most complete |
| C++ | `bindings/cpp/lumiapp.hpp` | RAII-style wrapper |
| Rust | `bindings/rust/src/lib.rs` | FFI crate |
| LumiScript | compiler/runtime bridge | interacts through SDK namespaces and runtime glue |

## Requirements

| Dependency | Minimum | Notes |
|-----------|---------|-------|
| GCC / Clang | GCC 11+ / Clang 14+ | C11 compiler |
| GNU Make | 4.0+ | Build tool |
| ar | - | Static archive tool |

Optional:

- `g++` / `clang++` for C++ bindings
- `rustc` + `cargo` for Rust bindings
- `JDK 11+` for Java / Kotlin expansion work

## Build

### From the Repository Root

```bash
make
make test
make install
make clean
```

### Core Library Only

```bash
cd liblumiapp
make
make test
```

### Windows (PowerShell)

```powershell
make
make test
```

The Makefiles now handle Windows test executables cleanly, so both the repo root and `liblumiapp/` can be used directly.

## API Quick Tour

### App and Permissions

```c
#include <lumiapp.h>

const char *permissions[] = {
    LUMI_PERMISSION_SYSTEM_SESSION_WRITE,
};

lumi_manifest_t manifest = {
    .app_id = "com.example.demo",
    .name = "Demo",
    .version = "1.0.0",
    .permissions = permissions,
    .permission_count = 1,
};
```

### Storage and Events

```c
lumi_storage_set("app.theme", "glass");
lumi_storage_set_reserved("system.wifi", "on");

lumi_event_t event = {
    .channel = LUMI_EVENT_CHANNEL_SYSTEM,
    .type = "system.state.updated",
    .source_app = "com.example.demo",
    .payload = "wifi=on",
};

lumi_event_publish(&event);
```

### Higher-Level UI

```c
lumi_view_t *hero = lumi_tk_hero_banner(
    "Now Playing",
    "Lumi Music",
    "Liquid glass preview",
    "Active",
    0x0F6CBDFF,
    LUMI_GLASS_CHROMATIC
);
```

## Tests

`tests/test_sdk.c` now contains 21 unit tests covering:

- lifecycle and permission handling
- view trees and advanced styling primitives
- storage format migration, path switching, and reserved-namespace protection
- event bus behavior
- notifications, intents, file helpers, and timers

Run them with:

```bash
make test
```

## Related Projects

| Project | Description |
|---------|-------------|
| [LumiOS](https://github.com/ZephyrZeno/LumiOS) | Operating system core |
| [LumiPkg](https://github.com/ZephyrZeno/LumiPkg) | Package manager and `.lmpk` toolchain |
| [LumiScript](https://github.com/ZephyrZeno/LumiScript) | LumiScript compiler and runtime |

## License

Apache 2.0
