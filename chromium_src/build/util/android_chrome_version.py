# Copyright (c) 2023 The Brave Authors. All rights reserved.
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this file,
# You can obtain one at https://mozilla.org/MPL/2.0/.

import override_utils


def _remap_build_number(build_number):
    # Starting from Chromium's build number 5750 there is a change how
    # we generate version codes in order to provide proper app version
    # to the intel devices that support arm as well. Since we patch
    # build number with our version, we need to remap it.
    # We want to introduce this change starting from 1.53.x.
    if build_number >= 53:
        build_number = 5750
    return build_number


def _generate_base_version_code(build_number, patch_number):
    # Version codes are laid out as PP_BB_PPP_CD where PP is a 2-digit
    # prefix, BB are the lower 2 digits of build_number, PPP is
    # patch_number, and CD is the package/ABI suffix. The prefix grows
    # past 42 once build_number exceeds 99 so that codes stay strictly
    # increasing without overflowing Android's int32 versionCode.
    prefix = 42 + build_number // 100
    return int('%02d%02d%03d00' % (prefix, build_number % 100, patch_number))


@override_utils.override_function(globals())
def _GetAbisToDigitMask(orig_func, build_number, patch_number):
    return orig_func(_remap_build_number(build_number), patch_number)


@override_utils.override_function(globals())
def GenerateVersionCodes(orig_func, build_number, patch_number, arch):
    upstream_base = (build_number * 1000 + patch_number) * 100
    delta = (
        _generate_base_version_code(build_number, patch_number) - upstream_base
    )
    return {
        k: str(int(v) + delta)
        for k, v in orig_func(build_number, patch_number, arch).items()
    }
