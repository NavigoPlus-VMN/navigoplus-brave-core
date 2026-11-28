// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import { BrowserProfile, ImportDataBrowserProxyImpl } from '../api/welcome_browser_proxy'
import { loadTimeData } from '$web-common/loadTimeData'
import { BrowserType, ViewType } from './component_types'
import DataContext from './context'

const browserList = Object.values(BrowserType)

export const getValidBrowserProfiles = (profiles: BrowserProfile[]) => {
  const getBrowserName = (toFind: string) => {
    // TODO(tali): Add exact matching for cases like "Chrome" vs "Chrome Canary"
    return browserList.find(browser => toFind.includes(browser))
  }

  let results = profiles
    .filter((profile) => profile.name !== 'Bookmarks HTML File')
    .map((profile) => {
      const browserType = getBrowserName(profile.name)
      // Introducing a new property here
      return { ...profile, browserType }
    })

  return results
}

export function useInitializeImportData () {
  const [browserProfiles, setProfiles] = React.useState<BrowserProfile[] | undefined>(undefined)

  React.useEffect(() => {
    const fetchAllBrowserProfiles = async () => {
      const res = await ImportDataBrowserProxyImpl.getInstance().initializeImportDialog()
      const validProfiles = getValidBrowserProfiles(res)
      setProfiles(validProfiles)
    }

    fetchAllBrowserProfiles()
  }, [])

  return {
    browserProfiles
  }
}

export function useProfileCount () {
  const profileCountRef = React.useRef(0)

  const incrementCount = () => {
    profileCountRef.current++
  }

  const decrementCount = () => {
    profileCountRef.current--
  }

  return {
    profileCountRef,
    incrementCount,
    decrementCount
  }
}

export const shouldPlayAnimations = loadTimeData.getBoolean('hardwareAccelerationEnabledAtStartup') &&
    !window.matchMedia('(prefers-reduced-motion: reduce)').matches

// This hook is a kind of finite state machine that helps transition between view types.
// It's intended to put transition logic in one place, so that we can easily understand
// what's going on and add or remove a state from the graph.
// Returns three transition functions: forward(), back() and skip().
interface ViewTypeState {
  forward: ViewType;
  back?: ViewType;
  skip?: ViewType;
  fail?: ViewType;
}

export function useViewTypeTransition(currentViewType: ViewType | undefined) : ViewTypeState {
  const { browserProfiles, currentSelectedBrowserProfiles} = React.useContext(DataContext)

  const states = React.useMemo(() => {
    // <if expr="is_brave_origin_branded">
    // Brave Origin: skip HelpWDP (Web Discovery) but still show HelpImprove
    const nextAfterImport = ViewType.HelpImprove
    // <else>
    // Skip HelpWDP only if web discovery is managed
    const isWebDiscoveryEnabledManaged =
        loadTimeData.getBoolean('isWebDiscoveryEnabledManaged')
    const nextAfterImport = isWebDiscoveryEnabledManaged ?
        ViewType.HelpImprove : ViewType.HelpWDP
    // </if>

    // NavigoPlus (owner request, 2026-11-28): import settings FIRST. When another browser's
    // data can be imported, the flow starts on ImportSelectBrowser (see initialViewType below)
    // and every end of the import steps (done, failed, skipped) leads to the "Make NavigoPlus
    // your default browser" card; that card then continues to the old after-import steps.
    // With nothing to import the flow starts on the default-browser card as before, followed
    // by the theme step.
    const hasImportableProfiles = !!browserProfiles && browserProfiles.length > 0
    const afterDefaultBrowser = nextAfterImport
    return {
      [ViewType.DefaultBrowser]: {
        forward: hasImportableProfiles ?
            afterDefaultBrowser : ViewType.ImportSelectTheme
      },
      [ViewType.ImportSelectTheme]: {
        forward: afterDefaultBrowser
      },
      [ViewType.ImportSelectBrowser]: {  // The initial state view (NavigoPlus)
        forward: currentSelectedBrowserProfiles &&
            currentSelectedBrowserProfiles.length > 1 ?
            ViewType.ImportSelectProfile : ViewType.ImportInProgress,
        skip: ViewType.DefaultBrowser,
      },
      [ViewType.ImportSelectProfile]: {
        forward: ViewType.ImportInProgress,
        back: ViewType.ImportSelectBrowser
      },
      [ViewType.ImportInProgress]: {
        forward: ViewType.ImportSucceeded,
        fail: ViewType.ImportFailed,
      },
      [ViewType.ImportSucceeded]: {
        forward: ViewType.DefaultBrowser  // NavigoPlus: import first
      },
      [ViewType.ImportFailed]: {
        forward: ViewType.DefaultBrowser  // NavigoPlus: import first
      },
      [ViewType.HelpWDP]: {
        forward: ViewType.HelpImprove
      },
      [ViewType.HelpImprove]: {
        forward: ViewType.HelpImprove   // The end state view
      },
    }
  }, [browserProfiles, currentSelectedBrowserProfiles])

  return states[currentViewType?? ViewType.DefaultBrowser]
}

// NavigoPlus: the first view of the Welcome flow (import settings first). Undefined until the
// list of importable browsers has arrived.
export function initialViewType(
    browserProfiles: unknown[] | undefined): ViewType | undefined {
  if (browserProfiles === undefined) return undefined
  return browserProfiles.length > 0 ?
      ViewType.ImportSelectBrowser : ViewType.DefaultBrowser
}
