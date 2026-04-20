// Copyright 2026 The Lynx Authors. All rights reserved.
// Licensed under the Apache License Version 2.0 that can be found in the
// LICENSE file in the root directory of this source tree.

#include "clay/shell/platform/windows/overlay_view_manager_service.h"

#include <memory>

#include "clay/shell/platform/windows/flutter_windows_engine.h"

namespace clay {

OverlayViewManager::OverlayViewManager(FlutterWindowsEngine* engine)
    : engine_(engine) {}

OverlayViewController* OverlayViewManager::CreateView(
    int64_t overlay_id, OverlayWindowType type,
    const OverlayWindowCreationRequest& request, HWND parent_handle) {
  std::lock_guard<std::mutex> locker(mutex_);
  active_views_[overlay_id] = std::make_unique<OverlayViewController>(
      engine_, type, request.preferred_size, parent_handle, L"ClayOverlayView");
  auto* view = active_views_[overlay_id].get();
  HWND window_handle = view->GetWindowHandle();
  if (IsWindowVisible(window_handle)) {
    ShowWindow(window_handle, SW_HIDE);
  }
  return view;
}

void OverlayViewManager::RemoveView(int64_t overlay_id) {
  std::lock_guard<std::mutex> locker(mutex_);
  if (active_views_.find(overlay_id) != active_views_.end()) {
    active_views_.erase(overlay_id);
  }
}

OverlayViewController* OverlayViewManager::GetView(int64_t overlay_id) {
  std::lock_guard<std::mutex> locker(mutex_);
  if (active_views_.find(overlay_id) != active_views_.end()) {
    return active_views_[overlay_id].get();
  }
  return nullptr;
}

OverlayViewManagerService::OverlayViewManagerService(
    FlutterWindowsEngine* engine)
    : engine_(engine),
      overlay_window_manager_(std::make_unique<OverlayViewManager>(engine)) {}

FlutterWindowsEngine* OverlayViewManagerService::GetEngine() { return engine_; }

OverlayViewManager* OverlayViewManagerService::GetOverlayWindowManager() {
  return overlay_window_manager_.get();
}

}  // namespace clay
