/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_policy/navigoplus_policy_provider.h"

#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/base_paths.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/path_service.h"
#include "base/strings/strcat.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/task/thread_pool.h"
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
    // 158.1.100.2 (owner, 2026-12-09): the Yahoo ad domains NavigoPlus has
    // never blocked since 155 (kNavigoPlusYahooAdsExceptions in
    // ad_block_navigoplus_filters_provider.cc) also get no protection when
    // they are the page itself, with every subdomain ([*.]yahoo.com above).
    // Their requests stay allowed on every site too (owner: both mechanisms).
    {"[*.]yahoo.net", "yahoo.net"},
    {"[*.]yimg.com", "yimg.com"},
    {"[*.]yahoodns.net", "yahoodns.net"},
    {"[*.]aol.com", "aol.com"},
    {"[*.]advertising.com", "advertising.com"},
    {"[*.]adtech.com", "adtech.com"},
    {"[*.]adtechus.com", "adtechus.com"},
    {"[*.]brightroll.com", "brightroll.com"},
};

// 158.1.100.2 (owner, 2026-12-09): the domains of the partner allowlist
// (Yahoo's "Domains for Allowlisted Ads and Yahoo Trackers", confidential, not
// in this public source) are sites with no protection too, with every
// subdomain: "[*.]<domain>" for Shields and "<domain>" for uBlock Origin Lite.
// The list is the data file the release packaging puts next to chrome.dll
// (tools/release/sign_payload.py --partner-allowlist), the same file Shields
// and uBlock Origin Lite already read to allow those domains' requests on
// every site (ad_block_navigoplus_filters_provider.cc, ruleset_manager.cc).
// One domain per line, "#" comments, an optional "*." prefix. Without the
// file only kShieldsOffSites applies.
constexpr base::FilePath::CharType kPartnerAllowlistFile[] =
    FILE_PATH_LITERAL("navigoplus_partner_allowlist.txt");

bool IsPartnerDomain(std::string_view d) {
  if (d.empty() || d.size() > 253 || d.find('.') == std::string_view::npos ||
      d.front() == '.' || d.back() == '.') {
    return false;
  }
  for (char c : d) {
    if (!base::IsAsciiLower(c) && !base::IsAsciiDigit(c) && c != '.' &&
        c != '-') {
      return false;
    }
  }
  return true;
}

// Runs on a thread that may block.
std::vector<std::string> ReadPartnerDomains() {
  std::vector<std::string> domains;
  base::FilePath dir;
  std::string text;
  if (!base::PathService::Get(base::DIR_MODULE, &dir) ||
      !base::ReadFileToStringWithMaxSize(dir.Append(kPartnerAllowlistFile),
                                         &text, 1 << 20)) {
    return domains;
  }
  for (std::string_view line : base::SplitStringPiece(
           text, "\n", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
    if (line.starts_with('#')) {
      continue;
    }
    std::string d = base::ToLowerASCII(line);
    if (d.starts_with("*.")) {
      d = d.substr(2);
    }
    if (IsPartnerDomain(d)) {
      domains.push_back(std::move(d));
    }
  }
  return domains;
}

void SetPolicy(policy::PolicyMap& map, const char* name, base::Value value) {
  map.Set(name, policy::POLICY_LEVEL_MANDATORY, policy::POLICY_SCOPE_USER,
          policy::POLICY_SOURCE_BRAVE, std::move(value), nullptr);
}

}  // namespace

NavigoPlusPolicyProvider::NavigoPlusPolicyProvider() = default;

NavigoPlusPolicyProvider::~NavigoPlusPolicyProvider() = default;

void NavigoPlusPolicyProvider::Init(policy::SchemaRegistry* registry) {
  policy::ConfigurationPolicyProvider::Init(registry);
  // Publish the compiled policies at once (uBlock Origin Lite's force-install
  // etc.), then again with the partner domains once their file has been read
  // in the background. The first load counts as complete only then, so pages
  // don't load with a partial list (158.1.100.2).
  RefreshPolicies(policy::PolicyFetchReason::kBrowserStart);
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE,
      {base::MayBlock(), base::TaskPriority::USER_BLOCKING,
       base::TaskShutdownBehavior::CONTINUE_ON_SHUTDOWN},
      base::BindOnce(&ReadPartnerDomains),
      base::BindOnce(&NavigoPlusPolicyProvider::OnPartnerDomainsRead,
                     weak_factory_.GetWeakPtr()));
}

void NavigoPlusPolicyProvider::OnPartnerDomainsRead(
    std::vector<std::string> domains) {
  partner_domains_ = std::move(domains);
  partner_domains_read_ = true;
  RefreshPolicies(policy::PolicyFetchReason::kUnspecified);
}

void NavigoPlusPolicyProvider::RefreshPolicies(
    policy::PolicyFetchReason reason) {
  first_policies_loaded_ = partner_domains_read_;
  policy::PolicyBundle bundle = LoadPolicies(partner_domains_);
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
policy::PolicyBundle NavigoPlusPolicyProvider::LoadPolicies(
    const std::vector<std::string>& partner_domains) {
  policy::PolicyBundle bundle;

  // Sites with no protection: kShieldsOffSites, then the partner domains with
  // every subdomain (158.1.100.2), each pattern or host once.
  std::vector<std::string> shields_patterns, ubol_hosts;
  std::set<std::string> seen_patterns, seen_hosts;
  auto add = [&](std::string pattern, std::string host) {
    if (seen_patterns.insert(pattern).second) {
      shields_patterns.push_back(std::move(pattern));
    }
    if (seen_hosts.insert(host).second) {
      ubol_hosts.push_back(std::move(host));
    }
  };
  for (const auto& site : kShieldsOffSites) {
    add(site.shields_pattern, site.ubol_host);
  }
  for (const auto& domain : partner_domains) {
    add(base::StrCat({"[*.]", domain}), domain);
  }

  // Browser-level: force-install uBlock Origin Lite from the Chrome Web Store.
  policy::PolicyMap& chrome_policies = bundle.Get(
      policy::PolicyNamespace(policy::POLICY_DOMAIN_CHROME, std::string()));
  base::ListValue force_install;
  force_install.Append(
      base::StrCat({kUBlockOriginLiteId, ";", kWebStoreUpdateUrl}));
  SetPolicy(chrome_policies, "ExtensionInstallForcelist",
            base::Value(std::move(force_install)));

  // Browser-level: Brave Shields off (and locked off) on the sites above.
  base::ListValue shields_off;
  for (const auto& pattern : shields_patterns) {
    shields_off.Append(pattern);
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
  for (const auto& host : ubol_hosts) {
    no_filtering.Append(host);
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
