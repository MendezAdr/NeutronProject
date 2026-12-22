---
name: cross-platform-patterns
description: Cross-platform compatibility patterns for Windows, Linux, Android (and iOS/macOS) in the agentic-orchestrator skill
---

# Cross-Platform Compatibility Patterns

This document provides battle-tested patterns for building software that runs natively on Windows, Linux, and Android (with iOS/macOS extensions).

## Core Architecture: Shared Core + Platform Adapters

```
┌─────────────────────────────────────────────────────────────┐
│                    SHARED CORE (Rust/C/C++)                  │
│  • Business logic    • Data models      • Algorithms        │
│  • Sync protocols    • Crypto           • State machines    │
└─────────────────────────────────────────────────────────────┘
                              │
          ┌───────────────────┼───────────────────┐
          ▼                   ▼                   ▼
┌─────────────────┐ ┌─────────────────┐ ┌─────────────────┐
│   WINDOWS       │ │     LINUX       │ │    ANDROID      │
│  (WinRT/C#)     │ │   (GTK/Qt/C)    │ │  (JNI/Kotlin)   │
│                 │ │                 │ │                 │
│ • WinUI 3       │ │ • GTK4/libadwaita│ │ • Jetpack Compose│
│ • Win32 API     │ │ • Wayland/X11   │ │ • Android SDK   │
│ • MSIX/Store    │ │ • Flatpak/AppImage│ │ • AAB/Play Store│
└─────────────────┘ └─────────────────┘ └─────────────────┘
```

## Pattern 1: Trait/Interface-Based Abstraction (Rust Example)

```rust
// core/src/platform.rs
use std::path::Path;

pub trait FileSystem: Send + Sync {
    fn read(&self, path: &Path) -> Result<Vec<u8>, PlatformError>;
    fn write(&self, path: &Path, data: &[u8]) -> Result<(), PlatformError>;
    fn list(&self, path: &Path) -> Result<Vec<PathBuf>, PlatformError>;
    fn exists(&self, path: &Path) -> bool;
    fn create_dir_all(&self, path: &Path) -> Result<(), PlatformError>;
}

pub trait NetworkStack: Send + Sync {
    fn tcp_connect(&self, addr: &str) -> Result<Box<dyn TcpStream>, PlatformError>;
    fn tcp_listen(&self, addr: &str) -> Result<Box<dyn TcpListener>, PlatformError>;
    fn dns_resolve(&self, host: &str) -> Result<Vec<IpAddr>, PlatformError>;
}

pub trait Threading: Send + Sync {
    fn spawn(&self, name: &str, f: Box<dyn FnOnce() + Send + 'static>) -> Result<ThreadHandle, PlatformError>;
    fn current_id(&self) -> ThreadId;
    fn park_timeout(&self, dur: Duration) -> bool;
}

pub trait GuiBackend: Send + Sync {
    fn create_window(&self, config: WindowConfig) -> Result<Box<dyn Window>, PlatformError>;
    fn run_event_loop(&self) -> !;
    fn post_event(&self, event: Box<dyn Event>);
}

// Factory - implemented per platform
pub fn create_platform() -> Box<dyn Platform> {
    #[cfg(target_os = "windows")]
    return Box::new(windows::WindowsPlatform::new());
    
    #[cfg(target_os = "linux")]
    return Box::new(linux::LinuxPlatform::new());
    
    #[cfg(target_os = "android")]
    return Box::new(android::AndroidPlatform::new());
    
    #[cfg(target_os = "macos")]
    return Box::new(macos::MacosPlatform::new());
    
    #[cfg(target_os = "ios")]
    return Box::new(ios::IosPlatform::new());
}
```

## Pattern 2: C FFI for Maximum Portability

