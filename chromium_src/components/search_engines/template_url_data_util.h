/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_CHROMIUM_SRC_COMPONENTS_SEARCH_ENGINES_TEMPLATE_URL_DATA_UTIL_H_
#define BRAVE_CHROMIUM_SRC_COMPONENTS_SEARCH_ENGINES_TEMPLATE_URL_DATA_UTIL_H_

#include <string_view>

#include <components/search_engines/template_url_data_util.h>  // IWYU pragma: export

// NavigoPlus: the search URL of the NavigoPlus default engine (the
// PREPOPULATED_ENGINE_ID_YAHOO entry, brave_yahoo), as set by the partner's
// external settings file (brave/browser/navigoplus/
// navigoplus_external_settings.h). TemplateURLDataFromPrepopulatedEngine()
// uses it for that engine, so the fallback default search engine, private
// windows and re-merges of the built-in engines all get it. Empty: the
// built-in URL. Thread-safe.
void SetNavigoPlusSearchURLOverride(std::string_view url);

#endif  // BRAVE_CHROMIUM_SRC_COMPONENTS_SEARCH_ENGINES_TEMPLATE_URL_DATA_UTIL_H_
