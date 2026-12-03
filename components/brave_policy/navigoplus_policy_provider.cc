/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_policy/navigoplus_policy_provider.h"

#include <string>
#include <utility>

#include "base/strings/strcat.h"
#include "base/values.h"
#include "components/policy/core/common/policy_map.h"
#include "components/policy/core/common/policy_namespace.h"
#include "components/policy/core/common/schema_map.h"

namespace brave_policy {

namespace {

// uBlock Origin Lite on the Chrome Web Store.
constexpr char kUBlockOriginLiteId[] = "ddkjiahejlhfcafbddmgiahcphecmpfh";

// Chrome Web Store update service. Force-installed extensions are downloaded
// and kept up to date from here (NavigoPlus already sends Web Store traffic to
// Google rather than Brave's proxy -- see brave_extensions_client.cc).
constexpr char kWebStoreUpdateUrl[] =
    "https://clients2.google.com/service/update2/crx";

// NavigoPlus: sites with no protection at all (VMN's list, 2026-11-25; www. and
// bare forms of each domain both listed, VMN's decision 2026-11-25). Both
// blockers have to be told, because each works on its own:
// - Brave Shields: the BraveShieldsDisabledForUrls policy, with content-settings
//   patterns ("[*.]host" = the host and every subdomain; "https://host" = that
//   host only, https only). Set as policy, the Shields switch on these sites is
//   locked off, so users can't turn Shields back on there.
// - uBlock Origin Lite: its managed "noFiltering" list, with host names (uBOL
//   also matches their subdomains).
struct ShieldsOffSite {
  const char* shields_pattern;
  const char* ubol_host;
};
constexpr ShieldsOffSite kShieldsOffSites[] = {
    {"[*.]yahoo.com", "yahoo.com"},
    {"https://betatest.vmn.net", "betatest.vmn.net"},
    {"https://gosearchresults.com", "gosearchresults.com"},
    {"https://www.gosearchresults.com", "www.gosearchresults.com"},
    {"https://wizefind.com", "wizefind.com"},
    {"https://www.wizefind.com", "www.wizefind.com"},
    {"https://aboutzenlife.com", "aboutzenlife.com"},
    {"https://www.aboutzenlife.com", "www.aboutzenlife.com"},
    {"https://talkaboutwellbeing.com", "talkaboutwellbeing.com"},
    {"https://www.talkaboutwellbeing.com", "www.talkaboutwellbeing.com"},
    {"https://lifebalancedaily.com", "lifebalancedaily.com"},
    {"https://www.lifebalancedaily.com", "www.lifebalancedaily.com"},
    {"https://mystart.com", "mystart.com"},
    {"https://www.mystart.com", "www.mystart.com"},
    // 155.1.97.12 (owner, 2026-12-02): VMN's statistics server (Matomo), and
    // NavigoPlus's own site, whose pages load Matomo from it: the list works by
    // the page in the address bar, so analytics.vmn.net alone would not let
    // navigoplus.com's statistics through.
    {"https://analytics.vmn.net", "analytics.vmn.net"},
    {"https://navigoplus.com", "navigoplus.com"},
    {"https://www.navigoplus.com", "www.navigoplus.com"},
};

void SetPolicy(policy::PolicyMap& map, const char* name, base::Value value) {
  map.Set(name, policy::POLICY_LEVEL_MANDATORY, policy::POLICY_SCOPE_USER,
          policy::POLICY_SOURCE_BRAVE, std::move(value), nullptr);
}

}  // namespace

NavigoPlusPolicyProvider::NavigoPlusPolicyProvider() = default;

NavigoPlusPolicyProvider::~NavigoPlusPolicyProvider() = default;

void NavigoPlusPolicyProvider::Init(policy::SchemaRegistry* registry) {
  policy::ConfigurationPolicyProvider::Init(registry);
  RefreshPolicies(policy::PolicyFetchReason::kBrowserStart);
}

void NavigoPlusPolicyProvider::RefreshPolicies(
    policy::PolicyFetchReason reason) {
  first_policies_loaded_ = true;
  policy::PolicyBundle bundle = LoadPolicies();
  // Drop extension-domain policies until their extension's managed-settings
  // schema is registered, as Chromium's own loaders do. This is what makes
  // them reach the extension: ManagedValueStoreCache pushes values only on a
  // PolicyService change notification, so if uBlock Origin Lite's settings
  // were served from startup, its later schema registration would change
  // nothing in the merged policies and its chrome.storage.managed would stay
  // empty (verified: the Yahoo exception was ignored without this).
  schema_map()->FilterBundle(bundle,
                             /*drop_invalid_component_policies=*/true);
  UpdatePolicy(std::move(bundle));
}

bool NavigoPlusPolicyProvider::IsFirstPolicyLoadComplete(
    policy::PolicyDomain domain) const {
  return first_policies_loaded_;
}

void NavigoPlusPolicyProvider::OnSchemaRegistryUpdated(bool has_new_schemas) {
  policy::ConfigurationPolicyProvider::OnSchemaRegistryUpdated(has_new_schemas);
  // uBlock Origin Lite's managed-settings schema is registered only once the
  // extension is installed (and, on later launches, only once its schema has
  // been loaded from disk). Republish so its settings pass the schema filter
  // in RefreshPolicies().
  if (has_new_schemas) {
    RefreshPolicies(policy::PolicyFetchReason::kUnspecified);
  }
}

// static
policy::PolicyBundle NavigoPlusPolicyProvider::LoadPolicies() {
  policy::PolicyBundle bundle;

  // Browser-level: force-install uBlock Origin Lite from the Chrome Web Store.
  policy::PolicyMap& chrome_policies = bundle.Get(
      policy::PolicyNamespace(policy::POLICY_DOMAIN_CHROME, std::string()));
  base::ListValue force_install;
  force_install.Append(
      base::StrCat({kUBlockOriginLiteId, ";", kWebStoreUpdateUrl}));
  SetPolicy(chrome_policies, "ExtensionInstallForcelist",
            base::Value(std::move(force_install)));

  // Browser-level: Brave Shields off (and locked off) on kShieldsOffSites.
  base::ListValue shields_off;
  for (const auto& site : kShieldsOffSites) {
    shields_off.Append(site.shields_pattern);
  }
  SetPolicy(chrome_policies, "BraveShieldsDisabledForUrls",
            base::Value(std::move(shields_off)));

  // NavigoPlus (NP-FEAT-BRAVE-URLS, owner's decisions 2026-11-26): Brave
  // services that would send users' data to Brave's servers are switched off.
  // - Sync stores (encrypted) bookmarks, passwords and history on
  //   sync-v2.brave.com; off until VMN hosts its own server. Settings hides the
  //   Sync page when this is set (brave_settings_ui.cc).
  // - Web Discovery Project sends browsing data to Brave Search; the managed
  //   pref also hides its toggle in Settings -> Search.
  // Tor windows are switched off too (BU-5), but not here: TorDisabled maps to
  // a Local State pref, which this per-profile provider can't reach. See
  // components/tor/tor_profile_service.cc and
  // browser/tor/tor_profile_service_factory.cc.
  SetPolicy(chrome_policies, "SyncDisabled", base::Value(true));
  SetPolicy(chrome_policies, "BraveWebDiscoveryEnabled", base::Value(false));

  // Extension-level: uBlock Origin Lite's own managed settings (keys from its
  // managed_storage.json schema).
  policy::PolicyMap& ubol_policies = bundle.Get(policy::PolicyNamespace(
      policy::POLICY_DOMAIN_EXTENSIONS, kUBlockOriginLiteId));
  base::ListValue no_filtering;
  for (const auto& site : kShieldsOffSites) {
    no_filtering.Append(site.ubol_host);
  }
  SetPolicy(ubol_policies, "noFiltering", base::Value(std::move(no_filtering)));
  SetPolicy(ubol_policies, "disableFirstRunPage", base::Value(true));

  return bundle;
}

std::unique_ptr<policy::ConfigurationPolicyProvider>
CreateNavigoPlusPolicyProvider() {
  return std::make_unique<NavigoPlusPolicyProvider>();
}

}  // namespace brave_policy