```c
// include/core_api.h
#ifndef CORE_API_H
#define CORE_API_H

#ifdef __cplusplus
extern "C" {
#endif

// Opaque handles
typedef struct CoreContext CoreContext;
typedef struct CoreAsyncOp CoreAsyncOp;

// Error codes
typedef enum {
    CORE_OK = 0,
    CORE_ERR_INVALID_ARG = -1,
    CORE_ERR_NOT_FOUND = -2,
    CORE_ERR_PERMISSION = -3,
    CORE_ERR_IO = -4,
    CORE_ERR_NETWORK = -5,
    CORE_ERR_CRYPTO = -6,
} CoreResult;

// Callbacks
typedef void (*CoreCallback)(void* user_data, CoreResult result, const void* data, size_t len);

// Lifecycle
CoreContext* core_create(const char* config_json);
void core_destroy(CoreContext* ctx);

// Async operations
CoreAsyncOp* core_read_file(CoreContext* ctx, const char* path, CoreCallback cb, void* user_data);
CoreAsyncOp* core_write_file(CoreContext* ctx, const char* path, const void* data, size_t len, CoreCallback cb, void* user_data);
CoreAsyncOp* core_network_request(CoreContext* ctx, const char* url, const char* method, const char* headers, const void* body, size_t body_len, CoreCallback cb, void* user_data);

// Crypto
CoreResult core_generate_keypair(CoreContext* ctx, uint8_t* public_key, uint8_t* private_key);
CoreResult core_sign(CoreContext* ctx, const uint8_t* private_key, const void* data, size_t len, uint8_t* signature);
CoreResult core_verify(CoreContext* ctx, const uint8_t* public_key, const void* data, size_t len, const uint8_t* signature);

// Sync
CoreResult core_sync_start(CoreContext* ctx, const char* peer_id);
CoreResult core_sync_stop(CoreContext* ctx);

#ifdef __cplusplus
}
#endif
#endif
```

```rust
// core/src/ffi.rs
use std::ffi::{c_char, c_void, CStr, CString};
use std::ptr;

#[no_mangle]
pub unsafe extern "C" fn core_create(config_json: *const c_char) -> *mut CoreContext {
    let config = if config_json.is_null() {
        String::new()
    } else {
        CStr::from_ptr(config_json).to_string_lossy().into_owned()
    };
    
    let platform = create_platform();
    let runtime = Runtime::new(platform);
    
    let ctx = Box::new(CoreContextInner { runtime, config });
    Box::into_raw(ctx)
}

#[no_mangle]
pub unsafe extern "C" fn core_destroy(ctx: *mut CoreContext) {
    if !ctx.is_null() {
        drop(Box::from_raw(ctx));
    }
}

#[no_mangle]
pub unsafe extern "C" fn core_read_file(
    ctx: *mut CoreContext,
    path: *const c_char,
    cb: CoreCallback,
    user_data: *mut c_void,
) -> *mut CoreAsyncOp {
    let ctx = &mut *ctx;
    let path = CStr::from_ptr(path).to_string_lossy().into_owned();
    
    let op = ctx.runtime.spawn_async(async move {
        let result = ctx.platform.fs().read(Path::new(&path)).await;
        cb(user_data, result);
    });
    
    Box::into_raw(Box::new(op))
}
```

## Pattern 3: JNI/Kotlin for Android

```kotlin
// android/src/main/java/com/example/CoreModule.kt
package com.example

import android.content.Context
import android.util.Log

class CoreModule(private val context: Context) {
    companion object {
        static {
            System.loadLibrary("core")  // libcore.so from Rust
            System.loadLibrary("core_jni")  // JNI bridge
        }
    }
    
    // Native declarations
    external fun nativeCreate(configJson: String): Long
    external fun nativeDestroy(ptr: Long)
    external fun nativeReadFile(ptr: Long, path: String, callback: (Result<String>) -> Unit)
    external fun nativeWriteFile(ptr: Long, path: String, data: ByteArray, callback: (Result<Unit>) -> Unit)
    external fun nativeNetworkRequest(ptr: Long, url: String, method: String, headers: String, body: ByteArray?, callback: (Result<ByteArray>) -> Unit)
    external fun nativeGenerateKeypair(ptr: Long): Pair<ByteArray, ByteArray>
    external fun nativeSign(ptr: Long, privateKey: ByteArray, data: ByteArray): ByteArray
    external fun nativeVerify(ptr: Long, publicKey: ByteArray, data: ByteArray, signature: ByteArray): Boolean
    
    private var nativePtr: Long = 0
    
    fun initialize(config: String = "{}") {
        nativePtr = nativeCreate(config)
    }
    
    fun shutdown() {
        if (nativePtr != 0L) {
            nativeDestroy(nativePtr)
            nativePtr = 0
        }
    }
    
    // Coroutine-friendly wrappers
    suspend fun readFile(path: String): Result<String> = suspendCancellableCoroutine { cont ->
        nativeReadFile(nativePtr, path) { result ->
            cont.resume(result)
        }
    }
    
    suspend fun writeFile(path: String, data: ByteArray): Result<Unit> = suspendCancellableCoroutine { cont ->
        nativeWriteFile(nativePtr, path, data) { result ->
            cont.resume(result)
        }
    }
}
```

