/* Copyright (c) 2024 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "components/update_client/request_sender.h"

#include <array>
#include <cstdint>

namespace {

// If you change the following, then you will likely also need to update
// RequestSenderTest::UsesBraveCUPKey.
// NavigoPlus: this is NavigoPlus's own CUP key (ECDSA P-256, generated
// 2026-11-04), not Brave's. NavigoPlus's update server signs its responses
// with the matching private key, which lives outside the source tree in
// D:\NavigoPlus_keys\update_signing\ (this is navigoplus_cup_public.der).
// Only the NavigoPlus updater signs with it: the browser's component updater
// has CUP off (chromium_src/components/component_updater/
// configurator_impl.cc). The names stay kBrave* because
// rewrite/components/update_client/request_sender.cc.yaml refers to them.
constexpr int kBraveKeyVersion = 1;
// Base64 = "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEFPBKMm3oNJA8yQ83ExlRRDU+Ho3M"
//          "BcKnyuTj3futcuKUqDC4J9V3BMrxcSJMetDx5V2U5RHBxyPTvLvRXddn7A==";
constexpr auto kBravePublicKey = std::to_array<uint8_t>(
    {0x30, 0x59, 0x30, 0x13, 0x06, 0x07, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02,
     0x01, 0x06, 0x08, 0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07, 0x03,
     0x42, 0x00, 0x04, 0x14, 0xf0, 0x4a, 0x32, 0x6d, 0xe8, 0x34, 0x90, 0x3c,
     0xc9, 0x0f, 0x37, 0x13, 0x19, 0x51, 0x44, 0x35, 0x3e, 0x1e, 0x8d, 0xcc,
     0x05, 0xc2, 0xa7, 0xca, 0xe4, 0xe3, 0xdd, 0xfb, 0xad, 0x72, 0xe2, 0x94,
     0xa8, 0x30, 0xb8, 0x27, 0xd5, 0x77, 0x04, 0xca, 0xf1, 0x71, 0x22, 0x4c,
     0x7a, 0xd0, 0xf1, 0xe5, 0x5d, 0x94, 0xe5, 0x11, 0xc1, 0xc7, 0x23, 0xd3,
     0xbc, 0xbb, 0xd1, 0x5d, 0xd7, 0x67, 0xec});

}  // namespace

#include <components/update_client/request_sender.cc>
