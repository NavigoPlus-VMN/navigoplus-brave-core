/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_origin/brave_origin_utils.h"

#include "base/feature_list.h"
#include "base/logging.h"
#include "base/strings/strcat.h"
#include "brave/components/brave_origin/brave_origin_policy_info.h"
#include "brave/components/brave_origin/brave_origin_policy_manager.h"
#include "brave/components/brave_origin/features.h"

namespace brave_origin {

bool IsBraveOriginFeatureEnabled() {
  // NavigoPlus (owner request, 2026-11-28): Brave Origin (Brave's paid edition) is never on,
  // even if someone enables the "brave-origin" flag: no Origin section with "Buy now" on the
  // System settings page, no Origin settings page or sign-up screen. Everything Origin-related
  // (IsBraveOriginPurchased, the policy providers, the settings handler) goes through here.
  if (/* NavigoPlus: Origin off */ (true)) {
    return false;
  }
  return base::FeatureList::IsEnabled(features::kBraveOrigin);
}

bool IsBraveOriginPurchased() {
  if (!IsBraveOriginFeatureEnabled()) {
    return false;
  }
  auto* manager = BraveOriginPolicyManager::GetInstance();
  return manager->IsInitialized() && manager->IsPurchased();
}

std::string GetBraveOriginPrefKey(std::string_view policy_key,
                                  std::optional<std::string_view> profile_id) {
  if (!profile_id.has_value()) {
    return std::string(policy_key);
  }

  // For profile prefs, use profile_id.policy_key format
  CHECK(!profile_id.value().empty());
  return base::StrCat({profile_id.value(), ".", policy_key});
}

}  // namespace brave_origin
