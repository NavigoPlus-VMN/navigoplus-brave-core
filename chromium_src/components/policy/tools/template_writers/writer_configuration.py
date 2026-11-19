# Copyright (c) 2022 The Brave Authors. All rights reserved.
# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this file,
# You can obtain one at https://mozilla.org/MPL/2.0/.

import override_utils

@override_utils.override_function(globals())
def GetConfigurationForBuild(original_function, defines):
    base = original_function(defines)
    merged = _merge_dicts(_BRAVE_VALUES, base)

    # Remove Google.Policies namespace. Microsoft.Policies.Windows remains, as it is hardcoded in admx_writer.py.
    merged.pop('admx_using_namespaces', None)

    return merged


# NavigoPlus: this only feeds the generated .admx/.adml Group Policy
# templates (for IT admins to import into gpedit.msc), not the browser's own
# runtime policy reading - that's controlled separately by CHROMIUM_POLICY_KEY
# in ../generate_policy_source.py, which must use the same registry path as
# reg_mandatory_key_name below or a generated ADMX template would configure a
# key the browser never actually reads.
_BRAVE_VALUES = {
    'build': 'navigoplus',
    'app_name': 'NavigoPlus',
    'doc_url': 'https://support.brave.app/hc/en-us/articles/360039248271-Group-Policy',
    'frame_name': 'NavigoPlus Frame',
    'webview_name': 'NavigoPlus WebView',
    'win_config': {
        'win': {
            'reg_mandatory_key_name': 'Software\\Policies\\NavigoPlus\\NavigoPlus',
            'reg_recommended_key_name': 'Software\\Policies\\NavigoPlus\\NavigoPlus\\Recommended',
            'mandatory_category_path': ['Cat_Brave', 'brave'],
            'recommended_category_path': ['Cat_Brave', 'brave_recommended'],
            'category_path_strings': {
                'Cat_Brave': 'NavigoPlus',
                'brave': 'NavigoPlus',
                'brave_recommended': 'NavigoPlus - {doc_recommended}'
            },
            'namespace': 'NavigoPlus.Policies.NavigoPlus',
        },
    },
    'admx_prefix': 'navigoplus',
    'linux_policy_path': '/etc/navigoplus/policies/',
    'bundle_id': 'com.navigoplus.ios.core',
}

def _merge_dicts(src, dst):
    result = dict(dst)
    for k, v in src.items():
        result[k] = _merge_dicts(v, dst.get(k, {})) if isinstance(v,
                                                                  dict) else v
    return result