```c
// android/src/main/jni/core_jni.c
#include <jni.h>
#include "core_api.h"

JNIEXPORT jlong JNICALL
Java_com_example_CoreModule_nativeCreate(JNIEnv* env, jobject thiz, jstring config_json) {
    const char* config = (*env)->GetStringUTFChars(env, config_json, NULL);
    CoreContext* ctx = core_create(config);
    (*env)->ReleaseStringUTFChars(env, config_json, config);
    return (jlong)ctx;
}

JNIEXPORT void JNICALL
Java_com_example_CoreModule_nativeDestroy(JNIEnv* env, jobject thiz, jlong ptr) {
    core_destroy((CoreContext*)ptr);
}

JNIEXPORT void JNICALL
Java_com_example_CoreModule_nativeReadFile(JNIEnv* env, jobject thiz, jlong ptr, jstring path, jobject callback) {
    // Convert Java string to C string
    const char* c_path = (*env)->GetStringUTFChars(env, path, NULL);
    
    // Get callback method ID
    jclass callback_class = (*env)->GetObjectClass(env, callback);
    jmethodID on_success = (*env)->GetMethodID(env, callback_class, "onSuccess", "(Ljava/lang/String;)V");
    jmethodID on_failure = (*env)->GetMethodID(env, callback_class, "onFailure", "(Ljava/lang/Exception;)V");
    
    // Create user data with JNI references
    struct CallbackData {
        JavaVM* jvm;
        jobject callback_ref;
        jmethodID on_success;
        jmethodID on_failure;
    }* data = malloc(sizeof(struct CallbackData));
    (*env)->GetJavaVM(env, &data->jvm);
    data->callback_ref = (*env)->NewGlobalRef(env, callback);
    data->on_success = on_success;
    data->on_failure = on_failure;
    
    // C callback wrapper
    CoreCallback c_callback = [](void* user_data, CoreResult result, const void* data, size_t len) {
        struct CallbackData* d = (struct CallbackData*)user_data;
        JNIEnv* env;
        (*d->jvm)->AttachCurrentThread(d->jvm, &env, NULL);
        
        if (result == CORE_OK) {
            jstring jstr = (*env)->NewStringUTF(env, (const char*)data);
            (*env)->CallVoidMethod(env, d->callback_ref, d->on_success, jstr);
            (*env)->DeleteLocalRef(env, jstr);
        } else {
            jclass exc_class = (*env)->FindClass(env, "java/io/IOException");
            jstring msg = (*env)->NewStringUTF(env, "Core operation failed");
            jobject exc = (*env)->NewObject(env, exc_class, (*env)->GetMethodID(env, exc_class, "<init>", "(Ljava/lang/String;)V"), msg);
            (*env)->CallVoidMethod(env, d->callback_ref, d->on_failure, exc);
            (*env)->DeleteLocalRef(env, exc);
            (*env)->DeleteLocalRef(env, msg);
        }
        
        (*env)->DeleteGlobalRef(env, d->callback_ref);
        (*d->jvm)->DetachCurrentThread(d->jvm);
        free(d);
    };
    
    core_read_file((CoreContext*)ptr, c_path, c_callback, data);
    (*env)->ReleaseStringUTFChars(env, path, c_path);
}
```

## Pattern 4: WinRT/C# for Windows

