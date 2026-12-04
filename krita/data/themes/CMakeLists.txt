########### install files ###############

if (FOUNDATION_BUILD)
    install(FILES
        # BreezeDark.colors   # Krimble 2026-11-29 11:05 MST (George: "Kill breeze everywhere."): no longer installed
        # BreezeHighContrast.colors   # Krimble 2026-11-29 11:05 MST (George: "Kill breeze everywhere."): no longer installed
        # BreezeLight.colors   # Krimble 2026-11-29 11:05 MST (George: "Kill breeze everywhere."): no longer installed
         ${schemefiles} DESTINATION ${KDE_INSTALL_DATADIR}/color-schemes
)
endif()

install(FILES
# Krimble 2026-11-15: George: "No theme should have the word Krita in it." The theme files are named Krimble*.colors; the old themes are deleted.
KrimbleBlueGray.colors
KrimbleDarkGray.colors   # Krimble 2026-11-15: the theme "Krimble Dark Gray" (flat, no bevels)
KrimblePainted.colors
KrimbleLight.colors      # Krimble 2026-11-22: the light theme
KrimbleModern.colors   # Krimble 2026-11-29: the theme "Dark Modern" (from fork-1.0.71)
KrimbleModernLight.colors   # Krimble 2026-11-29: the theme "Light Modern"
KrimbleCharcoal.colors   # Krimble 2026-11-29: the theme "Charcoal" (from fork-1.0.71)
KrimbleBlackAndWhite.colors   # Krimble 2026-12-01 (.85, from .86; George: "Once the theme is complete, it should go to both." "Yes. I think so."): the theme "Black and White"
KrimbleBrimstone.colors   # Krimble 2026-12-04 (.85, from .86; George, Dec 1: "I'd also like to try the Brimstone theme concept again. The grey shaded buttons in toolbox would be ideal for that." Dec 4: "Go. Do it all."): the theme "Brimstone"
# KrimbleCyber.colors   # Krimble 2026-11-29 10:54 MST (George: "Cyber theme should already be gone." "Kill it. Novelty crap."): no longer installed
 ${schemefiles} DESTINATION ${KDE_INSTALL_DATADIR}/color-schemes
)

