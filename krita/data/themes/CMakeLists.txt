########### install files ###############

if (FOUNDATION_BUILD)
    install(FILES
         ${schemefiles} DESTINATION ${KDE_INSTALL_DATADIR}/color-schemes
)
endif()

install(FILES
# Krimble 2026-11-15: George: "No theme should have the word Krita in it." The theme files are named Krimble*.colors; the old themes are deleted.
KrimbleBlueGray.colors
KrimbleWarmGray.colors   # Krimble 2026-11-15: the theme "Krimble Warm Gray" (flat, no bevels; named Dark Gray until Nov 28 2026)
KrimblePainted.colors
KrimbleBlackAndWhite.colors   # Krimble 2026-11-28: the theme "Black and White" (one-bit early desktop look)   (parked 2026-11-28; back 2026-11-29, George: "Alter it and add it back." "The two I want to develop are black&white and modern.")
# KrimbleBrimstone.colors   # Krimble 2026-11-28: the theme "Brimstone" (early-1990s desktop look)   (parked on branch themes-parked, 2026-11-28)
# KrimbleBrimstone.colors   # Krimble 2026-12-04: Brimstone back
# Krimble 2026-12-07 5:40 PM MST ("Venus in Furs sucks. Remove it."): Brimstone (shown as Venus in Furs) is no longer installed, so it leaves the theme list; a saved choice falls back to Mauve. The file and its code stay.
KrimbleCharcoal.colors   # Krimble 2026-11-28: the theme "Charcoal" (the industry standard's pre-Spectrum dark interface)   (parked 2026-11-28; back 2026-11-29)
KrimbleModern.colors   # Krimble 2026-11-28: the theme "Modern" (the industry standard's optional modern interface)   (parked 2026-11-28; back 2026-11-29, George: "Alter it and add it back." "The two I want to develop are black&white and modern.")
KrimbleModernLight.colors   # Krimble 2026-11-29: the theme "Light Modern"; KrimbleModern.colors is now "Dark Modern"
 ${schemefiles} DESTINATION ${KDE_INSTALL_DATADIR}/color-schemes
)

