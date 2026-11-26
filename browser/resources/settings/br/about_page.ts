/* Copyright (c) 2020 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { injectStyle } from '//resources/brave/lit_overriding.js'
import { loadTimeData } from '../i18n_setup.js'
import { css } from '//resources/lit/v3_0/lit.rollup.js'
import type { PropertyValues } from '//resources/lit/v3_0/lit.rollup.js'

import { SettingsAboutPageElement } from '../about_page/about_page.js'

injectStyle(SettingsAboutPageElement, css`
  /* NavigoPlus: if the license paragraph is ever blanked in C++ (see
     BraveAddAboutStrings; it is shown again since 2026-11-26, open-source
     compliance), hide its empty section so it leaves no gap. */
  .info-section:has(> .secondary:only-child:empty) {
    display: none;
  }
`)

const extractVersions = (versionElement: Element) => {
  const [ _, braveVersion, chromiumVersion, build ] = versionElement
    .textContent?.match(/(\d+\.\d+(?:\.\d+)*)\D+(\d+\.\d+(?:\.\d+)*)(.*)/) ?? []

  return { braveVersion, build, chromiumVersion }
}

const buildChromiumVersionElement = (chromiumVersion: string) => {
  const chromiumElement = document.createElement('div')
  chromiumElement.classList.add("secondary")
  chromiumElement.textContent = `Chromium: ${chromiumVersion}`

  return chromiumElement
}

const buildNavigoPlusVersionElement = () => {
  const element = document.createElement('div')
  element.classList.add('secondary')
  element.id = 'navigoplus-version'
  // "NavigoPlus 1.97.1": the product version without the Chromium milestone
  // (155.1.97.1), set in C++ by BraveAddAboutStrings.
  element.textContent =
    `NavigoPlus ${loadTimeData.getString('navigoplusVersion')}`
  return element
}

const modifyAboutPage = (root: ShadowRoot) => {
  // NavigoPlus: show "NavigoPlus <version>" and "Chromium: <version>" here, as
  // plain text. Upstream brave turned this line into two lines -- "Brave
  // <version> (Official Build) (64-bit)" plus "Chromium: <version>" -- both
  // wrapped in a link to https://brave.com/latest/. The Brave line and the link
  // are dropped at VMN's request; the NavigoPlus line was added once NavigoPlus
  // started updating itself, so users and support can see which one is
  // installed.
  if (!root.querySelector('#navigoplus-chromium-version')) {
    const version =
      root.querySelector('#updateStatusMessage ~ .secondary')
    if (!version) {
      console.error('[Settings] Could not find version div')
      return
    }

    const { chromiumVersion } = extractVersions(version)
    if (!chromiumVersion) {
      // Leave upstream's text alone rather than render "Chromium: undefined".
      console.error('[Settings] Could not parse Chromium version')
      return
    }
    const chromiumVersionElement = buildChromiumVersionElement(chromiumVersion)
    chromiumVersionElement.id = 'navigoplus-chromium-version'
    version.parentNode?.replaceChild(chromiumVersionElement, version)
    chromiumVersionElement.parentNode?.insertBefore(
      buildNavigoPlusVersionElement(), chromiumVersionElement)
  }

  // Help link shown if update fails
  const updateStatusMessageLink =
    root.querySelector<HTMLAnchorElement>('#updateStatusMessage a')
  if (updateStatusMessageLink) {
    // <if expr="is_win">
    updateStatusMessageLink.href =
      'https://navigoplus.com/help'
    // </if>

    // <if expr="not is_win">
      updateStatusMessageLink.href =
        'https://navigoplus.com/help'
    // </if>
  }
}

// `firstUpdated` is `protected` on ReactiveElement, so reach it through an
// untyped view of the prototype to patch it from outside the class hierarchy.
const proto = SettingsAboutPageElement.prototype as unknown as {
  firstUpdated?: (changedProperties: PropertyValues) => void
}
const originalFirstUpdated = proto.firstUpdated
proto.firstUpdated = function(
    this: SettingsAboutPageElement, changedProperties: PropertyValues) {
  originalFirstUpdated?.call(this, changedProperties)
  if (this.shadowRoot) {
    modifyAboutPage(this.shadowRoot)
  }
}
