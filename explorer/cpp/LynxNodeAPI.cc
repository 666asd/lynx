// Copyright 2026 The Lynx Authors. All rights reserved.
// Licensed under the Apache License Version 2.0 that can be found in the
// LICENSE file in the root directory of this source tree.
//
// Portions of this file are derived from react-native-node-api:
// https://github.com/callstackincubator/react-native-node-api
// Copyright (c) 2023 Callstack
// Licensed under the MIT License.

#include "LynxNodeAPI.h"

#if defined(__APPLE__) || defined(__ANDROID__) || defined(__OHOS__)
#include <dlfcn.h>
#include <stdio.h>
#endif

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#if defined(__APPLE__)

#include <LynxWeakNodeAPI/headers/node_api.h>
#ifdef USE_WEAK_SUFFIX_NAPI
#include <LynxWeakNodeAPI/headers/weak_napi_defines.h>
#endif

#else

#include "third_party/weak-node-api/headers/node_api.h"
#ifdef USE_WEAK_SUFFIX_NAPI
#include "third_party/weak-node-api/headers/weak_napi_defines.h"
#endif
#endif

namespace lynx {
namespace explorer {

namespace {

static bool EndsWith(const std::string& s, const char* suffix) {
  const size_t s_len = s.size();
  const size_t suf_len = std::strlen(suffix);
  if (suf_len > s_len) return false;
  return s.compare(s_len - suf_len, suf_len, suffix) == 0;
}

static bool StartsWith(const std::string& s, const char* prefix) {
  const size_t pre_len = std::strlen(prefix);
  if (pre_len > s.size()) return false;
  return s.compare(0, pre_len, prefix) == 0;
}

static bool ContainsPathSeparator(const std::string& s) {
  return s.find('/') != std::string::npos;
}

static void AddUnique(std::vector<std::string>& out, std::string v) {
  if (v.empty()) return;
  if (std::find(out.begin(), out.end(), v) != out.end()) return;
  out.emplace_back(std::move(v));
}

static std::vector<std::string> BuildAddonCandidates(
    const std::string& library_name) {
  std::vector<std::string> candidates;

  // 1) Try caller-provided name/path first. If it's a bare name we still try it
  // as-is because Android/ELF loaders can resolve from default search paths.
  AddUnique(candidates, library_name);

  const bool has_path =
      ContainsPathSeparator(library_name) || StartsWith(library_name, "@");
  const bool has_ext =
      EndsWith(library_name, ".node") || EndsWith(library_name, ".so") ||
      EndsWith(library_name, ".dylib") || EndsWith(library_name, ".framework");

  if (has_path) {
    // If user provides a path without extension, allow common suffixes.
    if (!has_ext) {
      AddUnique(candidates, library_name + ".node");
      AddUnique(candidates, library_name + ".so");
      AddUnique(candidates, library_name + ".dylib");
    }
    return candidates;
  }

#if defined(__APPLE__)
  // iOS/macOS: prefer @rpath lookups because code-bearing dylibs/bundles are
  // typically embedded under the app's Frameworks directory and resolved via
  // rpath.
  //
  // Supported layouts:
  // - <App>.app/Frameworks/<name>.node  (dlopen("@rpath/<name>.node"))
  // - <App>.app/Frameworks/<name>.framework/<name>
  const std::string name = library_name;
  const bool is_framework_layout =
      EndsWith(name, ".framework") ||
      name.find(".framework/") != std::string::npos;
  (void)is_framework_layout;

  if (!EndsWith(name, ".node")) {
    AddUnique(candidates, "@rpath/" + name + ".node");
  }
  AddUnique(candidates, "@rpath/" + name + ".framework/" + name);

  // Fallbacks (work in some dev setups / relative cwd). Keep last.
  if (!EndsWith(name, ".node")) {
    AddUnique(candidates, name + ".node");
  }
  AddUnique(candidates, name + ".framework/" + name);
#elif defined(__ANDROID__) || defined(__OHOS__)
  // Android/Harmony: native libraries are typically extracted to the app's
  // native library directory. dlopen() can resolve by soname ("libxxx.so")
  // without an absolute path.
  const std::string name = library_name;

  const bool has_lib_prefix = StartsWith(name, "lib");

  // If caller passed ".node", also try the ".so" variant (packagers may
  // rename).
  if (EndsWith(name, ".node")) {
    AddUnique(candidates, name.substr(0, name.size() - 5) + ".so");
  }
  if (!has_ext) {
    if (has_lib_prefix) {
      AddUnique(candidates, name + ".so");
      AddUnique(candidates, name + ".node");
    } else {
      AddUnique(candidates, "lib" + name + ".so");
      AddUnique(candidates, "lib" + name + ".node");
    }
  }
#endif

  return candidates;
}

}  // namespace

void LynxNodeAPI::PutEnvByToken(uint64_t token_id, void* napi_env_ptr) {
  std::lock_guard<std::mutex> lock(env_mutex_);
  if (token_id == 0 || napi_env_ptr == nullptr) {
    tokenEnvMap_.erase(token_id);
    return;
  }
  tokenEnvMap_[token_id] = napi_env_ptr;
}

void LynxNodeAPI::RemoveEnvByToken(uint64_t token_id) {
  std::lock_guard<std::mutex> lock(env_mutex_);
  tokenEnvMap_.erase(token_id);
}

void LynxNodeAPI::RequireNodeAddonByToken(uint64_t token_id,
                                          const std::string& addon_name) {
  void* env_ptr = nullptr;
  {
    std::lock_guard<std::mutex> lock(env_mutex_);
    auto it = tokenEnvMap_.find(token_id);
    if (it == tokenEnvMap_.end()) {
      return;
    }
    env_ptr = it->second;
  }
  if (env_ptr == nullptr) {
    return;
  }
  RequireNodeAddon(env_ptr, addon_name);
}

#if defined(__APPLE__) || defined(__ANDROID__) || defined(__OHOS__)
struct PosixLoader {
  using Module = void*;
  using Symbol = void*;

