# Lynx Node-API Addons

Lynx provides experimental runtime integration points that allow a host application to expose Node-API addons to Lynx pages. The open-source Explorer apps include a sample module named `LynxNodeAPIModule` and a sample native loader to demonstrate one host-side integration pattern for this capability.

## Experimental Capability

Lynx itself does not prescribe a single addon loader implementation. In the open-source Explorer sample, the host-side integration is implemented by `LynxNodeAPIModule` together with the shared native loader in `explorer/cpp/LynxNodeAPI.cc`.

What belongs to the Lynx-side integration foundation:

- a host can obtain a runtime-specific `napi_env`
- a host can expose one or more modules to Lynx pages
- a host can choose to wire a Node-API addon loader into that module boundary

What remains host-defined in an integration:

- the page-facing module name, such as `LynxNodeAPI`
- the page-facing method name, such as `requireNodeAddon()`
- how the addon binary is located and loaded, such as `dlopen()`
- which exported symbol is used for addon initialization
- where addon exports are published in JS, such as `__lynx_node_addon_exports__`

In this sample implementation:

1. A Lynx page requests an addon by name.
2. The host-side sample loader resolves a platform-specific dynamic library candidate.
3. The sample loader opens the library with `dlopen()`.
4. The addon is initialized through the standard Node-API registration entry `napi_register_module_v1`.
5. The sample loader publishes the addon exports on the JS global object under `__lynx_node_addon_exports__`.

This capability and the example integration remain experimental. Library naming, packaging rules, and host integration details may continue to evolve.

## Integration Prerequisites

To integrate this capability into a host app, use a Lynx 3.9.x SDK baseline.

Platform-specific runtime dependencies:

- Android: integrate a PrimJS 3.9.x runtime and package the matching `libnapi_adapter.so`
- Harmony: integrate a PrimJS 3.9.x runtime and package the matching `libnapi_adapter.so`
- iOS: integrate a PrimJS 3.9.x runtime and add the latest compatible `LynxWeakNodeAPI`

Additional iOS runtime requirement:

- iOS must install the PrimJS to `LynxWeakNodeAPI` bridge once during app startup before the Explorer environment is used

The current open-source Explorer examples implement these prerequisites here:

- Android PrimJS runtime dependency: [platform/android/lynx_android/build.gradle](../../platform/android/lynx_android/build.gradle)
- Harmony PrimJS runtime dependency: [explorer/harmony/oh-package.json5](../harmony/oh-package.json5)
- iOS PrimJS and `LynxWeakNodeAPI` dependencies: [explorer/darwin/ios/lynx_explorer/Podfile](../darwin/ios/lynx_explorer/Podfile)
- iOS runtime bridge installation: [explorer/darwin/ios/lynx_explorer/LynxExplorer/AppDelegate.mm](../darwin/ios/lynx_explorer/LynxExplorer/AppDelegate.mm)

## Explorer Sample Module

Explorer is an example host for this capability. `LynxNodeAPIModule` is sample integration code, not the capability definition itself.

The sample module demonstrates how a host app can:

- accept a page request to load an addon
- bridge the request from the platform UI/runtime layer to native code
- bind a runtime-specific `napi_env`
- invoke the shared addon loader
- expose the resulting exports back to the page JS environment

### Page-side Usage

The sample module exposes a single host method:

- `requireNodeAddon(addonName)`

The `addonName` value should match the library basename without:

- the `lib` prefix on platforms that use it
- the file extension such as `.so` or `.node`

Examples:

- Android shared library: `libsample.so` -> `requireNodeAddon("sample")`
- Harmony shared library: `libsample.so` -> `requireNodeAddon("sample")`
- iOS embedded module: `sample.node` -> `requireNodeAddon("sample")`

### Enabling It For A Page

In the current Explorer samples, the Node-API example integration is only enabled when the page URL query includes `enable_napi_addon=1` (or `enable_napi_addon=true`).

Example:

- `file://lynx?local://homepage.lynx.bundle?enable_napi_addon=1`

### Shared Loader Files

The shared native loader used by Explorer lives in:

