/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_origin/buildflags/buildflags.h"

// NavigoPlus (2026-11-04): NavigoPlus has its own updater, so the update
// registry root is Software\NavigoPlus\Update (matching
// updater_company_short_name in chromium_src/chrome/updater/branding.gni).
// The stable browser app id is NavigoPlus's {FFFEF072-...}
// (chromium_install_modes.h), and the updater's own id is
// {292A9D91-...} (legacy_google_update_appid), not Brave's.
namespace chrome_launcher_support {
namespace {

// Brave Update registry settings.
const wchar_t kInstallationRegKey[] =
    L"Software\\NavigoPlus\\Update\\ClientState";

// Copied from brave/chromium_src/chrome/install_static/chromium_install_modes.h
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
const wchar_t kBrowserAppGuid[] = L"{F1EF32DE-F987-4289-81D2-6C4780027F9B}";
const wchar_t kSxSBrowserAppGuid[] = L"{50474E96-9CD2-4BC8-B0A7-0D4B6EF2E709}";
#else
const wchar_t kBrowserAppGuid[] = L"{FFFEF072-CFF0-440D-9135-F807A0630E69}";
const wchar_t kSxSBrowserAppGuid[] = L"{C6CB981E-DB30-4876-8639-109F8933582C}";
#endif  // BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)

// Copied from util_constants.cc.
const wchar_t kChromeExe[] = L"navigoplus.exe";

}  // namespace
}  // namespace chrome_launcher_support

#include <chrome/installer/launcher_support/chrome_launcher_support.cc>
