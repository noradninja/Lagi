# Pgoraias attack-row data and selection

Disc 1 BTL_A5.PRG, load base 06054000. The subbattle 15 actor descriptor at 060ADEC0 points at two 36-byte rows, 060ADE78 and 060ADE9C. Each row has an initialization callback, four quadrant-specific attack descriptors, four change thresholds, four next-row indices, packed quadrant status at +30 and turn interval at +32.

The selection routine at 0607EF4A..0607F06E uses the original relative quadrant table 060B4420. It obtains the attack descriptor from the current row BEFORE changing the row. Nonzero thresholds increment the appropriate counter; when reached, record the old row, select the next row (FF retains current row), reset all four counters and apply the new turn interval. Only then does it inspect attack type +8 and skip dispatch for type 1. In this encounter there is only group zero; the generic multi-group ordering routine is not required for this selector.

Rows have intervals 120 and 30, both status 3F. Row zero thresholds 0,0,1,0, row one 2,1,0,1; next indices 0,0,1,0. Init callback 06058B68. The selected attack descriptors include 060ADE6C, 060ADE34, 060ADE08 and 060ADE60. These descriptors still require their real execution callbacks.

The host fixture reads the supplied original PRG and compares selection against all 16 original orientation/quadrant entries, then checks row changes and type-1 suppression ordering. This is a data/selection translation, not activation of the encounter. Do not enable 06058DF8 until actor update, attack execution and resource retirement are implemented.
