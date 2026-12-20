# Krimble: darken the Recent Files start screen in Mauve

**Rule #1: Questions are not instructions.**

The requested surface is the start-screen background behind Recent Files, not the toolbar. Removed the earlier toolbar rule. An empty/general scroll-content style made the page transparent, so the menu bar and the start page could appear as one mass. An Android Mauve-only selector now gives the start page its own dark mauve fill (#232438). The selector uses the welcome page's actual object name inside its scroll viewport. It leaves the menu bar, toolbar, documents, list item styling and other themes alone. Recent Files was not moved or hidden.

Verified using Qt 5 with the production theme rules and the matching scroll-area hierarchy. The composed start page previously showed the menu color (#505378); it now renders #232438 while the menu stays #505378. Also verified that the unrelated scrollbar content and Blue theme are unchanged, and that the toolbar returns to its pre-change fill. Android phone verification remains; no APK built.
