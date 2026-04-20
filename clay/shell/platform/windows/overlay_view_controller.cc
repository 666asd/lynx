// Copyright 2026 The Lynx Authors. All rights reserved.
// Licensed under the Apache License Version 2.0 that can be found in the
// LICENSE file in the root directory of this source tree.

#include "clay/shell/platform/windows/overlay_view_controller.h"

#include <utility>

#include "clay/shell/platform/windows/overlay_windows_view.h"

namespace clay {

OverlayViewController::OverlayViewController(
    FlutterWindowsEngine* engine, OverlayWindowType type,
    const OverlayWindowSizeRequest& preferred_size, HWND parent,
    const std::wstring& title)
    : engine_(engine) {
  if (type == OverlayWindowType::kChild) {
    std::unique_ptr<WindowBindingHandler> window_wrapper =
        std::make_unique<FlutterWindow>(parent, CW_USEDEFAULT, CW_USEDEFAULT,
                                        preferred_size.preferred_view_width,
                                        preferred_size.preferred_view_height);
    child_view_ = engine_->CreateOverlayView(std::move(window_wrapper));
    flutter_view_ = child_view_.get();
  }
  type_ = type;
}

FlutterViewId OverlayViewController::view_id() {
  if (!flutter_view_) {
    return kImplicitViewId;
  }
  return flutter_view_->view_id();
}

HWND OverlayViewController::GetWindowHandle() {
  if (!flutter_view_) {
    return nullptr;
  }
  return flutter_view_->GetWindowHandle();
}

OverlayWindowType OverlayViewController::GetType() { return type_; }

FlutterWindowsView* OverlayViewController::GetView() { return flutter_view_; }

void OverlayViewController::UpdatePosition(int left, int top, int width,
                                           int height) {
  if (child_view_) {
    SetWindowPos(child_view_->GetWindowHandle(), NULL, left, top, width, height,
                 SWP_NOZORDER);
  }
}

}  // namespace clay
