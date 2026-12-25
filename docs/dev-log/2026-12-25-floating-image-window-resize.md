# December 25, 2026 — floating image-window resizing

George reports that the bottom-right grip hits a wall and that edges do not work either. He explicitly requires no hard-coded window size limits for image windows.

The grip previously imposed a 200 × 120 logical-pixel minimum even when Qt's actual MDI window minimum was smaller. The MDI-only grip now uses the same dynamic explicit minimum or minimum-size hint and actual maximum as Qt's native edge resize. No new screen-bound or fixed window-size limit. Other dialogs and tool panels retain their original sizing.

The Qt 5 MDI implementation chooses its resize operation during a no-button mouse move, before mouse press. Android touch can begin at a frame edge with no prior hover. The existing Krimble MDI subclass primes that native operation using the actual press location, strictly for normal floating windows and the existing frame. Native edge sizing, frame geometry, and rubber-band settings remain in place; tabbed/maximized/minimized windows are unchanged. Resizing over a virtual-screen dot no longer triggers a send-to-screen action.

Verification: four modeled bound cases passed, including shrinking below the former floor and resizing beyond ordinary viewport sizes. The Qt source confirms the press/move sequence; this is a source-based fix, not an Android reproduction. Verify first-touch drag on all sides and corner, both directions, opposite-edge anchor, virtual screen behavior and tabbed mode on the phone.
