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
# Brimstone is listed as Venus in Furs. Previously parked; restore the unchanged palette for the requested Venus chrome fixes.
KrimbleBrimstone.colors
KrimbleCharcoal.colors   # Krimble 2026-11-28: the theme "Charcoal" (the industry standard's pre-Spectrum dark interface)   (parked 2026-11-28; back 2026-11-29)
KrimbleModern.colors   # Krimble 2026-11-28: the theme "Modern" (the industry standard's optional modern interface)   (parked 2026-11-28; back 2026-11-29, George: "Alter it and add it back." "The two I want to develop are black&white and modern.")
KrimbleModernLight.colors   # Krimble 2026-11-29: the theme "Light Modern"; KrimbleModern.colors is now "Dark Modern"
 ${schemefiles} DESTINATION ${KDE_INSTALL_DATADIR}/color-schemes
)

