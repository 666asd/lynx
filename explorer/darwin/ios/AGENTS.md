# Agent Notes: Lynx Explorer (iOS) Node-API Addons

See `explorer/AGENTS.md` for the general Node-API addon rules.
See `explorer/docs/lynx-node-api.md` for the shared capability model.

iOS-specific packaging:
- Embed `<addon>.node` into the app target with "Embed & Sign" so it ends up at `<App>.app/Frameworks/<addon>.node`
