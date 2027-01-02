# Disc One rendering verification

E6I13 hardware passed the customized message, Start return, Disc 2 selection,
manual Continue through WORLD and PSVShell CPU control at 500 MHz. Disc 2
implementation remains paused.

* Rage reference capture shows bright beams on black, then a white flash.
  CLOFEN 007F and CLOFSL 004A route RBG0/NBG0 to A and SPR to B. The
  original log reaches A −256 then +255 with neutral B. Previously a final
  fullscreen pass crushed the beams. On direct battle frames with neutral
  SPR and background planes already submitted, apply A before depth-tested
  effects and HUD. Keep model darkening. This is a pass-order approximation,
  not general per-pixel VDP2 offset emulation. Check [EffectFade], full
  recovery, ordinary transitions, HUD and unrelated attacks.
* In endDisc1lagi.log, 145 non-menu ScenePerf samples between fleet startup
  and 0E exit had median render 28.735 ms, maximum 33.510 ms and median
  clear 1.748 ms. These are renderer samples, not delivered FPS. Extend the
  existing transfer/lighting overlap to mode 4 with middle-band additive
  NBG0. The transfer still finishes before BeginScene. Compare clear,
  lighting and render times and actual slow camera angles on the same clocks.
* Field commands 5A2C and 5A34 in lagie6i11.log project to 1x1. The template
  at FLD_A7 06084400 belongs to the emitter. Its relationship to the
  requested free-floating dots is unconfirmed. For axis-aligned field
  billboards with PMOD 0088 covering one or two native pixels, cache a
  bright nontransparent source sample on decode and refresh. Keep true
  size and depth. [FieldDot] logs material and position. Compare points away
  from the emitters separately from sparks and transporter trails. If only
  sparks change, obtain a paired original and Vita field view before tuning.

Hold the main merge until hardware acceptance. Start player Berserk work
on a separate branch after merging. No new attack or Disc 2 code here.
