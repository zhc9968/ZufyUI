###block_green_start
**Recommended**

- Call `ShowMessage` before showing content; keep or disable closable explicitly for the host workflow.
###block_green_end

###block_orange_start
**Warning**

- The close glyph closes on mouse-down; there is no separate pressed state, only transparent-to-deepened hover.
###block_orange_end

- Both start hidden and reveal content plus the optional close glyph only after `ShowMessage`; the control owns that glyph and never adds a second outer close button.