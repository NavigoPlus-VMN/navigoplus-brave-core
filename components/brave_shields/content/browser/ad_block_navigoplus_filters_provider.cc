// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/brave_shields/content/browser/ad_block_navigoplus_filters_provider.h"

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "base/base_paths.h"
#include "base/files/file_path.h"
#include "base/files/file_util.h"
#include "base/functional/bind.h"
#include "base/path_service.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "base/task/thread_pool.h"

namespace brave_shields {

namespace {

// Requests to domains Yahoo Inc. uses to serve and measure ads (Yahoo SSP/DSP
// and Gemini, yimg, the former AOL ad-tech domains) are never blocked, on any
// site. These 9 are compiled in; Yahoo's full list (Yahoo Japan, Microsoft and
// AOL/Verizon domains included, owner 2026-12-06) comes from the partner
// allowlist file below. Keep in sync with kNavigoPlusYahooAdDomains in
// extensions/browser/api/declarative_net_request/ruleset_manager.cc (patched
// by brave/patches), which does the same for the built-in uBlock Origin Lite.
constexpr uint8_t kNavigoPlusYahooAdsExceptions[] = R"(
@@||yahoo.com^
@@||yahoo.net^
@@||yimg.com^
@@||yahoodns.net^
@@||aol.com^
@@||advertising.com^
@@||adtech.com^
@@||adtechus.com^
@@||brightroll.com^
)";

// NavigoPlus partner allowlist (158.1.100.1): Yahoo's "Domains for Allowlisted
// Ads and Yahoo Trackers" ship as a data file that the release packaging puts
// next to chrome.dll (tools/release/sign_payload.py --partner-allowlist); the
// list is confidential and not in this public source. One domain per line,
// "#" comments, an optional "*." prefix. Without the file only the 9 domains
// above apply. Keep the format in sync with LoadNavigoPlusPartnerDomains() in
// extensions/browser/api/declarative_net_request/ruleset_manager.cc, which
// reads the same file for uBlock Origin Lite.
constexpr base::FilePath::CharType kPartnerAllowlistFile[] =
    FILE_PATH_LITERAL("navigoplus_partner_allowlist.txt");

bool IsAllowlistDomain(std::string_view d) {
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

// Runs on a thread that may block. Returns the exception rules, or "".
std::string ReadPartnerAllowlistFilters() {
  base::FilePath dir;
  std::string text;
  if (!base::PathService::Get(base::DIR_MODULE, &dir) ||
      !base::ReadFileToStringWithMaxSize(dir.Append(kPartnerAllowlistFile),
                                         &text, 1 << 20)) {
    return std::string();
  }
  std::string filters;
  for (std::string_view line : base::SplitStringPiece(
           text, "\n", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY)) {
    if (line.starts_with('#')) {
      continue;
    }
    std::string d = base::ToLowerASCII(line);
    if (d.starts_with("*.")) {
      d = d.substr(2);
    }
    if (IsAllowlistDomain(d)) {
      filters += "@@||" + d + "^\n";
    }
  }
  return filters;
}

void AddFiltersToFilterSet(const std::string& partner_filters,
                           rust::Box<adblock::FilterSet>* filter_set) {
  (*filter_set)
      ->add_filter_list(
          std::vector<uint8_t>(std::begin(kNavigoPlusYahooAdsExceptions),
                               std::end(kNavigoPlusYahooAdsExceptions)));
  if (!partner_filters.empty()) {
    (*filter_set)
        ->add_filter_list(std::vector<uint8_t>(partner_filters.begin(),
                                               partner_filters.end()));
  }
}

void ReplyWithFilters(
    base::OnceCallback<
        void(base::OnceCallback<void(rust::Box<adblock::FilterSet>*)>)> cb,
    std::string partner_filters) {
  std::move(cb).Run(
      base::BindOnce(&AddFiltersToFilterSet, std::move(partner_filters)));
}

}  // namespace

AdBlockNavigoPlusFiltersProvider::AdBlockNavigoPlusFiltersProvider(
    AdBlockFiltersProviderManager* manager)
    : AdBlockFiltersProvider(/*engine_is_default=*/false, manager) {
  NotifyObservers(engine_is_default_);
}

AdBlockNavigoPlusFiltersProvider::~AdBlockNavigoPlusFiltersProvider() =
    default;

std::string AdBlockNavigoPlusFiltersProvider::GetNameForDebugging() {
  return "AdBlockNavigoPlusFiltersProvider";
}

void AdBlockNavigoPlusFiltersProvider::LoadFilterSet(
    base::OnceCallback<
        void(base::OnceCallback<void(rust::Box<adblock::FilterSet>*)>)> cb) {
  DCHECK_CALLED_ON_VALID_SEQUENCE(sequence_checker_);

  // Read the partner allowlist file in the background, then answer on this
  // sequence (an async return, as the other loaders do).
  base::ThreadPool::PostTaskAndReplyWithResult(
      FROM_HERE, {base::MayBlock(), base::TaskPriority::USER_VISIBLE},
      base::BindOnce(&ReadPartnerAllowlistFilters),
      base::BindOnce(&ReplyWithFilters, std::move(cb)));
}

}  // namespace brave_shields
