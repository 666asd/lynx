// Copyright 2026 The Lynx Authors. All rights reserved.
// Licensed under the Apache License Version 2.0 that can be found in the
// LICENSE file in the root directory of this source tree.
package com.lynx.explorer.modules;

import com.lynx.jsbridge.LynxContextModule;
import com.lynx.jsbridge.LynxMethod;
import com.lynx.tasm.behavior.LynxContext;
import java.util.WeakHashMap;

public class LynxNodeAPIModule extends LynxContextModule {
  static {
    try {
      System.loadLibrary("lynx_napi_addon_loader");
    } catch (UnsatisfiedLinkError e) {
      e.printStackTrace();
    }
  }

  private static final WeakHashMap<LynxContext, Long> sEnvMap = new WeakHashMap<>();

  public LynxNodeAPIModule(LynxContext context, Object param) {
    super(context, param);
  }

  public static void putEnv(LynxContext token, long napiEnv) {
    sEnvMap.put(token, napiEnv);
  }

  public static void removeEnv(LynxContext token) {
    sEnvMap.remove(token);
  }

  @LynxMethod
  public void requireNodeAddon(String addonName) {
    if (mLynxContext != null) {
      Long napiEnv = sEnvMap.get(mLynxContext);
      if (napiEnv != null && napiEnv != 0) {
        nativeRequireNodeAddon(napiEnv, addonName);
      }
    }
  }

  private native void nativeRequireNodeAddon(long napiEnv, String addonName);
}