```csharp
// windows/CoreModule.cs
using System;
using System.Runtime.InteropServices;
using Windows.Storage;
using Windows.Networking.Sockets;

namespace CoreModule
{
    public sealed class CoreModule : IDisposable
    {
        [DllImport("core.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr core_create(string configJson);
        
        [DllImport("core.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern void core_destroy(IntPtr ptr);
        
        [DllImport("core.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr core_read_file(IntPtr ptr, string path, ReadFileCallback callback, IntPtr userData);
        
        [DllImport("core.dll", CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr core_write_file(IntPtr ptr, string path, byte[] data, int len, WriteFileCallback callback, IntPtr userData);
        
        private delegate void ReadFileCallback(IntPtr userData, int result, IntPtr data, int len);
        private delegate void WriteFileCallback(IntPtr userData, int result);
        
        private IntPtr _nativePtr;
        private GCHandle _selfHandle;
        
        public CoreModule(string configJson = "{}")
        {
            _nativePtr = core_create(configJson);
            _selfHandle = GCHandle.Alloc(this);
        }
        
        public void Dispose()
        {
            if (_nativePtr != IntPtr.Zero)
            {
                core_destroy(_nativePtr);
                _nativePtr = IntPtr.Zero;
            }
            if (_selfHandle.IsAllocated)
                _selfHandle.Free();
        }
        
        public async Task<string> ReadFileAsync(string path)
        {
            var tcs = new TaskCompletionSource<string>();
            var callback = new ReadFileCallback((userData, result, data, len) =>
            {
                if (result == 0) // CORE_OK
                {
                    byte[] buffer = new byte[len];
                    Marshal.Copy(data, buffer, 0, len);
                    tcs.SetResult(System.Text.Encoding.UTF8.GetString(buffer));
                }
                else
                {
                    tcs.SetException(new IOException($"Core error: {result}"));
                }
            });
            
            var handle = GCHandle.Alloc(callback);
            core_read_file(_nativePtr, path, callback, GCHandle.ToIntPtr(handle));
            
            return await tcs.Task;
        }
        
        // WinUI 3 Integration
        public async Task<StorageFile> PickAndReadFileAsync()
        {
            var picker = new Windows.Storage.Pickers.FileOpenPicker();
            picker.ViewMode = Windows.Storage.Pickers.PickerViewMode.List;
            picker.FileTypeFilter.Add("*");
            
            var hwnd = WinRT.Interop.WindowNative.GetWindowHandle(App.MainWindow);
            WinRT.Interop.InitializeWithWindow.Initialize(picker, hwnd);
            
            var file = await picker.PickSingleFileAsync();
            if (file != null)
            {
                return file;
            }
            return null;
        }
    }
}
```

## Pattern 5: Build System (xmake.lua)

