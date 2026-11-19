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

// Sites on which uBlock Origin Lite does no filtering. Matches subdomains, so
// this covers search.yahoo.com as well as news, mail, etc.
constexpr const char* kNoFilteringDomains[] = {"yahoo.com"};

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

  // Extension-level: uBlock Origin Lite's own managed settings (keys from its
  // managed_storage.json schema).
  policy::PolicyMap& ubol_policies = bundle.Get(policy::PolicyNamespace(
      policy::POLICY_DOMAIN_EXTENSIONS, kUBlockOriginLiteId));
  base::ListValue no_filtering;
  for (const char* domain : kNoFilteringDomains) {
    no_filtering.Append(domain);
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