- [explorer/cpp/LynxNodeAPI.h](../cpp/LynxNodeAPI.h)
- [explorer/cpp/LynxNodeAPI.cc](../cpp/LynxNodeAPI.cc)

### Android Example Files

Android registers the sample module and binds the runtime env through these files:

- [explorer/android/lynx_explorer/src/main/java/com/lynx/explorer/modules/LynxNodeAPIModule.java](../android/lynx_explorer/src/main/java/com/lynx/explorer/modules/LynxNodeAPIModule.java)
- [explorer/android/lynx_explorer/src/main/java/com/lynx/explorer/modules/LynxModuleAdapter.java](../android/lynx_explorer/src/main/java/com/lynx/explorer/modules/LynxModuleAdapter.java)
- [explorer/android/lynx_explorer/src/main/java/com/lynx/explorer/LynxViewShellActivity.java](../android/lynx_explorer/src/main/java/com/lynx/explorer/LynxViewShellActivity.java)

### iOS Example Files

iOS registers the sample module, installs the runtime bridge, and binds `napi_env` through these files:

- [explorer/darwin/ios/lynx_explorer/LynxExplorer/AppDelegate.mm](../darwin/ios/lynx_explorer/LynxExplorer/AppDelegate.mm)
- [explorer/darwin/ios/lynx_explorer/LynxExplorer/modules/LynxNodeAPIModule.h](../darwin/ios/lynx_explorer/LynxExplorer/modules/LynxNodeAPIModule.h)
- [explorer/darwin/ios/lynx_explorer/LynxExplorer/modules/LynxNodeAPIModule.mm](../darwin/ios/lynx_explorer/LynxExplorer/modules/LynxNodeAPIModule.mm)
- [explorer/darwin/ios/lynx_explorer/LynxExplorer/modules/LynxNodeAPILifecycleListener.mm](../darwin/ios/lynx_explorer/LynxExplorer/modules/LynxNodeAPILifecycleListener.mm)
- [explorer/darwin/ios/lynx_explorer/LynxExplorer/LynxViewShellViewController.m](../darwin/ios/lynx_explorer/LynxExplorer/LynxViewShellViewController.m)

### Harmony Example Files

Harmony registers the sample module, manages the sendable token, and bridges into native code through these files:

- [explorer/harmony/lynx_explorer/src/main/ets/module/LynxNodeAPIModule.ets](../harmony/lynx_explorer/src/main/ets/module/LynxNodeAPIModule.ets)
- [explorer/harmony/lynx_explorer/src/main/ets/pages/Lynx.ets](../harmony/lynx_explorer/src/main/ets/pages/Lynx.ets)
- [explorer/harmony/lynx_explorer/src/main/cpp/lynx_node_api_napi.cpp](../harmony/lynx_explorer/src/main/cpp/lynx_node_api_napi.cpp)
- [explorer/harmony/lynx_explorer/src/main/cpp/CMakeLists.txt](../harmony/lynx_explorer/src/main/cpp/CMakeLists.txt)

## Platform Integration

How the addon itself is bundled remains platform-specific. Use the platform guides for the exact integration steps:

- Android packaging and ABI notes: [explorer/android/README.md](../android/README.md)
- iOS embedding and signing: [explorer/darwin/ios/README.md](../darwin/ios/README.md)
- Harmony packaging and DevEco notes: [explorer/harmony/README.md](../harmony/README.md)

## Building Addons

If you are authoring a Node-API addon for Lynx, use the latest `@lynx-js/weak-node-api` and follow its documentation for headers, registration macros, exported symbols, and build setup.

The open-source Explorer documentation only covers how to integrate a built addon into each host app. It is not the canonical guide for authoring the addon binary itself.

## Notes for Maintainers

When updating Explorer examples or documentation:

- keep the capability description platform-agnostic in this document
- keep SDK/runtime prerequisites in this entry document
- keep concrete build, IDE, and packaging steps in the platform README files
- avoid hard-coding temporary test addon names in open-source documentation
- keep open-source paths relative to the published repository layout
