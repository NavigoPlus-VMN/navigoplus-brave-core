// Copyright (c) 2022 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import styled from 'styled-components'

export const Box = styled.div`
  position: relative;
  max-width: 800px;
  border-radius: 30px;
  color: white;
  font-family: ${(p) => p.theme.fontFamily.heading};
  display: flex;
  align-items: center;
  flex-direction: column;
  text-align: center;
  /* NavigoPlus: spans the full viewport height so PrivacyCard (now a direct child of Box, see
     index.tsx) has real free space below .view-content to push into via its own margin-top:auto -
     see that rule in PrivacyCard's own styles below. */
  min-height: 100vh;
  /* NavigoPlus: fixed top offset for .view-content, replacing the old margin-top:auto push (which
     moved the whole block, PrivacyCard included, down together). .view-content now sits a fixed
     distance from the top instead - per feedback asking to move the header/buttons up closer to
     the top while leaving PrivacyCard's position alone. This value is not arbitrary: the big
     centered logo (.view-logo-box) pokes 80px above .view-content's own top edge, and must not
     rise above the bottom edge of the top-left brand lockup (.view-brand-box, position:fixed,
     top:32px + its 50px logo = 82px from the real viewport top). 180px top padding here puts the
     big logo's top at 180-80=100px, a clear 18px below the brand lockup's bottom edge - the
     minimum padding that keeps the two logos from visually colliding while sitting as close to
     the top as that constraint allows. */
  padding-top: 180px;
  /* NavigoPlus: small fixed breathing room between PrivacyCard and the literal bottom edge of
     the window. */
  padding-bottom: 20px;
  /* NavigoPlus: minimum guaranteed gap between .view-content and PrivacyCard even in a very short
     window where PrivacyCard's margin-top:auto has no free space left to push into - gap (unlike
     margin) is additive on top of any auto margin, not replaced by it. */
  gap: 40px;

  /* NavigoPlus: this used to be a visible frosted-glass card (white tint +
     blur) behind the logo/text/button. Kept as an invisible element (rather
     than removed outright) since welcome/index.tsx's entrance animation
     still targets it by class name for timing - but with no visible
     background/blur, the content now sits directly on the photo, matching
     the VMN-provided mockup instead of showing a card outline over it. */
  .view-backdrop {
    position: absolute;
    top: 0;
    z-index: 1;
    width: 100%;
    height: 100%;

    &.initial {
      scale: 0.9;
      opacity: 0;
    }
  }

  /* NavigoPlus: top padding brings .view-title closer to the big centered logo above it
     (originally 100px) per user feedback asking for the title to sit a bit tighter under
     the logo. */
  .view-header-box {
    display: grid;
    grid-template-columns: 0.2fr 1.5fr 0.2fr;
    padding: 80px 40px 50px 40px;
  }

  .view-content {
    position: relative;
    z-index: 3;

    // We define an initial state here if animations are enabled
    &.initial {
      transform: translateY(20px);
      opacity: 0;
    }
  }

  .view-details {
    grid-column: 2;
  }

  /* NavigoPlus: title/desc are explicitly black per the VMN mockup, overriding this Box's
     ambient color:white above (which is still needed as the inherited default for the
     Maybe later button below, via --leo-button-color's currentColor fallback). */
  .view-title {
    font-weight: 600;
    font-size: 40px;
    margin: 0 0 18px 0;
    color: #000000;
  }

  .view-desc {
    font-weight: 400;
    font-size: 20px;
    margin: 0;
    color: #000000;
  }

  /* NavigoPlus: top-left brand lockup, independent of the big centered .view-logo-box below.
     Uses position:fixed (viewport-relative), not absolute - Box itself is a centered,
     narrower-than-viewport column (max-width:800px), so position:absolute here would anchor
     to Box's own top-left corner (wherever that centered column happens to start), not the
     actual page/window corner the mockup shows it pinned to. */
  .view-brand-box {
    position: fixed;
    top: 32px;
    left: 32px;
    z-index: 4;
    display: flex;
    align-items: center;
    gap: 12px;

    img {
      width: 50px;
      height: 50px;
    }

    span {
      font-size: 28px;
      font-weight: 700;
      color: #0f172a;
    }
  }

  .view-logo-box {
    width: 150px;
    height: auto;
    position: absolute;
    top: calc(-160px / 2);
    left: calc(50% - 160px/2);
    z-index: 2;

    img {
      width: 100%;
      height: auto;
    }
  }

  &.brave-origin .view-logo-box {
    top: calc(-70px);
    left: calc(50% - 80px);
  }
`

export const ActionBox = styled.div`
  display: flex;
  flex-direction: column;
  grid-gap: 10px;
  padding: 0 40px;
  max-width: 450px;
  margin: 0 auto 40px auto;

  button {
    color: white;
  }
`

