/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_COMPONENTS_BRAVE_POLICY_NAVIGOPLUS_POLICY_PROVIDER_H_
#define BRAVE_COMPONENTS_BRAVE_POLICY_NAVIGOPLUS_POLICY_PROVIDER_H_

#include <memory>
#include <string>
#include <vector>

#include "base/memory/weak_ptr.h"
#include "components/policy/core/common/configuration_policy_provider.h"
#include "components/policy/core/common/policy_bundle.h"
#include "components/policy/core/common/policy_types.h"

namespace brave_policy {

// NavigoPlus: a fixed, built-in set of browser policies.
//
// Brave's own component server is unusable for this fork (it requires Brave's
// production service key), so the ad-block filter lists it would deliver never
// arrive and Brave Shields blocks nothing. This provider instead force-installs
// uBlock Origin Lite from the Chrome Web Store -- it updates itself from there,
// which matters for YouTube, whose ad delivery changes frequently -- and
// configures it through its managed settings:
//   - noFiltering: the sites with no protection (VMN's sites, the Yahoo ad
//     domains and, since 158.1.100.2, the partner allowlist's domains), the same
//     sites that get BraveShieldsDisabledForUrls for Brave Shields;
//   - disableFirstRunPage: no uBlock welcome tab on users' first launch.
//
// Policies are set from POLICY_SOURCE_BRAVE, which Brave's ShouldDisplayManagedUi
// override (chromium_src/chrome/browser/ui/managed_ui.cc) treats as not making
// the browser "managed by your organization". That source also maps to
// PolicyPriorityBrowser::kBravePriority, the lowest priority, so a real
// enterprise policy on the same key overrides it.
//
// The provider is created per profile, in BRAVE_PROFILE_POLICY_CONNECTOR_INIT
// (chromium_src/chrome/browser/policy/profile_policy_connector.cc), because
// ExtensionInstallForcelist and extension managed settings are profile
// policies; a browser-level provider never reaches profiles.
//
// Registry-based policy (HKCU\Software\Policies) is deliberately not used:
// standard users have read-only access there, and the installer runs without
// admin rights.
class NavigoPlusPolicyProvider : public policy::ConfigurationPolicyProvider {
 public:
  NavigoPlusPolicyProvider();
  NavigoPlusPolicyProvider(const NavigoPlusPolicyProvider&) = delete;
  NavigoPlusPolicyProvider& operator=(const NavigoPlusPolicyProvider&) = delete;
  ~NavigoPlusPolicyProvider() override;

  // policy::ConfigurationPolicyProvider:
  void Init(policy::SchemaRegistry* registry) override;
  void RefreshPolicies(policy::PolicyFetchReason reason) override;
  bool IsFirstPolicyLoadComplete(policy::PolicyDomain domain) const override;
  void OnSchemaRegistryUpdated(bool has_new_schemas) override;

 private:
  // 158.1.100.2: the partner allowlist's domains (read in the background from
  // the data file next to chrome.dll) are sites with no protection too.
  static policy::PolicyBundle LoadPolicies(
      const std::vector<std::string>& partner_domains);
  void OnPartnerDomainsRead(std::vector<std::string> domains);

  bool first_policies_loaded_ = false;
  bool partner_domains_read_ = false;
  std::vector<std::string> partner_domains_;
  base::WeakPtrFactory<NavigoPlusPolicyProvider> weak_factory_{this};
};

std::unique_ptr<policy::ConfigurationPolicyProvider>
CreateNavigoPlusPolicyProvider();

}  // namespace brave_policy

#endif  // BRAVE_COMPONENTS_BRAVE_POLICY_NAVIGOPLUS_POLICY_PROVIDER_H_
