# Copyright (c) 2025 The Brave Authors. All rights reserved.
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this file,
# You can obtain one at https://mozilla.org/MPL/2.0/.

import sys

import override_utils
from signing_helper import (
    BraveModifyPartsForSigning,
    GenerateBraveWidevineSigFile,
)


@override_utils.override_function(globals())
def get_parts(orig_func, config):
    return BraveModifyPartsForSigning(orig_func(config), config)


@override_utils.override_function(globals())
async def sign_chrome(orig_func, paths, config, sign_framework=False):
    if not sign_framework:
        return await orig_func(paths, config, sign_framework=False)

    framework_part = None

    def _get_parts(orig_get_parts, cfg):
        nonlocal framework_part
        result = orig_get_parts(cfg)
        framework_part = result['framework']
        return result

    signing_widevine = False

    def _sign_part(orig_sign_part, sign_paths, sign_config, part):
        nonlocal signing_widevine
        if part is framework_part and not signing_widevine:
            signing_widevine = True
            try:
                GenerateBraveWidevineSigFile(sign_paths, sign_config, part)
            finally:
                signing_widevine = False
        return orig_sign_part(sign_paths, sign_config, part)

    with (
        override_utils.override_scope_function(
            sys.modules[__name__], _get_parts, name='get_parts'
        ),
        override_utils.override_scope_function(
            signing,  # pylint: disable=undefined-variable
            _sign_part,
            name='sign_part',
        ),
    ):
        return await orig_func(paths, config, sign_framework=True)
