// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/brave_shields/content/browser/ad_block_navigoplus_filters_provider.h"

#include <utility>
#include <vector>

#include "base/task/single_thread_task_runner.h"

namespace brave_shields {

namespace {

// Requests to domains Yahoo Inc. uses to serve and measure ads (Yahoo SSP/DSP
// and Gemini, yimg, the former AOL ad-tech domains) are never blocked, on any
// site. Yahoo Japan (yahoo.co.jp, yimg.jp) is a separate company and not
// included. Keep in sync with kNavigoPlusYahooAdDomains in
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

void AddFiltersToFilterSet(rust::Box<adblock::FilterSet>* filter_set) {
  (*filter_set)
      ->add_filter_list(
          std::vector<uint8_t>(std::begin(kNavigoPlusYahooAdsExceptions),
                               std::end(kNavigoPlusYahooAdsExceptions)));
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

  // PostTask so this has an async return to match other loaders.
  base::SingleThreadTaskRunner::GetCurrentDefault()->PostTask(
      FROM_HERE,
      base::BindOnce(std::move(cb), base::BindOnce(&AddFiltersToFilterSet)));
}

}  // namespace brave_shields