  static Module loadLibrary(const char* filePath) {
    Module result = dlopen(filePath, RTLD_NOW | RTLD_LOCAL);
    return result;
  }

  static Symbol getSymbol(Module library, const char* name) {
    Symbol result = dlsym(library, name);
    return result;
  }

  static void unloadLibrary(Module library) {
    if (NULL != library) {
      dlclose(library);
    }
  }
};
#endif

void LynxNodeAPI::RequireNodeAddon(void* napi_env_ptr,
                                   const std::string& addon_name) {
  if (napi_env_ptr == nullptr) {
    return;
  }

  NodeAddon addon;
  {
    std::lock_guard<std::mutex> lock(env_mutex_);

    auto [it, inserted] = nodeAddons_.emplace(addon_name, NodeAddon());
    NodeAddon& cached_addon = it->second;

    if (inserted) {
      if (!LoadNodeAddon(cached_addon, addon_name)) {
        nodeAddons_.erase(it);
        return;  // Load failed
      }
    }

    addon = cached_addon;
  }

  InitializeNodeModule(napi_env_ptr, addon);
}

bool LynxNodeAPI::LoadNodeAddon(NodeAddon& addon,
                                const std::string& libraryName) const {
  using LoaderPolicy = PosixLoader;
  LoaderPolicy::Symbol initFn = NULL;

#if defined(__APPLE__) || defined(__ANDROID__) || defined(__OHOS__)
  const std::vector<std::string> candidates = BuildAddonCandidates(libraryName);

  const char* last_error = nullptr;
  for (const auto& path : candidates) {
    // Clear any previous dl error.
    (void)dlerror();

    LoaderPolicy::Module library = LoaderPolicy::loadLibrary(path.c_str());
    if (library == nullptr) {
      last_error = dlerror();
      continue;
    }

    addon.moduleHandle = library;
    addon.generatedName = libraryName;  // key under __lynx_node_addon_exports__

    initFn = LoaderPolicy::getSymbol(library, "napi_register_module_v1");
    if (initFn != nullptr) {
      addon.init = initFn;
      return true;
    }

    // Loaded but missing expected symbol, unload and continue.
    LoaderPolicy::unloadLibrary(library);
    addon.moduleHandle = nullptr;
    addon.init = nullptr;

    last_error = dlerror();
  }

  if (last_error != nullptr) {
    fprintf(stderr,
            "Failed to load Node Addon '%s'. Last dlopen/dlsym error: %s\n",
            libraryName.c_str(), last_error);
  }
  return false;
#else
  (void)addon;
  (void)libraryName;
  return false;
#endif
}

bool LynxNodeAPI::InitializeNodeModule(void* env_ptr, NodeAddon& addon) {
  if (addon.moduleHandle == nullptr || addon.init == nullptr) return false;
  if (env_ptr == nullptr) return false;

  napi_env env = reinterpret_cast<napi_env>(env_ptr);
  napi_status status = napi_ok;

  napi_value exports;
  status = napi_create_object(env, &exports);
  if (status != napi_ok) return false;

  // Call the addon init function to populate the "exports" object
  auto init = reinterpret_cast<napi_addon_register_func>(addon.init);
  exports = init(env, exports);

  napi_value global;
  napi_get_global(env, &global);

  napi_value exports_obj;
  status = napi_get_named_property(env, global, "__lynx_node_addon_exports__",
                                   &exports_obj);

  napi_valuetype type;
  if (status != napi_ok) {
    type = napi_undefined;
  } else {
    napi_typeof(env, exports_obj, &type);
  }
  if (type == napi_undefined || type == napi_null) {
    status = napi_create_object(env, &exports_obj);
    if (status != napi_ok) return false;
    status = napi_set_named_property(env, global, "__lynx_node_addon_exports__",
                                     exports_obj);
    if (status != napi_ok) return false;
  }

  status = napi_set_named_property(env, exports_obj,
                                   addon.generatedName.c_str(), exports);
  return status == napi_ok;
}

}  // namespace explorer
}  // namespace lynx