```lua
-- xmake.lua
set_xmakever("2.9.0")
set_project("cross-platform-app")
set_version("1.0.0")
set_languages("cxx20", "c17")

-- Global rules
add_rules("mode.debug", "mode.release", "mode.minsizerel")
add_rules("plugin.compile_commands.autoupdate")

-- Platform detection
if is_plat("windows") then
    add_defines("PLATFORM_WINDOWS", "WIN32_LEAN_AND_MEAN")
    add_cxflags("/utf-8")
    add_ldflags("/SUBSYSTEM:WINDOWS,5.01")
elseif is_plat("linux") then
    add_defines("PLATFORM_LINUX")
    add_cxflags("-fPIC")
    add_ldflags("-pthread", "-ldl")
elseif is_plat("android") then
    add_defines("PLATFORM_ANDROID")
    add_cxflags("-fPIC")
    add_ldflags("-llog", "-landroid")
elseif is_plat("macosx") then
    add_defines("PLATFORM_MACOS")
    add_cxflags("-fPIC")
    add_frameworks("Foundation", "AppKit")
elseif is_plat("iphoneos") then
    add_defines("PLATFORM_IOS")
    add_cxflags("-fPIC")
    add_frameworks("Foundation", "UIKit")
end

-- Shared core (Rust via cxxbridge or C)
target("core")
    set_kind("static")
    add_files("src/core/*.c", "src/core/*.cpp")
    add_includedirs("include", {public = true})
    add_headerfiles("include/core_api.h")
    
    -- Rust integration (via cargo)
    before_build(function(target)
        os.exec("cd src/core && cargo build --%s" % ({release = "--release", debug = ""}[target:get("mode")] or ""))
    end)
    add_linkdirs("src/core/target/%s/%s" % {is_plat("android") and "aarch64-linux-android" or "release", is_mode("release") and "release" or "debug"})
    add_links("core_rust")

-- Platform-specific targets
target("app-windows")
    set_kind("binary")
    set_default(false)
    add_deps("core")
    add_files("src/platform/windows/*.cpp", "src/platform/windows/*.c")
    add_files("src/platform/windows/*.rc")  -- Resources
    add_defines("UNICODE", "_UNICODE")
    add_links("user32", "kernel32", "shell32", "ole32", "comctl32", "windowscodecs", "d3d11", "dxgi")
    add_linkdirs("$(buildir)/windows")
    set_targetdir("$(buildir)/windows/bin")
    
    -- WinUI 3 / App SDK
    after_build(function(target)
        os.cp("src/platform/windows/Package.appxmanifest", "$(buildir)/windows/bin/")
    end)

target("app-linux")
    set_kind("binary")
    set_default(false)
    add_deps("core")
    add_files("src/platform/linux/*.cpp", "src/platform/linux/*.c")
    add_packages("gtk4", "libadwaita-1", "gio-unix-2.0")
    add_links("pthread", "dl", "m")
    set_targetdir("$(buildir)/linux/bin")
    
    -- Flatpak/AppImage packaging
    after_build(function(target)
        -- Flatpak manifest generation
        os.cp("packaging/flatpak/*.json", "$(buildir)/linux/flatpak/")
    end)

target("app-android")
    set_kind("shared")  -- .so for JNI
    set_default(false)
    add_deps("core")
    add_files("src/platform/android/*.cpp", "src/platform/android/*.c")
    add_includedirs("$(NDK_ROOT)/sysroot/usr/include")
    add_ldflags("-shared", "-llog", "-landroid")
    set_targetdir("$(buildir)/android/jniLibs/arm64-v8a")
    set_filename("libcore_jni.so")
    
    -- AAR packaging
    after_build(function(target)
        os.cp("src/platform/android/build.gradle.kts", "$(buildir)/android/")
    end)

-- Cross-compilation toolchains
toolchain("android-arm64")
    set_kind("standalone")
    set_sdkdir("$(NDK_ROOT)")
    set_bindir("$(NDK_ROOT)/toolchains/llvm/prebuilt/linux-x86_64/bin")
    set_cross("aarch64-linux-android24-")
    set_arch("arm64")

toolchain("windows-msvc")
    set_kind("standalone")
    set_sdkdir("$(VCTOOLSINSTALLDIR)")
    set_bindir("$(VCToolsInstallDir)/bin/Hostx64/x64")
    set_cross("")
    set_arch("x64")

-- Custom commands
task("build-all")
    set_menu("Build all platforms")
    on_run(function()
        os.exec("xmake build -a")
    end)

task("package-android")
    set_menu("Package Android AAR")
    on_run(function()
        os.exec("./gradlew assembleRelease")
    end)

task("package-windows")
    set_menu("Package Windows MSIX")
    on_run(function()
        os.exec("makeappx pack /d $(buildir)/windows/bin /p app.msix")
    end)
```

## Pattern 6: Retrocompatibility & Versioning

