/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_EXTERNAL_SETTINGS_H_
#define BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_EXTERNAL_SETTINGS_H_

#include <optional>
#include <string>
#include <string_view>

#include "url/gurl.h"

class Profile;

namespace base {
class FilePath;
}  // namespace base

// NavigoPlus: search and traffic URLs that a partner program on the same PC
// can set, by writing (per user)
//
//   %LOCALAPPDATA%\NavigoPlus\External\navigoplus_external_settings.json
//
//   { "schemaVersion": 1,
//     "partner": "",
//     "search":  { "searchUrl": "https://navigoplus.com/search/?p={searchTerms}&type=TAG",
//                  "default_search_tag_type": "..." },
//     "traffic": { "homepageUrl": "https://navigoplus.com/search/?type=TAG",
//                  "homepage_tag_type": "...",
//                  "newTabUrl": "https://navigoplus.com/search/?type=TAG",
//                  "newtab_search_tag_type": "..." } }
//
// Each URL's "type=TAG" parameter gets that URL's tag. When the tag is missing
// or empty (or there is no file), it gets NavigoPlus's own tracking tag:
// D000-ds (default search), D000-hp (homepage), D000-nt (new tab); owner's
// request 2026-12-02, 155.1.97.12 (before that, the parameter was removed).
// Every value is optional and checked on its own: an
// invalid or missing value keeps the built-in one below. URLs must be https on
// navigoplus.com or www.navigoplus.com, and the search URL must contain
// {searchTerms}. Tags are 1-64 letters, digits, '.', '_' or '-'.
//
// Where the URLs are used:
//   search    the NavigoPlus default search engine (regular and private
//             windows), through the prepopulated engine data;
//   homepage  the Home button and startup page defaults, New Window, the
//             Welcome page's Finish button, and the --np-layout fallback;
//   new tab   New Tab, the new pane of a split view, and chrome://newtab.
// Search engine, homepage and startup pages the user picks in Settings win:
// only the defaults change.
//
// The file is read once at startup, before any profile loads, then watched:
// changes apply to the running browser within about a second.
namespace navigoplus {

// Test-only override of the file's location.
inline constexpr char kExternalSettingsFileSwitch[] =
    "np-external-settings-file";

// 155.1.97.12 (owner, 2026-12-02): /search/ replaces /nt/ for the homepage and
// new tab; the trailing slash avoids the server's /search -> /search/ redirect.
inline constexpr char kBuiltInSearchURL[] =
    "https://navigoplus.com/search/?p={searchTerms}&type=TAG";
inline constexpr char kBuiltInHomepageURL[] =
    "https://navigoplus.com/search/?type=TAG";
inline constexpr char kBuiltInNewTabURL[] =
    "https://navigoplus.com/search/?type=TAG";

// The tags used when the partner file gives none (see above).
inline constexpr char kDefaultSearchTag[] = "D000-ds";
inline constexpr char kDefaultHomepageTag[] = "D000-hp";
inline constexpr char kDefaultNewTabTag[] = "D000-nt";

struct ExternalSettings {
  std::string search_url;  // TemplateURL syntax, with {searchTerms}.
  GURL homepage_url;
  GURL new_tab_url;

  friend bool operator==(const ExternalSettings&,
                         const ExternalSettings&) = default;
};

// Puts `tag` into every "type=TAG" query parameter of `url`, or removes the
// parameter when `tag` is empty.
std::string ApplyTypeTag(std::string_view url, std::string_view tag);

// The built-in URLs overridden by the valid values in `file_contents` (the
// JSON file's text; nullopt when there is no file).
ExternalSettings ResolveExternalSettings(
    const std::optional<std::string>& file_contents);

base::FilePath GetExternalSettingsFilePath();

// Current values. Built-in ones until StartExternalSettings() has run.
const ExternalSettings& GetExternalSettings();
GURL GetHomepageURL();
GURL GetNewTabURL();

// Reads the file (blocking: call before the main message loop runs, from
// PreProfileInit) and starts watching it.
void StartExternalSettings();

// Brings `profile`'s NavigoPlus search engine up to the current search URL,
// once its TemplateURLService has loaded.
void ApplyExternalSearchURL(Profile* profile);

}  // namespace navigoplus

#endif  // BRAVE_BROWSER_NAVIGOPLUS_NAVIGOPLUS_EXTERNAL_SETTINGS_H_
