/* Copyright (c) 2026 Visicom Media. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "components/search_engines/template_url_data_util.h"

#include <string>

#include "base/no_destructor.h"
#include "base/synchronization/lock.h"
#include "brave/components/search_engines/brave_prepopulated_engines.h"

// No other function in the original file calls this one, so the plain rename
// reaches every caller.
#define TemplateURLDataFromPrepopulatedEngine \
  TemplateURLDataFromPrepopulatedEngine_ChromiumImpl
#include <components/search_engines/template_url_data_util.cc>
#undef TemplateURLDataFromPrepopulatedEngine

namespace {

base::Lock& OverrideLock() {
  static base::NoDestructor<base::Lock> lock;
  return *lock;
}

std::string& SearchURLOverride() {
  static base::NoDestructor<std::string> url;
  return *url;
}

}  // namespace

void SetNavigoPlusSearchURLOverride(std::string_view url) {
  base::AutoLock auto_lock(OverrideLock());
  SearchURLOverride() = std::string(url);
}

// NavigoPlus: see SetNavigoPlusSearchURLOverride() in the header.
std::unique_ptr<TemplateURLData> TemplateURLDataFromPrepopulatedEngine(
    const TemplateURLPrepopulateData::PrepopulatedEngine& engine) {
  std::unique_ptr<TemplateURLData> data =
      TemplateURLDataFromPrepopulatedEngine_ChromiumImpl(engine);
  if (data &&
      engine.id == TemplateURLPrepopulateData::PREPOPULATED_ENGINE_ID_YAHOO) {
    base::AutoLock auto_lock(OverrideLock());
    if (!SearchURLOverride().empty()) {
      data->SetURL(SearchURLOverride());
    }
  }
  return data;
}