/* NavigoPlus: the leo-button "filled" kind's default background is a pale
   lavender (Leo's own theme token, --leo-color-button-background) - too
   low-contrast against a photo background and not the vivid brand blue in
   VMN's mockup for this page. leo-button computes its actual palette from
   --leo-button-color (see button.svelte's --primary-color), not from
   --background/--color directly - those are internal, already-computed
   outputs and setting them directly has no effect. Wrapping just this one
   button (rather than a bare element/attribute selector) sidesteps any
   uncertainty about whether the "kind" prop is reflected as a real HTML
   attribute on the underlying custom element.  */
export const PrimaryButtonBox = styled.div`
  --leo-button-color: #3579FD;
  /* NavigoPlus: --icon-gap is the Leo button's own spacing control between its icon slots and
     the text content (button.svelte's ".content" padding) - overriding it here widens the gap
     around the gear icon specifically, without touching Leo's per-size defaults globally. */
  --icon-gap: 14px;
`

/* NavigoPlus: "Maybe later" (kind="plain-faint") has no background of its own - its text color
   comes from button.svelte's `.isPlainFaint` rule: `--primary-color: var(--leo-button-color,
   currentColor)` with no override falls back to the ambient/inherited `color` (white, from
   this file's Box). Without this wrapper it rendered white-on-white-ish against the photo;
   giving it the same explicit --leo-button-color as the primary button made its text the
   brand blue instead, matching the VMN mockup.
   158.1.100.2 (owner, 2026-12-09): the text is white now (was #3579FD), set explicitly rather
   than inherited so it doesn't depend on the Box's ambient color. */
export const SecondaryButtonBox = styled.div`
  --leo-button-color: #FFFFFF;
`

/* NavigoPlus: privacy reassurance card below "Maybe later" per the VMN mockup - a white rounded
   card with a shield icon on the left and a title + description on the right.
   Tried position:fixed anchored to the viewport bottom at one point (to push it "closer to the
   bottom of the page"), but that broke down in a non-maximized/smaller window: "near the window's
   physical bottom edge" and "below Maybe later" are two different reference frames, and in a
   shorter window the fixed-position card ended up overlapping/crowding Maybe later instead of
   sitting clearly below it. Now a direct child of Box (sibling of .view-content, see index.tsx),
   not nested inside ActionBox any more - moved out so its position can be controlled independently
   of the header/buttons above it: margin-top:auto here claims all the free space left in Box's
   100vh height after .view-content's fixed top offset, pushing just this card down toward the
   bottom regardless of where .view-content ends up. Horizontal centering no longer needs the
   negative-margin padding-reclaim trick from when this lived inside ActionBox's own
   "padding: 0 40px" - as a direct Box child it only needs align-self:center (Box's own
   align-items:center would already center it, align-self is just explicit). Uses the leo-icon
   custom element's own --leo-icon-size/--leo-icon-color properties directly (not ambient
   color/currentColor) for the same reason the button-color fixes above do: it's the robust,
   explicit override point rather than relying on inheritance that happens to produce the right
   color today. */
export const PrivacyCard = styled.div`
  display: flex;
  align-items: center;
  align-self: center;
  gap: 14px;
  padding: 16px 20px;
  /* NavigoPlus: pushes this card to the bottom of Box's 100vh height independently of
     .view-content's position - see the comment above for why this replaced the old fixed
     margin-top value and the ActionBox-padding-reclaiming negative horizontal margins. */
  margin-top: auto;
  max-width: 500px;
  background: rgba(255, 255, 255, 0.95);
  border-radius: 16px;
  box-shadow: 0 4px 16px rgba(0, 0, 0, 0.12);
  text-align: left;

  /* NavigoPlus: inline SVG (see index.tsx) instead of <Icon name="shield" /> - the standalone
     leo-icon custom element rendered invisible here for reasons not fully diagnosed. Plain SVG
     with fill="currentColor" picks up this color declaration via normal CSS inheritance. Sized
     to roughly match the height of the two-line title+description text block next to it (title
     ~18px + 2px margin + two 13px/1.35 description lines ~35px ≈ 55px total). */
  .privacy-card-icon {
    width: 54px;
    height: 54px;
    color: #3579FD;
    flex-shrink: 0;
  }

  /* NavigoPlus: thin vertical divider between the icon and the title/description column, per
     user feedback asking for a visible separation between them. */
  .privacy-card-divider {
    align-self: stretch;
    width: 1px;
    background: #e2e5ea;
    flex-shrink: 0;
  }

  .privacy-card-title {
    margin: 0 0 2px 0;
    font-size: 15px;
    font-weight: 600;
    color: #1b2028;
  }

  .privacy-card-desc {
    margin: 0;
    font-size: 13px;
    font-weight: 400;
    color: #5b6572;
    line-height: 1.35;
    /* NavigoPlus: guarantees exactly the two forced lines from the <br/> in index.tsx never
       wrap further into a third line, regardless of available width - white-space:nowrap only
       suppresses natural wrapping at spaces, it doesn't affect the explicit <br/> break. */
    white-space: nowrap;
  }
`
