// Copyright 2026 The Lynx Authors. All rights reserved.
// Licensed under the Apache License Version 2.0 that can be found in the
// LICENSE file in the root directory of this source tree.

#ifndef CORE_RENDERER_CSS_NG_SUPPORTS_SUPPORTS_EVALUATOR_H_
#define CORE_RENDERER_CSS_NG_SUPPORTS_SUPPORTS_EVALUATOR_H_

#include <cstdint>

#include "core/renderer/css/ng/supports/supports_condition.h"

namespace lynx {
namespace css {

class SupportsEvaluator {
 public:
  SupportsEvaluator();
  explicit SupportsEvaluator(uint32_t engine_version)
      : engine_version_(engine_version) {}

  bool Eval(const SupportsConditionNode& node) const;
  bool Eval(const SupportsConditionNode* node) const {
    return node && Eval(*node);
  }

 private:
  bool EvalDeclaration(const SupportsDeclNode& node) const;
  bool EvalEngineVersion(const SupportsEngineVersionNode& node) const;

  uint32_t engine_version_;
};

}  // namespace css
}  // namespace lynx

#endif  // CORE_RENDERER_CSS_NG_SUPPORTS_SUPPORTS_EVALUATOR_H_
