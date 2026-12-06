// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import * as React from 'react'
import * as S from './style'

import classnames from '$web-common/classnames'
import { getLocale } from '$web-common/locale'
import { loadTimeData } from '$web-common/loadTimeData'
import Button from '@brave/leo/react/button'
import Icon from '@brave/leo/react/icon'

import { WelcomeBrowserProxyImpl, DefaultBrowserBrowserProxyImpl, P3APhase } from '../../api/welcome_browser_proxy'
import WebAnimationPlayer from '../../api/web_animation_player'

import DataContext from '../../state/context'
import { shouldPlayAnimations, useViewTypeTransition } from '../../state/hooks'

// Logo is copied at build time based on branding (see BUILD.gn)
import braveLogoUrl
  from 'gen/brave/components/brave_welcome_ui/welcome_logo@2x.webp'

function Welcome () {
  const { viewType, setViewType, scenes } = React.useContext(DataContext)
  const { forward } = useViewTypeTransition(viewType)

  const ref = React.useRef<HTMLDivElement>(null)
  let logoShadowFilter =
    'drop-shadow(7px 2px 5px rgba(14, 1, 41, 0.2)) drop-shadow(14px 3px 10px rgba(32, 5, 89, 0.3)) drop-shadow(20px 3px 15px rgba(37, 7, 87, 0.2)) drop-shadow(25px 5px 30px rgba(25, 3, 73, 0.1)) drop-shadow(50px 4px 50px rgba(19, 3, 40, 0.1))'
  // <if expr="is_brave_origin_branded">
  logoShadowFilter =
    'drop-shadow(7px 2px 5px rgba(0, 0, 0, 0.2)) drop-shadow(14px 3px 10px rgba(0, 0, 0, 0.3)) drop-shadow(20px 3px 15px rgba(0, 0, 0, 0.2)) drop-shadow(25px 5px 30px rgba(0, 0, 0, 0.1)) drop-shadow(50px 4px 50px rgba(0, 0, 0, 0.1))'
  // </if>

  const isDefaultBrowserDisabledByPolicy =
    loadTimeData.getBoolean('isDefaultBrowserDisabledByPolicy')

  const goForward = () => setViewType(forward)

  const handleSetAsDefaultBrowser = () => {
    DefaultBrowserBrowserProxyImpl.getInstance().setAsDefaultBrowser()
    goForward()
    WelcomeBrowserProxyImpl.getInstance().recordP3A(P3APhase.Import)
    scenes?.s1.play()
  }

  const handleSkip = () => {
    WelcomeBrowserProxyImpl.getInstance().recordP3A(P3APhase.Import)
    goForward()
    scenes?.s1.play()
  }

  React.useEffect(() => {
    if (!ref.current) return
    if (!shouldPlayAnimations) return

    const logoBoxEl = ref.current.querySelector('.view-logo-box')
    const backdropEl = ref.current.querySelector('.view-backdrop')
    const contentEl = ref.current.querySelector('.view-content')

    const s1 = new WebAnimationPlayer()

    s1.to(logoBoxEl, {
        transform: 'translateY(-20px)',
        filter: logoShadowFilter
        }, { fill: 'forwards', easing: 'ease-out' })
      .to(backdropEl, { scale: 1, opacity: 1 }, { duration: 250, delay: 200, easing: 'ease-out' })
      .to(contentEl, { transform: 'translateY(0px)', opacity: 1 }, { duration: 250, delay: 200, easing: 'ease-out' })

    s1.play()

    return () => {
      s1.finish()
      s1.cancel()
    }
  }, [])

  return (
    <S.Box
      ref={shouldPlayAnimations ? ref : null}
      // <if expr="is_brave_origin_branded">
      className="brave-origin"
      // </if>
    >
      {/* NavigoPlus: small logo + wordmark lockup pinned to the top-left corner, per the VMN
          mockup - independent of the big centered logo below, which has its own entrance
          animation and sizing. */}
      <div className="view-brand-box">
        <img src={braveLogoUrl} />
        <span>NavigoPlus</span>
      </div>
      <div className={classnames({ 'view-content': true, 'initial': shouldPlayAnimations })}>
        {/* NavigoPlus: moved inside .view-content (was a direct sibling of it, anchored to Box's
            own top edge) so this logo's position:absolute tracks wherever .view-content actually
            renders - see the comment on .view-content's margin-top in style.ts for why that
            matters: when .view-content is pushed down via margin-top:auto, a logo still anchored
            to Box's literal top edge gets left behind (and can clip off-screen if Box has no
            headroom above it), while anchoring to .view-content itself moves the logo along with
            the content it's meant to sit above, regardless of where that ends up vertically. */}
        <div className="view-logo-box">
          <img src={braveLogoUrl} />
        </div>
        <div className="view-header-box">
          <div className="view-details">
            {/* NavigoPlus: title/subtitle render as two hard lines to match the VMN mockup's
                fixed line break, rather than relying on CSS to auto-wrap at the container width. */}
            <h1 className="view-title">
              {getLocale('braveWelcomeTitleLine1')}<br />
              {getLocale('braveWelcomeTitleLine2')}
            </h1>
            <p className="view-desc">
              {getLocale('braveWelcomeDescLine1')}<br />
              {getLocale('braveWelcomeDescLine2')}
            </p>
          </div>
        </div>
        <S.ActionBox>
          {/* NavigoPlus (158): Brave's "default browser disabled by policy" case (1.100) kept, in the
              NavigoPlus button style; otherwise our set-default / maybe-later buttons. */}
          {isDefaultBrowserDisabledByPolicy ? (
            <S.PrimaryButtonBox>
              <Button
                kind="filled"
                onClick={handleSkip}
                size="jumbo"
              >
                {getLocale('braveWelcomeNextButtonLabel')}
                <Icon name="arrow-right" slot="icon-after" />
              </Button>
            </S.PrimaryButtonBox>
          ) : (
            <>
            <S.PrimaryButtonBox>
              {/* NavigoPlus: "jumbo" is Leo's next built-in size step up from "large"
                  (min-height 60px vs 52px) - matches the "a little bit bigger" request without
                  custom CSS overrides. */}
              <Button
                kind="filled"
                onClick={handleSetAsDefaultBrowser}
                size="jumbo"
              >
                <Icon name="settings" slot="icon-before" />
                {getLocale('braveWelcomeSetDefaultButtonLabel')}
                <Icon name="arrow-right" slot="icon-after" />
              </Button>
            </S.PrimaryButtonBox>
            <S.SecondaryButtonBox>
              <Button
                kind="plain-faint"
                onClick={handleSkip}
                size="large"
              >
                {getLocale('braveWelcomeMaybeLaterButtonLabel')}
              </Button>
            </S.SecondaryButtonBox>
            </>
          )}
        </S.ActionBox>
      </div>
      {/* NavigoPlus: moved out of ActionBox/.view-content to be a direct sibling of it, so its
          vertical position can be controlled independently (margin-top:auto in style.ts) from the
          header/buttons above - per feedback asking to keep this card's position fixed near the
          bottom while moving everything else up toward the top. The shield is inlined as a plain
          SVG (same path data as Leo's icons/shield.svg) with fill="currentColor" rather than using
          <Icon name="shield" /> - the standalone (non-slotted) leo-icon custom element rendered
          completely invisible here for reasons not fully diagnosed (the gear/arrow icons both work
          fine, but both are slotted inside a <Button>; this is the only standalone, non-slotted
          <Icon> usage on this page). Inlining sidesteps the web-component/masking mechanism
          entirely for this one decorative icon, which doesn't need any of Leo's interactive button
          behavior anyway. */}
      <S.PrivacyCard>
        <svg
          className="privacy-card-icon"
          xmlns="http://www.w3.org/2000/svg"
          viewBox="0 0 24 24"
          fill="none"
        >
          <path
            fill="currentColor"
            fillRule="evenodd"
            clipRule="evenodd"
            d="M11.905 3.62 5.486 6.473a.23.23 0 0 0-.138.214v4.31c0 4.275 2.884 8.22 6.652 9.346 3.768-1.125 6.653-5.07 6.653-9.346v-4.31a.23.23 0 0 0-.14-.214L12.096 3.62a.23.23 0 0 0-.19 0m-.65-1.462a1.83 1.83 0 0 1 1.49 0l6.419 2.853c.662.294 1.089.95 1.089 1.676v4.31c0 5.089-3.521 9.848-8.253 11.003-4.731-1.155-8.252-5.914-8.252-11.003v-4.31c0-.725.426-1.382 1.089-1.676z"
          />
        </svg>
        <div className="privacy-card-divider" />
        <div className="privacy-card-text">
          <p className="privacy-card-title">{getLocale('braveWelcomePrivacyCardTitle')}</p>
          <p className="privacy-card-desc">
            {getLocale('braveWelcomePrivacyCardDescLine1')}<br />
            {getLocale('braveWelcomePrivacyCardDescLine2')}
          </p>
        </div>
      </S.PrivacyCard>
      <div className={classnames({ 'view-backdrop': true, 'initial': shouldPlayAnimations })} />
    </S.Box>
  )
}

export default Welcome
