/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "chrome/browser/ui/browser_ui_prefs.h"

#include "base/values.h"
#include "brave/browser/navigoplus/navigoplus_external_settings.h"
#include "chrome/common/pref_names.h"

#define RegisterBrowserUserPrefs RegisterBrowserUserPrefs_ChromiumImpl
#include <chrome/browser/ui/browser_ui_prefs.cc>
#undef RegisterBrowserUserPrefs

// NavigoPlus: default the Home button/startup homepage to the NavigoPlus
// homepage instead of Chromium's New Tab Page default. The URL can come from
// the partner's external settings file (navigoplus_external_settings.h).
void RegisterBrowserUserPrefs(user_prefs::PrefRegistrySyncable* registry) {
  RegisterBrowserUserPrefs_ChromiumImpl(registry);
  registry->SetDefaultPrefValue(
      prefs::kHomePage, base::Value(navigoplus::GetHomepageURL().spec()));
  registry->SetDefaultPrefValue(prefs::kHomePageIsNewTabPage,
                                base::Value(false));
  // The Home button is hidden by default in Chromium; show it so the
  // homepage above is actually reachable without the user digging through
  // settings first.
  registry->SetDefaultPrefValue(prefs::kShowHomeButton, base::Value(true));
}
