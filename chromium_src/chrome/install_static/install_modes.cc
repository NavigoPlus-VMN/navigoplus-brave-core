/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "chrome/install_static/install_modes.h"

#include "chrome/install_static/buildflags.h"

// NavigoPlus (2026-11-04): NavigoPlus has its own updater, so the update
// registry root is Software\NavigoPlus\Update (matching
// updater_company_short_name in chromium_src/chrome/updater/branding.gni).
// The stable browser app id is NavigoPlus's {FFFEF072-...}
// (chromium_install_modes.h), and the updater's own id is
// {292A9D91-...} (legacy_google_update_appid), not Brave's.
namespace install_static {

namespace {

#if !defined(OFFICIAL_BUILD)
std::wstring GetUnregisteredKeyPathForProduct() {
  return std::wstring(L"Software\\").append(kProductPathName);
}
#endif

}  // namespace

std::wstring GetClientsKeyPath(const wchar_t* app_guid) {
#if defined(OFFICIAL_BUILD)
  return std::wstring(L"Software\\NavigoPlus\\Update\\Clients\\")
      .append(app_guid);
#else
  return GetUnregisteredKeyPathForProduct();
#endif
}

std::wstring GetClientStateKeyPath(const wchar_t* app_guid) {
#if defined(OFFICIAL_BUILD)
  return std::wstring(L"Software\\NavigoPlus\\Update\\ClientState\\")
      .append(app_guid);
#else
  return GetUnregisteredKeyPathForProduct();
#endif
}

std::wstring GetClientStateMediumKeyPath(const wchar_t* app_guid) {
#if defined(OFFICIAL_BUILD)
  return std::wstring(L"Software\\NavigoPlus\\Update\\ClientStateMedium\\")
      .append(app_guid);
#else
  return GetUnregisteredKeyPathForProduct();
#endif
}

}  // namespace install_static
