# Agent Notes: Lynx Explorer (Android) Node-API Addons

See `explorer/AGENTS.md` for the general Node-API addon rules.
See `explorer/docs/lynx-node-api.md` for the shared capability model.

Android-specific packaging:
- Place `lib<addon>.so` under `explorer/android/lynx_explorer/src/main/jniLibs/<abi>/`
- If only some ABIs are available, configure `abiList` in `explorer/android/gradle.properties`
