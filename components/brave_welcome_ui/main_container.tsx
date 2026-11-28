// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'

import DataContext from './state/context'
import { shouldPlayAnimations, initialViewType } from './state/hooks'
import { ViewType } from './state/component_types'

import HelpImprove from './components/help-improve'
import ImportInProgress from './components/import-in-progress'
import Background from './components/background'
import Welcome from './components/welcome'
import Loader from './components/loader'
import HelpWDP from './components/help-wdp'

const SelectBrowser = React.lazy(() => import('./components/select-browser'))
const SelectProfile = React.lazy(() => import('./components/select-profile'))
const SelectTheme = React.lazy(() => import('./components/select-theme'))
const SetupComplete = React.lazy(() => import('./components/setup-complete'))

function MainContainer () {
  const { viewType, setViewType } = React.useContext(DataContext)

  let mainEl = null

  if (viewType === ViewType.ImportSelectBrowser) {
    mainEl = <SelectBrowser />
  }

  if (viewType === ViewType.ImportSelectProfile) {
    mainEl = <SelectProfile />
  }

  if (viewType === ViewType.ImportSelectTheme) {
    mainEl = <SelectTheme />
  }

  if (viewType === ViewType.ImportInProgress) {
    mainEl = <ImportInProgress />
  }

  if (viewType === ViewType.ImportSucceeded) {
    mainEl = <SetupComplete />
  }

  if (viewType === ViewType.ImportFailed) {
    mainEl = <p>Failed...</p>
  }

  if (viewType === ViewType.HelpImprove) {
    mainEl = <HelpImprove />
  }

  if (viewType === ViewType.DefaultBrowser) {
    mainEl = <Welcome />
  }

  if (viewType === ViewType.HelpWDP) {
    mainEl = <HelpWDP />
  }

  // NavigoPlus: import settings first. Start on the import step when another browser's data
  // can be imported, otherwise on the default-browser card; wait for both the background and
  // the list of importable browsers (it arrives asynchronously).
  const { browserProfiles } = React.useContext(DataContext)
  const [backgroundLoaded, setBackgroundLoaded] = React.useState(false)
  React.useEffect(() => {
    if (!backgroundLoaded || viewType !== undefined) return
    const first = initialViewType(browserProfiles)
    if (first !== undefined) setViewType(first)
  }, [backgroundLoaded, browserProfiles, viewType])

  const onBackgroundImgLoad = () => {
    setBackgroundLoaded(true)
  }

  return (
    <Background
      static={!shouldPlayAnimations}
      onLoad={onBackgroundImgLoad}
    >
      <React.Suspense fallback={<Loader />}>
        {mainEl}
      </React.Suspense>
    </Background>
  )
}

export default MainContainer
