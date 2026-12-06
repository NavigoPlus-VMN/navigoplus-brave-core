/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_CHROMIUM_SRC_EXTENSIONS_COMMON_CONSTANTS_H_
#define BRAVE_CHROMIUM_SRC_EXTENSIONS_COMMON_CONSTANTS_H_

#include "extensions/buildflags/buildflags.h"

#if !BUILDFLAG(ENABLE_EXTENSIONS_CORE)
// Builds without the extensions system cannot include extensions deps.
namespace extensions {
inline constexpr char kExtensionScheme[] = "chrome-extension";
}
#else
#include <extensions/common/constants.h>  // IWYU pragma: export

#include <array>
#include <optional>
#include <string>

#include "base/containers/fixed_flat_map.h"
#include "extensions/common/extension_id.h"

inline constexpr int kBraveActionLeftMarginExtra = -2;

inline constexpr char brave_extension_id[] = "mnojpmjdmbbfmejpflffifhffcmidifd";
inline constexpr char crl_set_extension_id[] =
    "hfnkpimlhhgieaddgfemjhofmfblmnib";

inline constexpr char google_translate_extension_id[] =
    "aapbdbdomjkkjkaonfhkkikfgjllcleb";

namespace extensions_mv2 {

inline constexpr char kNoScriptId[] = "bgkmgpgeempochogfoddiobpbhdfgkdi";
inline constexpr char kUBlockId[] = "jcokkipkhhgiakinbnnplhkdbjbgcgpe";
inline constexpr char kUMatrixId[] = "fplfeajmkijmaeldaknocljmmoebdgmk";
inline constexpr char kAdGuardId[] = "ejoelgckfgogkoppbgkklbbjdkjdbmen";

inline constexpr char kWebStoreNoScriptId[] =
    "doojmbjmlfjjnbmnoijecmcbfeoakpjm";
inline constexpr char kWebStoreUBlockId[] = "cjpalhdlnbpafiamejdnhcphjbkeiagm";
inline constexpr char kWebStoreUMatrixId[] = "ogfcmafjalglgifnmanfmnieipoejdcf";
inline constexpr char kWebStoreAdGuardId[] = "gfggjaccafhcbfogfkogggoepomehbjl";

// NavigoPlus: "Natural Wonders Tab" (MV3, bundled via the Windows registry
// provider - see external_registry_loader_win.cc / navigoplus_setup.iss),
// added here purely so extensions::InstallVerifier::MustRemainDisabled
// (chromium_src/extensions/browser/install_verifier.cc) treats it as
// verified/known via the existing IsKnownBraveHostedExtension() check below,
// without depending on the ExtensionInstallAllowlist enterprise policy - on
// some machines Windows locks HKCU\Software\Policies down entirely (owner
// NT AUTHORITY\SYSTEM, current user only granted ReadKey), making that
// registry-based fix unreliable. A prior attempt used a standalone
// single-call-site function instead of this map, but ThinLTO's link-time
// whole-program optimization eliminated it (and its embedded ID string)
// since nothing else in the program referenced it - this map is not at risk
// of that because IsKnownBraveHostedExtension() has several other live
// callers (extension_metrics.cc, manifest_url_handlers.cc, the MV2 migrator)
// that keep it reachable. It's MV3, so it never triggers the MV2-migration
// codepaths that also consult this map - it's only reachable there via
// IsExtensionAffected() checks that require manifest_version 2 first. The
// empty second value (no WebStore counterpart) is an explicitly-supported
// case per CheckExtensionMaps() below and kWebStoreHosted's static_assert.
inline constexpr char kNaturalWondersTabId[] =
    "bogfdcocbhcaojofnbndlhcfhlcdjgmk";

inline constexpr auto kBraveHosted =
    base::MakeFixedFlatMap<std::string_view, std::string_view>(
        {{kNoScriptId, kWebStoreNoScriptId},
         {kUBlockId, kWebStoreUBlockId},
         {kUMatrixId, kWebStoreUMatrixId},
         {kAdGuardId, kWebStoreAdGuardId},
         {kNaturalWondersTabId, ""}});

inline constexpr auto kWebStoreHosted =
    base::MakeFixedFlatMap<std::string_view, std::string_view>(
        {{kWebStoreNoScriptId, kNoScriptId},
         {kWebStoreUBlockId, kUBlockId},
         {kWebStoreUMatrixId, kUMatrixId},
         {kWebStoreAdGuardId, kAdGuardId}});

// In future there can be more brave-hosted mv2 extensions than published on
// WebStore.
static_assert(kBraveHosted.size() >= kWebStoreHosted.size());

namespace internal {
consteval std::array<std::string_view, kBraveHosted.size()>
GetPreconfiguredManifestV2Extensions() {
  // This can be made more idiomatic once Chromium style allows
  // std::views::keys
  std::array<std::string_view, kBraveHosted.size()> result{};
  std::ranges::transform(kBraveHosted, result.begin(),
                         [](const auto& p) { return p.first; });
  return result;
}
}  // namespace internal

inline constexpr auto kPreconfiguredManifestV2Extensions =
    internal::GetPreconfiguredManifestV2Extensions();

static_assert(kPreconfiguredManifestV2Extensions.size() == kBraveHosted.size());

EXTENSIONS_EXPORT bool IsKnownBraveHostedExtension(
    const extensions::ExtensionId& id);
EXTENSIONS_EXPORT bool IsKnownWebStoreHostedExtension(
    const extensions::ExtensionId& id);

// Returns the Brave-hosted extension id for a given WebStore-hosted.
// In case if the given id is unknown returns nullopt.
EXTENSIONS_EXPORT std::optional<extensions::ExtensionId>
GetBraveHostedExtensionId(const extensions::ExtensionId& webstore_extension_id);

// Returns the WebStore-hosted extension id for a given Brave-hosted.
// In case if the given id is unknown returns nullopt.
EXTENSIONS_EXPORT std::optional<extensions::ExtensionId>
GetWebStoreHostedExtensionId(
    const extensions::ExtensionId& brave_hosted_extension_id);

}  // namespace extensions_mv2

#endif

#endif  // BRAVE_CHROMIUM_SRC_EXTENSIONS_COMMON_CONSTANTS_H_
