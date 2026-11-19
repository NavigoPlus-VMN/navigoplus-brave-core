/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "components/policy/core/common/configuration_policy_provider.h"

namespace brave_policy {
std::unique_ptr<policy::ConfigurationPolicyProvider>
CreateBraveProfilePolicyProvider();
// NavigoPlus: built-in profile policies (uBlock Origin Lite force-install and
// its Yahoo exception); see
// brave/components/brave_policy/navigoplus_policy_provider.h.
std::unique_ptr<policy::ConfigurationPolicyProvider>
CreateNavigoPlusPolicyProvider();
}  // namespace brave_policy

// Create and Init the Brave Profile Policy Provider which is used
// for Brave Origin and other Brave specific policies.
// We do not need to define a patch for Shutdown since anything in
// wrapped_policy_providers_ will automatically call Shutdown.
//
// NavigoPlus: the NavigoPlus provider is added here, per profile, because
// ExtensionInstallForcelist and extension managed settings are profile
// policies. A provider added only to ChromeBrowserPolicyConnector feeds the
// browser-wide (local state) policy service; profiles take just a fixed set of
// browser-level providers (platform, cloud, command line, local test), so such
// a provider never reaches them -- which is why the first attempt installed
// nothing.
#define BRAVE_PROFILE_POLICY_CONNECTOR_INIT                                 \
  auto provider = brave_policy::CreateBraveProfilePolicyProvider();         \
  brave_profile_policy_provider_ = provider.get();                          \
  policy_providers_.push_back(provider.get());                              \
  provider->Init(schema_registry);                                          \
  wrapped_policy_providers_.push_back(std::move(provider));                 \
  auto navigoplus_provider = brave_policy::CreateNavigoPlusPolicyProvider(); \
  policy_providers_.push_back(navigoplus_provider.get());                   \
  navigoplus_provider->Init(schema_registry);                               \
  wrapped_policy_providers_.push_back(std::move(navigoplus_provider));

#include <chrome/browser/policy/profile_policy_connector.cc>  // IWYU pragma: export

namespace policy {
raw_ptr<policy::ConfigurationPolicyProvider>
ProfilePolicyConnector::GetBraveProfilePolicyProvider() {
  return brave_profile_policy_provider_;
}
}  // namespace policy

#undef BRAVE_PROFILE_POLICY_CONNECTOR_INIT
