# LumiSDK

**LumiOS 统一应用开发框架，提供 C 核心库、多语言绑定与高层 UI 工具包**

[English](README_EN.md) | 中文

## 概览

LumiSDK 面向 LumiOS 原生应用开发，核心由以下部分组成：

- `liblumiapp`：C 层应用生命周期、视图树、存储、通知、Intent、文件与计时器 API
- `bindings/`：C++ 与 Rust 绑定，供更高层语言直接复用
- `toolkit/`：液态玻璃风格 UI 组件与动效预设

本次测试快照补齐了几类关键能力：

- Manifest 权限声明与查询 API
- 应用 `pause` / `resume` 生命周期控制与运行状态查询
- 存储层升级为带文件头、临时文件和锁文件的持久化格式，并兼容旧格式迁移
- `system.*` 保留命名空间写保护与专用保留写接口
- 轻量级系统事件总线 `lumi_event_publish` / `lumi_event_subscribe`
- 液态玻璃样式、边框、阴影、折射、噪声、运动参数等高级视图属性
- 一批新的 toolkit 组件：Hero、状态条、导航 Dock、设置行、统计卡片、切换卡片
- C++ / Rust 绑定同步支持新的生命周期与权限接口
- 根目录新增工作区 `Makefile`，可以直接在仓库根执行 `make` / `make test`

## 项目结构

```text
LumiSDK/
├── Makefile                 工作区入口，转发到 liblumiapp
├── liblumiapp/              C 核心库
│   ├── include/lumiapp.h    公共头文件
│   ├── src/
│   │   ├── app.c            应用生命周期与 Manifest
│   │   ├── view.c           基础视图树与样式属性
│   │   ├── storage.c        持久化存储
│   │   ├── service.c        事件总线
│   │   ├── notify.c         通知
│   │   ├── intent.c         Intent / IPC
│   │   ├── file.c           文件工具
│   │   ├── timer.c          计时器
│   │   └── log.c            日志
│   └── Makefile
├── bindings/
│   ├── cpp/lumiapp.hpp      C++ RAII 包装
│   └── rust/src/lib.rs      Rust FFI crate
├── toolkit/
│   ├── include/lumi_toolkit.h
│   └── src/toolkit.c
├── tests/
│   └── test_sdk.c           单元测试（21 tests）
└── pkg-config/lumiapp.pc
```

## 重点能力

### 1. 生命周期与权限

`lumi_manifest_t` 现在支持权限声明：

```c
const char *permissions[] = {
    LUMI_PERMISSION_SYSTEM_SESSION_WRITE,
    LUMI_PERMISSION_SYSTEM_DISPLAY_WRITE,
};
```

可用辅助接口：

- `lumi_app_pause`
- `lumi_app_resume`
- `lumi_app_is_running`
- `lumi_app_is_paused`
- `lumi_app_has_permission`
- `lumi_manifest_has_permission`
- `lumi_manifest_get_permission_count`

### 2. 存储与系统服务桥接

存储层现在具备：

- 带 `#LUMI_STORAGE_V1` 头部的新文件格式
- 写入时使用临时文件和锁文件，减少损坏风险
- 自动兼容旧版十六进制编码存储文件
- `system.*` 保留键空间保护

新增接口：

- `lumi_storage_set_reserved`
- `lumi_storage_remove_reserved`
- `lumi_storage_clear_all`

事件总线接口：

- `lumi_event_publish`
- `lumi_event_subscribe`
- 默认系统频道：`LUMI_EVENT_CHANNEL_SYSTEM`

### 3. 液态玻璃 UI

基础视图 API 现在支持：

- 透明度、模糊、饱和度
- 圆角平滑度
- 玻璃高光、折射、背景缩放、色差偏移、噪声
- 边框、阴影
- 运动参数

toolkit 中新增 / 强化的高层组件：

- `lumi_tk_hero_banner`
- `lumi_tk_stat_card`
- `lumi_tk_toggle_tile`
- `lumi_tk_setting_row`
- `lumi_tk_status_pill`
- `lumi_tk_status_strip`
- `lumi_tk_navigation_dock`
- `lumi_tk_bottom_nav`
- `lumi_tk_tab_bar`

并支持：

- `lumi_glass_variant_t`
- `lumi_motion_preset_t`
- `lumi_glass_personalization_t`

## 支持语言

| 语言 | 方式 | 说明 |
|------|------|------|
| C | 直接调用 `liblumiapp` | 最底层、最完整 |
| C++ | `bindings/cpp/lumiapp.hpp` | RAII 风格包装 |
| Rust | `bindings/rust/src/lib.rs` | FFI crate |
| LumiScript | 编译器 / 运行时桥接 | 通过 SDK 命名空间与运行时交互 |

## 环境要求

| 依赖 | 最低版本 | 说明 |
|------|---------|------|
| GCC / Clang | GCC 11+ / Clang 14+ | C11 编译器 |
| GNU Make | 4.0+ | 构建工具 |
| ar | - | 静态库归档 |

可选：

- `g++` / `clang++`：C++ 绑定
- `rustc` + `cargo`：Rust 绑定
- `JDK 11+`：Java / Kotlin 方向扩展

## 构建

### 仓库根目录

```bash
make
make test
make install
make clean
```

### 仅构建核心库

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

Windows 下 `Makefile` 会自动处理 `.exe` 测试入口，根目录和 `liblumiapp/` 目录都可以直接执行。

## API 速览

### 应用与权限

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

### 存储与事件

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

### 高层 UI

```c
lumi_view_t *hero = lumi_tk_hero_banner(
    "Now Playing",
    "Lumi Music",
    "Liquid glass preview",
    "Active",
    0x0F6CBdFF,
    LUMI_GLASS_CHROMATIC
);
```

## 测试

当前 `tests/test_sdk.c` 共 21 个单元测试，覆盖：

- 生命周期与权限
- 视图树与高级样式属性
- 存储格式、路径切换、旧格式迁移与保留命名空间保护
- 事件总线
- 通知、Intent、文件工具、计时器

运行：

```bash
make test
```

## 相关项目

| 项目 | 说明 |
|------|------|
| [LumiOS](https://github.com/ZephyrZeno/LumiOS) | 操作系统核心 |
| [LumiPkg](https://github.com/ZephyrZeno/LumiPkg) | 包管理与 `.lmpk` 工具链 |
| [LumiScript](https://github.com/ZephyrZeno/LumiScript) | LumiScript 编译器与运行时 |

## License

Apache 2.0
