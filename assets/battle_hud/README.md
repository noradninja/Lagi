# Battle HUD widescreen extensions (approved revision 2)

Native packed 4bpp, high nibble first, index 0 transparent. Original RGB555 LUT remains in BATTLE.CGB (relative CMDCOLR 0x2ED0); no replacement palette. Original disc pixels are preserved at x=64, y=8 (upper) or y=0 (lower). Combined artwork, no external files required at runtime.

| Asset | Size | Native offset from original XA,YA | SHA256 |
|---|---|---|---|
| upper_left_decoration.4bpp | 96x40 | -64,-8 | 01f1768cbb1d1d7a818cf02cfc0c821d28a943ae61d8021df9216a648aa31120 |
| bottom_left_connector.4bpp | 104x75 | -64,0 | 9ac2ce62df71fe5fa3b3b6c8492b10faad3d77d3a5a4cfcbd3c6ddfb8c321b53 |

Experimental widescreen presentation artwork, not part of the original disc. Keep original 4:3 positions, palette, commands and native animation. Runtime substitution is opt-out and must fail back to original artwork if the source does not match.