```rust
// core/src/versioning.rs
use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ApiVersion {
    pub major: u32,
    pub minor: u32,
    pub patch: u32,
}

impl ApiVersion {
    pub const CURRENT: ApiVersion = ApiVersion { major: 2, minor: 1, patch: 0 };
    pub const MIN_COMPATIBLE: ApiVersion = ApiVersion { major: 1, minor: 0, patch: 0 };
    
    pub fn is_compatible(&self, other: &ApiVersion) -> bool {
        self.major == other.major && self.minor >= other.minor
    }
}

// Versioned API trait
pub trait VersionedApi {
    fn version(&self) -> ApiVersion;
    fn as_any(&self) -> &dyn std::any::Any;
}

// Adapter for v1 -> v2
pub struct V1ToV2Adapter {
    inner: Box<dyn V1Api>,
}

impl V2Api for V1ToV2Adapter {
    fn version(&self) -> ApiVersion {
        ApiVersion::CURRENT
    }
    
    fn new_feature(&self, param: NewParam) -> Result<NewResult, Error> {
        // Translate v2 call to v1 equivalent
        let v1_param = translate_param(param);
        let v1_result = self.inner.old_feature(v1_param)?;
        translate_result(v1_result)
    }
    
    fn as_any(&self) -> &dyn std::any::Any {
        self
    }
}

// Feature flags for gradual rollout
#[derive(Debug, Default)]
pub struct FeatureFlags {
    pub new_sync_protocol: bool,
    pub enhanced_crypto: bool,
    pub experimental_ui: bool,
}

impl FeatureFlags {
    pub fn from_env() -> Self {
        Self {
            new_sync_protocol: std::env::var("CORE_FEATURE_NEW_SYNC").is_ok(),
            enhanced_crypto: std::env::var("CORE_FEATURE_ENHANCED_CRYPTO").is_ok(),
            experimental_ui: std::env::var("CORE_FEATURE_EXPERIMENTAL_UI").is_ok(),
        }
    }
}
```

## Pattern 7: Configuration Abstraction

```toml
# config/default.toml
[core]
log_level = "info"
data_dir = "{platform_data_dir}/app"
cache_size_mb = 100

[network]
timeout_seconds = 30
max_connections = 100
enable_ipv6 = true

[sync]
strategy = "crdt"  # or "operational_transform"
conflict_resolution = "last_writer_wins"
peer_discovery = "mdns"

[platform.windows]
ui_backend = "winui3"
package_format = "msix"
file_locking = "mandatory"

[platform.linux]
ui_backend = "gtk4"
package_format = "flatpak"
file_locking = "advisory"
portal_support = true

[platform.android]
ui_backend = "compose"
package_format = "aab"
storage = "scoped"  # or "legacy"
foreground_service = true

[platform.macos]
ui_backend = "swiftui"
package_format = "dmg"
sandbox = true

[platform.ios]
ui_backend = "swiftui"
package_format = "ipa"
app_groups = ["group.com.example.app"]
```

```rust
// core/src/config.rs
use figment::{Figment, providers::{Format, Toml, Env, Serialized}};
use serde::{Deserialize, Serialize};
use std::path::PathBuf;

#[derive(Debug, Deserialize, Serialize)]
pub struct Config {
    pub core: CoreConfig,
    pub network: NetworkConfig,
    pub sync: SyncConfig,
    pub platform: PlatformConfig,
}

#[derive(Debug, Deserialize, Serialize)]
pub struct CoreConfig {
    pub log_level: String,
    pub data_dir: String,
    pub cache_size_mb: u64,
}

#[derive(Debug, Deserialize, Serialize)]
pub struct PlatformConfig {
    pub windows: Option<WindowsConfig>,
    pub linux: Option<LinuxConfig>,
    pub android: Option<AndroidConfig>,
    pub macos: Option<MacosConfig>,
    pub ios: Option<IosConfig>,
}

impl Config {
    pub fn load() -> Result<Self, figment::Error> {
        let base_dir = Self::config_dir();
        
        Figment::new()
            .merge(Toml::file(base_dir.join("default.toml")))
            .merge(Toml::file(base_dir.join("local.toml")).nested())
            .merge(Env::prefixed("APP_").global())
            .extract()
    }
    
    fn config_dir() -> PathBuf {
        #[cfg(target_os = "windows")]
        return dirs::data_dir().unwrap().join("App");
        
        #[cfg(target_os = "linux")]
        return dirs::config_dir().unwrap().join("app");
        
        #[cfg(target_os = "android")]
        return PathBuf::from("/data/data/com.example.app/files");
        
        #[cfg(target_os = "macos")]
        return dirs::home_dir().unwrap().join("Library/Application Support/app");
        
        #[cfg(target_os = "ios")]
        return dirs::document_dir().unwrap().join("app");
    }
    
    pub fn resolve_data_dir(&self) -> PathBuf {
        let template = &self.core.data_dir;
        let resolved = template
            .replace("{platform_data_dir}", &Self::config_dir().to_string_lossy())
            .replace("{home}", &dirs::home_dir().unwrap().to_string_lossy());
        PathBuf::from(resolved)
    }
}
```

