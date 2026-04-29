# Agent Notes: Lynx Explorer (Harmony) Node-API Addons

See `explorer/AGENTS.md` for the general Node-API addon rules.
See `explorer/docs/lynx-node-api.md` for the shared capability model.

Harmony-specific packaging:
- Package `lib<addon>.so` into the HAP native libs so it is available on the default loader search paths.
- Put the prebuilt addon under:
  `explorer/harmony/lynx_explorer/src/main/cpp/napi_addons/<abi>/`
- All regular files under the current ABI directory are copied into the HAP native libs output automatically.
