/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

// NavigoPlus: the updater's default CRX verifier format is
// CRX3_WITH_PUBLISHER_PROOF, which only accepts packages carrying a Google (or,
// via chromium_src/components/crx_file/crx_verifier.cc, Brave) publisher
// signature, so no NavigoPlus update package could ever install. NavigoPlus
// instead requires its own key: crx_pkhash in
// chromium_src/chrome/updater/branding.gni is passed to crx_file::Verify() as a
// required key hash (components/update_client/unpacker.cc), and the format
// here is plain CRX3. Only the updater uses this file; the browser's own CRX
// checks (extensions, components) are unchanged.

#include "components/crx_file/crx_verifier.h"

#define CRX3_WITH_PUBLISHER_PROOF CRX3
#include <chrome/updater/external_constants_default.cc>
#undef CRX3_WITH_PUBLISHER_PROOF
