/* Copyright (c) 2021 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "chrome/installer/util/google_update_constants.h"

#include "brave/components/brave_origin/buildflags/buildflags.h"

#define kChromeUpgradeCode kChromeUpgradeCode_Unused
#define kGoogleUpdateUpgradeCode kGoogleUpdateUpgradeCode_Unused
#define kGoogleUpdateSetupExe kGoogleUpdateSetupExe_Unused
#define kRegPathClients kRegPathClients_Unused
#define kRegPathClientState kRegPathClientState_Unused
#define kRegPathClientStateMedium kRegPathClientStateMedium_Unused
#define kRegPathGoogleUpdate kRegPathGoogleUpdate_Unused

#include <chrome/installer/util/google_update_constants.cc>

#undef kChromeUpgradeCode
#undef kGoogleUpdateUpgradeCode
#undef kGoogleUpdateSetupExe
#undef kRegPathClients
#undef kRegPathClientState
#undef kRegPathClientStateMedium
#undef kRegPathGoogleUpdate

// NavigoPlus (2026-11-04): NavigoPlus has its own updater, so the update
// registry root is Software\NavigoPlus\Update (matching
// updater_company_short_name in chromium_src/chrome/updater/branding.gni).
// The stable browser app id is NavigoPlus's {FFFEF072-...}
// (chromium_install_modes.h), and the updater's own id is
// {292A9D91-...} (legacy_google_update_appid), not Brave's.
namespace google_update {

// kChromeUpgradeCode is browser-specific to allow side-by-side installation.
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
const wchar_t kChromeUpgradeCode[] = L"{F1EF32DE-F987-4289-81D2-6C4780027F9B}";
#else
const wchar_t kChromeUpgradeCode[] = L"{FFFEF072-CFF0-440D-9135-F807A0630E69}";
#endif

// Updater constants are shared between Brave Browser and Brave Origin since
// they use the same updater infrastructure.
const wchar_t kGoogleUpdateUpgradeCode[] =
    L"{292A9D91-FF65-4A4D-8E4E-C7FF9EFB063E}";
const wchar_t kGoogleUpdateSetupExe[] = L"UpdaterSetup.exe";
const wchar_t kRegPathClients[] = L"Software\\NavigoPlus\\Update\\Clients";
const wchar_t kRegPathClientState[] =
    L"Software\\NavigoPlus\\Update\\ClientState";
const wchar_t kRegPathClientStateMedium[] =
    L"Software\\NavigoPlus\\Update\\ClientStateMedium";
const wchar_t kRegPathGoogleUpdate[] = L"Software\\NavigoPlus\\Update";

}  // namespace google_update
