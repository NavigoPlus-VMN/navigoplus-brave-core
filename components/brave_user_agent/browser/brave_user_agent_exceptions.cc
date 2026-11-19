/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_user_agent/browser/brave_user_agent_exceptions.h"

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "base/feature_list.h"
#include "base/files/file_path.h"
#include "base/strings/string_split.h"
#include "base/task/thread_pool.h"
#include "brave/components/brave_component_updater/browser/dat_file_util.h"
#include "brave/components/brave_user_agent/browser/brave_user_agent_component_installer.h"
#include "brave/components/brave_user_agent/common/features.h"
#include "net/base/registry_controlled_domains/registry_controlled_domain.h"

constexpr char kBraveUserAgentExceptionsFile[] = "brave-checks.txt";

namespace brave_user_agent {

// static
BraveUserAgentExceptions* BraveUserAgentExceptions::GetInstance() {
  // Check if feature flag is enabled.
  if (!base::FeatureList::IsEnabled(
          brave_user_agent::features::kUseBraveUserAgent)) {
    return nullptr;
  }
  return base::Singleton<BraveUserAgentExceptions>::get();
}

BraveUserAgentExceptions::BraveUserAgentExceptions() = default;

BraveUserAgentExceptions::~BraveUserAgentExceptions() {
  excepted_domains_.clear();
}

void BraveUserAgentExceptions::OnExceptedDomainsLoaded(
    const std::string& contents) {
  if (contents.empty()) {
    // We don't have the file yet.
    return;
  }
  std::vector<std::string> lines = base::SplitString(
      contents, "\n", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
  excepted_domains_.insert(lines.begin(), lines.end());
  is_ready_ = true;
  return;
}

void BraveUserAgentExceptions::OnComponentReady(const base::FilePath& path) {
  component_path_ = path;

  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock()},
      base::BindOnce(
          &brave_component_updater::GetDATFileAsString,
          component_path_.AppendASCII(kBraveUserAgentExceptionsFile)),
      base::BindOnce(&BraveUserAgentExceptions::OnExceptedDomainsLoaded,
                     weak_factory_.GetWeakPtr()));
}

bool BraveUserAgentExceptions::CanShowBrave(const GURL& url) {
  // NavigoPlus: the real exceptions list below is a remote component
  // (brave-checks.txt, delivered via Brave's own component-update
  // infrastructure), which this fork isn't authorized to fetch (see the
  // Chrome Web Store / go-updater.brave.com notes elsewhere in this fork) -
  // so `is_ready_` never becomes true and the list stays empty here. Chrome
  // Web Store's own page shows a "Switch to Chrome?" promo whenever it
  // detects a non-Chrome browser via this exact UA-CH brand signal, so
  // hardcode these two exact hosts locally rather than depending on the
  // remote list. Matching the full host (not the registrable domain via
  // GetDomainAndRegistry, which would collapse to "google.com" and wrongly
  // cover every Google property - Gmail, Docs, Search, etc.) keeps this
  // scoped to only the Web Store, not all of Google's services.
  if (url.host() == "chromewebstore.google.com" ||
      url.host() == "chrome.google.com") {
    return false;
  }

  if (!is_ready_) {
    // We don't have the exceptions list loaded yet. To avoid breakage,
    // show Brave for any website.
    return true;
  }

  std::string domain = net::registry_controlled_domains::GetDomainAndRegistry(
      url, net::registry_controlled_domains::INCLUDE_PRIVATE_REGISTRIES);

  // Show Brave only if the domain is not on the exceptions list.
  return !excepted_domains_.contains(domain);
}

void BraveUserAgentExceptions::AddToExceptedDomainsForTesting(
    std::string_view domain) {
  excepted_domains_.insert(std::string(domain));
}

bool ShouldHideBraveBrand(const GURL& url) {
  auto* exceptions = BraveUserAgentExceptions::GetInstance();
  return exceptions && !exceptions->CanShowBrave(url);
}

}  // namespace brave_user_agent
