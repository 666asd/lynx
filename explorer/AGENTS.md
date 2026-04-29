# Agent Notes: Lynx Explorer Node-API Addons

Lynx provides an experimental capability for loading Node-API addons at runtime. The open-source Explorer apps include a sample module named `LynxNodeAPIModule` to demonstrate one host-side integration pattern.

See `explorer/docs/lynx-node-api.md` for the shared capability model, SDK prerequisites, sample module entry points, and addon authoring guidance.

## Addon Packaging

The loader uses `dlopen()` and expects the addon to be available as a native shared library at runtime.

- Android: package as `lib<addon>.so` via `jniLibs/<abi>/`
- iOS: embed as `<addon>.node` (or `<addon>.framework/<addon>`) and use "Embed & Sign" so it is placed under `<App>.app/Frameworks/`
- Harmony: package as `lib<addon>.so` so it is available in HAP native libs

## Resolution Rules

`requireNodeAddon("<addon>")` tries common library name candidates (platform-dependent) and then resolves the addon init symbol `napi_register_module_v1`.
