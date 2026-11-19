// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#ifndef BRAVE_COMPONENTS_BRAVE_SHIELDS_CONTENT_BROWSER_AD_BLOCK_NAVIGOPLUS_FILTERS_PROVIDER_H_
#define BRAVE_COMPONENTS_BRAVE_SHIELDS_CONTENT_BROWSER_AD_BLOCK_NAVIGOPLUS_FILTERS_PROVIDER_H_

#include <string>

#include "base/functional/callback.h"
#include "base/sequence_checker.h"
#include "brave/components/brave_shields/core/browser/ad_block_filters_provider.h"
#include "brave/components/brave_shields/core/browser/ad_block_filters_provider_manager.h"
#include "brave/components/brave_shields/core/common/adblock/rs/src/lib.rs.h"
#include "third_party/rust/cxx/v1/cxx.h"

namespace brave_shields {

// NavigoPlus: built-in filter rules that are always present and not shown
// in, or editable from, Shields settings. Today: exception rules that let
// Yahoo-served ads load on every site. They live in the additional engine,
// the same engine as the EasyList / EasyPrivacy subscriptions, so their
// exceptions override those lists' block rules (a rule marked $important in a
// list still wins, by design of the filter syntax).
class AdBlockNavigoPlusFiltersProvider : public AdBlockFiltersProvider {
 public:
  explicit AdBlockNavigoPlusFiltersProvider(
      AdBlockFiltersProviderManager* manager);
  ~AdBlockNavigoPlusFiltersProvider() override;
  AdBlockNavigoPlusFiltersProvider(const AdBlockNavigoPlusFiltersProvider&) =
      delete;
  AdBlockNavigoPlusFiltersProvider& operator=(
      const AdBlockNavigoPlusFiltersProvider&) = delete;

  // AdBlockFiltersProvider
  void LoadFilterSet(
      base::OnceCallback<void(
          base::OnceCallback<void(rust::Box<adblock::FilterSet>*)>)>) override;

  std::string GetNameForDebugging() override;

 private:
  SEQUENCE_CHECKER(sequence_checker_);
};

}  // namespace brave_shields

#endif  // BRAVE_COMPONENTS_BRAVE_SHIELDS_CONTENT_BROWSER_AD_BLOCK_NAVIGOPLUS_FILTERS_PROVIDER_H_