## Testing Cross-Platform Code

```yaml
# .github/workflows/cross-platform.yml
name: Cross-Platform Build & Test

on: [push, pull_request]

jobs:
  windows:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4
      - name: Setup Rust
        uses: dtolnay/rust-toolchain@stable
      - name: Setup xmake
        uses: xmake-io/xmake-action@v1
      - name: Build Windows
        run: xmake f -p windows -m release && xmake build app-windows
      - name: Test Windows
        run: xmake run app-windows --test

  linux:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Setup Rust
        uses: dtolnay/rust-toolchain@stable
      - name: Install deps
        run: sudo apt-get update && sudo apt-get install -y libgtk-4-dev libadwaita-1-dev
      - name: Setup xmake
        uses: xmake-io/xmake-action@v1
      - name: Build Linux
        run: xmake f -p linux -m release && xmake build app-linux
      - name: Test Linux
        run: xmake run app-linux --test

  android:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Setup Rust
        uses: dtolnay/rust-toolchain@stable
        with:
          targets: aarch64-linux-android
      - name: Setup Android NDK
        uses: android-actions/setup-android@v2
        with:
          ndk-version: r27c
      - name: Setup xmake
        uses: xmake-io/xmake-action@v1
      - name: Build Android
        run: xmake f -p android --toolchain=android-arm64 -m release && xmake build app-android
      - name: Test Android
        run: |
          emulator -avd test -no-window -no-audio -no-boot-anim &
          adb wait-for-device
          adb push $(xmake output -p android app-android)/libcore_jni.so /data/local/tmp/
          adb shell /data/local/tmp/libcore_jni.so --test

  macos:
    runs-on: macos-latest
    steps:
      - uses: actions/checkout@v4
      - name: Setup Rust
        uses: dtolnay/rust-toolchain@stable
      - name: Setup xmake
        uses: xmake-io/xmake-action@v1
      - name: Build macOS
        run: xmake f -p macosx -m release && xmake build app-macos
      - name: Test macOS
        run: xmake run app-macos --test
```

## Platform-Specific Gotchas

| Area | Windows | Linux | Android |
|------|---------|-------|---------|
| File Paths | `\` separator, drive letters | `/` separator, no drives | `/` separator, scoped storage |
| Line Endings | CRLF | LF | LF |
| File Locking | Mandatory | Advisory (fcntl) | Advisory |
| Thread Names | `SetThreadDescription` | `pthread_setname_np` | `pthread_setname_np` |
| Dynamic Libs | `.dll` | `.so` | `.so` (JNI) |
| App Data | `%APPDATA%` | `~/.config`/`~/.local/share` | `/data/data/pkg/files` |
| UI Thread | STA (Single Threaded Apartment) | Main loop (GTK/Qt) | Main thread (Looper) |
| Permissions | Manifest + UAC | File perms + capabilities | Manifest + runtime perms |
| Crash Dumps | WER / Minidump | coredumpctl / systemd | Tombstone / logcat |
| Packaging | MSIX / EXE | Flatpak / AppImage / deb/rpm | AAB / APK |

## Migration Strategy for Existing Codebases

1. **Identify Platform-Specific Code**
   ```bash
   # Find platform-dependent code
   grep -r "#ifdef _WIN32\|#ifdef __linux__\|#ifdef __ANDROID__" src/
   grep -r "System.IO\|java.io\|android\." src/
   ```

2. **Extract to Platform Abstraction Layer**
   - Create `platform/` directory per platform
   - Define common traits/interfaces in `core/platform/`
   - Implement per platform

3. **Add Build System Support**
   - Add xmake/CMake targets per platform
   - Configure cross-compilation toolchains
   - Set up CI for all targets

4. **Incremental Migration**
   - Migrate one subsystem at a time
   - Keep old code behind feature flags
   - Test on each platform after each migration

5. **Validate Compatibility**
   - Run integration tests on all platforms
   - Test edge cases: paths, permissions, networking
   - Verify binary compatibility across versions