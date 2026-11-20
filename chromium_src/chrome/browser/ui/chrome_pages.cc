/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

// It has caller in the same file
#define BRAVE_GET_SETTINGS_URL \
  GURL GetSettingsUrl_ChromiumImpl(std::string_view sub_page) {
// BRAVE_GET_SETTINGS_URL

// NavigoPlus: the Help menu's "Help center" item (HelpSource::kMenu) and the F1
// key (HelpSource::kKeyboard) open NavigoPlus's site instead of Brave's support
// site. Settings -> About -> "Get help" (HelpSource::kWebUI) already does, via
// kChromeHelpViaWebUIURL in chromium_src/chrome/common/url_constants.h.
//
// These two are redirected here rather than in that header on purpose: the
// header is included by thousands of translation units, so editing it costs a
// near-full Release rebuild (~12,600 objects, ~4 hours), while ShowHelp() below
// is the only Windows consumer of either constant. The header's own values for
// them are therefore stale and unused on Windows.
//
// Pre-include the header so its own declarations of these constants keep their
// real names; its include guard then absorbs chrome_pages.cc's include of it,
// and the #defines below rename only the two uses inside ShowHelp(). (A #define
// active across the vendored #include would otherwise also rename the
// declarations in any header first included inside that window.)
#include "chrome/common/url_constants.h"

namespace chrome {
inline constexpr char kNavigoPlusHelpURL[] = "https://navigoplus.com/help";
}  // namespace chrome

#define kChromeHelpViaKeyboardURL kNavigoPlusHelpURL
#define kChromeHelpViaMenuURL kNavigoPlusHelpURL

#include <chrome/browser/ui/chrome_pages.cc>

#undef kChromeHelpViaMenuURL
#undef kChromeHelpViaKeyboardURL

#undef BRAVE_GET_SETTINGS_URL

#include "brave/components/constants/webui_url_constants.h"

namespace chrome {

GURL GetSettingsUrl(std::string_view sub_page) {
  if (sub_page == chrome::kSyncSetupSubPage)
    return chrome::GetSettingsUrl(kBraveSyncSetupPath);
  return GetSettingsUrl_ChromiumImpl(sub_page);
}

}  // namespace chrome
