// Copyright (c) 2019 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// you can obtain one at https://mozilla.org/MPL/2.0/.

import { getLocale } from './background/api/localeAPI'

// NavigoPlus: also watch characterData. The store switches the install button
// back to "Add to Chrome" by rewriting the label's text node in place (about
// 3-6 s after load, when it shows its "Switch to Chrome" banner); without
// characterData that change never reached the callback, so the label stayed
// "Add to Chrome".
const config = {
  attributes: true,
  childList: true,
  subtree: true,
  characterData: true
}

// NavigoPlus: the Chrome Web Store page (independent of the button-text
// rewrite above) sometimes shows a "Switch to Chrome?" promo dialog
// ("Google recommends using Chrome when using extensions and themes").
// Since this text isn't a fixed string this extension controls (it's
// rendered by the store page itself, not a locale message here like the
// button labels above), match on it loosely and dismiss the dialog rather
// than trying to exact-match every possible wording/locale variant.
const hideSwitchToChromePrompt = () => {
  const marker = 'Switch to Chrome'

  // Prefer a standard ARIA dialog role/<dialog> element containing the
  // marker text - clicking its own close/dismiss control (if present)
  // lets the page clean up any backdrop/overlay itself, which is more
  // reliable than just hiding the dialog node directly.
  const dialogs = document.querySelectorAll('[role="dialog"], [role="alertdialog"], dialog')
  for (const dialog of dialogs) {
    if (!(dialog.textContent || '').includes(marker)) {
      continue
    }
    const dismissButton = dialog.querySelector(
      '[aria-label*="close" i], [aria-label*="dismiss" i], [aria-label*="no thanks" i]'
    ) as HTMLElement | null
    if (dismissButton) {
      dismissButton.click()
    } else {
      (dialog as HTMLElement).style.display = 'none'
    }
    return
  }

  // Fall back to walking up from the matching text node to the nearest
  // fixed-position ancestor (a reliable signal for a modal/overlay layer
  // regardless of the page's actual markup/class names), in case the
  // dialog doesn't use a standard ARIA role.
  const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT)
  let node: Node | null
  while ((node = walker.nextNode()) !== null) {
    if (!node.textContent?.includes(marker)) {
      continue
    }
    let el = node.parentElement
    while (el && el !== document.body) {
      if (getComputedStyle(el).position === 'fixed') {
        el.style.display = 'none'
        return
      }
      el = el.parentElement
    }
  }
}

// NavigoPlus: hide the store's inline "Switch to Chrome to install extensions
// and themes / Install Chrome" banner (shown above the item, separate from the
// "Switch to Chrome?" dialog above). Hide the smallest ancestor of the message
// that also holds the banner's button.
const hideSwitchToChromeBanner = () => {
  const marker = 'Switch to Chrome to install'
  const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT)
  let node: Node | null
  while ((node = walker.nextNode()) !== null) {
    if (!node.textContent?.includes(marker)) {
      continue
    }
    let el = node.parentElement
    while (el && el !== document.body) {
      if (el.querySelector('button, a[href]') &&
          (el.textContent || '').length < 300) {
        el.style.display = 'none'
        break
      }
      el = el.parentElement
    }
  }
}

const callback = () => {
  const buttonQueries = [
    'div.webstore-test-button-label', // https://chrome.google.com/webstore
    'button span[jsname]:not(:empty)' // https://chromewebstore.google.com/
  ]
  for (const button of document.querySelectorAll(buttonQueries.join(','))) {
    const text = button.textContent || ''
    if (text === getLocale('addToChrome')) {
      button.textContent =
        getLocale('addToBrave') || text.replace('Chrome', 'Brave')
    } else if (text === getLocale('removeFromChrome')) {
      button.textContent =
        getLocale('removeFromBrave') || text.replace('Chrome', 'Brave')
    }
  }
  hideSwitchToChromePrompt()
  if (document.body) {
    hideSwitchToChromeBanner()
  }
}

const observer: MutationObserver = new MutationObserver(callback)

// At https://chromewebstore.google.com, "*Chrome" buttons are displayed
// shortly after the first paint, and long before either `DOMContentLoaded` or
// `window.load` fire, so we must start watching for document mutations as soon
// as possible. The performance impact of observing mutations prior to `onload`
// is non-trivial but small (measured at 60ms on a development build).
observer.observe(document, config)
