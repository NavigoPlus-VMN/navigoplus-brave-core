/* Copyright (c) 2018 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/components/brave_origin/buildflags/buildflags.h"
#include "chrome/installer/mini_installer/appid.h"

namespace google_update {

// NavigoPlus (2026-11-04): NavigoPlus has its own updater, so the update
// registry root is Software\NavigoPlus\Update (matching
// updater_company_short_name in chromium_src/chrome/updater/branding.gni).
// The stable browser app id is NavigoPlus's {FFFEF072-...}
// (chromium_install_modes.h), and the updater's own id is
// {292A9D91-...} (legacy_google_update_appid), not Brave's.
#if defined(OFFICIAL_BUILD)
#if BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
// Brave Origin uses separate app GUIDs from Brave Browser to allow
// side-by-side installation and independent update infrastructure.
const wchar_t kAppGuid[] = L"{F1EF32DE-F987-4289-81D2-6C4780027F9B}";
const wchar_t kBetaAppGuid[] = L"{56DA94FD-D872-416B-BFC4-1D7011DA7473}";
const wchar_t kDevAppGuid[] = L"{716D6A4A-D071-47A8-AC64-DBDE3EE3797B}";
const wchar_t kSxSAppGuid[] = L"{50474E96-9CD2-4BC8-B0A7-0D4B6EF2E709}";
#else
const wchar_t kAppGuid[] = L"{FFFEF072-CFF0-440D-9135-F807A0630E69}";
const wchar_t kBetaAppGuid[] = L"{103BD053-949B-43A8-9120-2E424887DE11}";
const wchar_t kDevAppGuid[] = L"{CB2150F2-595F-4633-891A-E39720CE0531}";
const wchar_t kSxSAppGuid[] = L"{C6CB981E-DB30-4876-8639-109F8933582C}";
#endif  // BUILDFLAG(IS_BRAVE_ORIGIN_BRANDED)
#else
const wchar_t kAppGuid[] = L"";
#endif

}  // namespace google_update
