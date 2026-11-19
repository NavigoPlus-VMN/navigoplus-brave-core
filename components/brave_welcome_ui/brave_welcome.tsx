// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { createRoot } from 'react-dom/client'
import { initLocale } from 'brave-ui'
import StyledComponentsProvider from '$web-common/StyledComponentsProvider'
import { setIconBasePath } from '@brave/leo/react/icon'

import { loadTimeData } from '$web-common/loadTimeData'

// NavigoPlus: without this, leo-icon falls back to its default '/icons' base
// path (relative to the WebUI's own origin, e.g. chrome://welcome/icons/...),
// which 404s - the icon's mask-image then fails to load and it renders as an
// invisible 24x24 box instead of an error. Every other Leo-icon-using WebUI
// page in this tree (new_tab, rewards, wallet, shields, etc.) sets this to
// the shared chrome://resources/brave-icons path; welcome was missing it
// because it's the only screen here that uses <Icon> at all.
setIconBasePath('chrome://resources/brave-icons')

import BraveCoreThemeProvider from '$web-common/BraveCoreThemeProvider'

import MainContainer from './main_container'
import DataContextProvider from './state/data-context-provider'

function App () {
  return (
    <DataContextProvider>
      <BraveCoreThemeProvider>
        <MainContainer />
      </BraveCoreThemeProvider>
    </DataContextProvider>
  )
}

function initialize () {
  initLocale(loadTimeData.data_)
  const root = createRoot(document.getElementById('root')!)
  root.render(
    <StyledComponentsProvider>
      <App />
    </StyledComponentsProvider>,
  )
}

document.addEventListener('DOMContentLoaded', initialize)
