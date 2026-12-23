# JUCE licensing decision — pinned JUCE 7.0.12

## Version used by this branch

The audio-engine foundation pins **JUCE 7.0.12** to match the existing MixAura Vocal Studio source project. This version is governed by the official JUCE 7 End User Licence Agreement (EULA), not the later JUCE 8/9 terms.

Official reference: https://juce.com/legal/juce-7-license/

The JUCE 7 EULA lists these tiers:
- **JUCE Personal:** free, one developer seat, application revenue limit of USD 50,000 gross.
- **JUCE Indie:** paid, application revenue limit of USD 500,000 gross.
- **JUCE Pro:** paid, no revenue limit.
- **JUCE Educational:** restricted to qualifying educational use.

Under the JUCE 7 EULA, if the applicable Personal revenue limit is exceeded, continued distribution requires upgrading to an eligible paid tier or licensing the application under GNU GPLv3 as described by the EULA. GPLv3 distribution has source-availability and reciprocal licensing obligations. Review the full EULA and your actual business/revenue situation before release.

**Important:** JUCE Personal/Educational requires the JUCE splash screen to remain enabled under the JUCE 7 EULA. The SONIVEX CMake configuration therefore does not define `JUCE_DISPLAY_SPLASH_SCREEN=0`. Do not remove the splash screen unless the licence tier permits it.

## Support lifecycle

JUCE's official security page lists JUCE 7.0.x security support through **21 June 2027**. Because this is close, JUCE 7.0.12 is being used as a compatibility baseline for the existing source, not as an indefinite production target.

Before commercial release:
1. Audit the complete MixAura and AT007 source licences and ownership.
2. Decide whether to stay on JUCE 7 under an eligible licence or migrate to a supported JUCE 9 release.
3. If migrating, rebuild and regression-test every integrated module, preset, host parameter, state restore, and VST3 behaviour.
4. Confirm the correct JUCE licence tier for the business and every developer seat.
5. Keep JUCE notices and third-party asset licences in the distribution.

JUCE's current product/licensing page: https://juce.com/get-juce/
JUCE security support table: https://juce.com/security/

This document is a technical checklist, not legal advice. The JUCE EULA is the binding contract.
