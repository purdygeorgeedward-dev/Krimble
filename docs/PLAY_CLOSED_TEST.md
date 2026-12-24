# Krimble Google Play closed-test checklist

## Staged for the next build

- Android launcher and store listing draft use **Krimble Photo Editor Pro**. Package ID stays `org.krimble`.
- Welcome, the Help support action and the no-products fallback no longer open Buy Me a Coffee on Android. The Help support action uses the existing in-app Play management flow; the Play subscription and payment logic are unchanged.
- The [privacy-policy draft](../krita/data/aboutdata/krimble-privacy.md) is bundled and reachable from Help → Privacy Policy without an internet connection. The same text needs an approved, stable public page for Play Console; confirm who receives private inquiries and what the site's hosting logs retain before making the policy final. Verify visibility from a fresh install with the subscription gate active.
- The [listing draft](../PLAY_STORE_LISTING.md) has full copy; nothing submitted to Play.

- Dec 24, 2026: the manifest now has a second foreground service, `KeepAliveService` (Don'tCrash), type `specialUse`. Play Console > App content needs its declaration: what it does, the effect if it is interrupted, and a video. Google reviews it and can refuse it. [Requirements](https://support.google.com/googleplay/android-developer/answer/13392821)

## Verified against the existing 1.0.106-beta bundle

- [CI artifacts](https://github.com/purdygeorgeedward-dev/Krimble/actions/runs/50663542774) include the signed AAB. Bundletool validated it. Manifest: `org.krimble`, `versionCode=5050506`, target SDK 36, minimum SDK 24, ARM64 only. The next submitted build must use a code greater than all codes already used in Play and keep the registered upload key.
- The bundle requests `PAGE_ALIGNMENT_16K`. All 359 ARM64 shared libraries have 16 KiB-compatible ELF load segments. Verify the generated splits and on-device behavior on 16 KiB Android as a separate test. [Android 16 KB guidance](https://developer.android.com/guide/practices/page-sizes)
- The AAB is 255,766,754 bytes as delivered by CI. Play Console calculates the actual compressed delivery size; the AAB size is not that measurement. [Size limits](https://support.google.com/googleplay/android-developer/answer/9859372)
- `DocumentSaverService` is the manifest's short foreground service for finishing an in-progress save. Keep the manifest type and answer the Console declaration if presented. Google exempts `shortService` from certain foreground-service use criteria; do not assume what the Console will prompt for. [Foreground-service policy](https://support.google.com/googleplay/android-developer/answer/16559646)

## Assets and Console

1. **Privacy and Data safety.** Publish the reviewed policy at a stable, public non-PDF URL and enter it in Play Console. Don't submit “no data collected” on the strength of the absence of an ads SDK. Check Play Billing 9 and its packaged dependencies, optional feed requests, campaign parameters on outbound news links, hosting logs, and any support data. A bundled library or manifest component is not proof that it transmits data. Verify the final build and the hosting setup before submitting. [Google Play User Data](https://support.google.com/googleplay/android-developer/answer/10144311) · [Data safety](https://support.google.com/googleplay/android-developer/answer/10787469)
2. **Feature graphic.** Supply an approved 1024 × 500 JPEG or opaque 24-bit PNG. No substitute or newly generated art was made.
3. **Icon and screenshots.** The existing [store icon](../packaging/android/apk/ic_launcher-playstore.png) is a 512 × 512 RGBA PNG under 1 MB. The six original JPEGs in [screenshots](../screenshots) are 1600 × 770 or 700 × 1454. They pass Google's 320–3840 px, 8 MB, and 2.3:1 standard-phone file limits. They're not 16:9 or 9:16; supply new captures at those ratios if the Console requests them or for recommendation formats. Review current UI and artwork before uploading. [Play preview asset rules](https://support.google.com/googleplay/android-developer/answer/9866151)
4. **Subscriptions and test accounts.** Confirm `krimblemonthly` has an active base plan in the intended regions. Closed-track access and license testing are separate lists. Add the intended testers to both and use a Google Play test payment method; normal test-track purchases can charge real money. For applicable new personal accounts, Google counts 12 testers opted in continuously for 14 days before applying for production access. [Billing test setup](https://developer.android.com/google/play/billing/test) · [Closed-test requirements](https://support.google.com/googleplay/android-developer/answer/14151465)
5. **Before the test starts.** Build and sign the cumulative candidate, verify the new Help action and removal of payment links, upload only to the intended test track, and review the Console checks and pre-launch report. Do not publish a production release as part of these checks.
