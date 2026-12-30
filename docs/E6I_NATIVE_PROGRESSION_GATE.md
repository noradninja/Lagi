# E.6I.1 - Native progression admission and dependency gate

Branch: `feature/forbidden-zone`. Base: merged E.6H.22 acceptance (`aaac76f`).
This pass makes no new game behavior and does not alter the validated field
or ordinary-battle scheduling. Keep this checkpoint independent from a future
hardware candidate.

## Field owner and downstream admission are separate

| Boundary | Actual source/build evidence | Readiness |
| --- | --- | --- |
| Transporter and segment registration | The two generated owner translation units use the existing typed `NativeModelThunk` forwarders. Both are in the Release compile database. | Already native; not disabled by the raw-address guard. Activation itself remains unobserved on hardware. |
| Field-model callbacks lacking native implementation | The same five unresolved registrations remain in the generated sources. Registration, publication, lock and consumption guards remain. | Blocked; no native implementation has been verified. |
| Central transition | Existing field transporter owner contains script/camera and delayed exit calls. The eight return events in E.6H.22 do not prove these later calls execute. | Source path exists; end-to-end activation not accepted. |
| Separate center battle overlay | The pinned `BTL_A7_2` source directory has an entry, data, environment and formation module, but the enemy module has two `Unimplemented()` factories returning null. The overlay's modules are absent from the actual Release compile database and its factory is absent from native admission. | Blocked; source presence is not runtime readiness. |

The generated overlay Draw calls native preflight after the outgoing fade and
before font allocation. Unsupported requests are rejected by overlay identity;
there is no fallback to the ordinary A7 entry. Thus a late unsupported request
can remain covered rather than reaching a native encounter. The old white-screen
report alone cannot prove which exact boundary was reached. Do not resolve it
by clearing the fade, skipping the script, changing flags, or allowing a raw
guest callback to execute.

## Shared admission hardening

Preflight and native entry previously maintained separate lists of accepted
factories. They now share one typed resolver of *existing linked* factories;
resource and authored index checks are retained. The entry additionally checks
manager, COMMON, parent, overlay bounds and subbattle bounds before accessing
an entry or invoking any factory. The admitted overlay set is unchanged with
Forbidden Zone on and off. No guest execution, new assets, generated encounter
logic or substitute callback is introduced.

## Verification

- Release Vita recompilation, linking, SELF and VPK creation passed.
- Existing generated Draw/production service host fixture passed with
  `LAGI_FORBIDDEN_ZONE=1` and `=0`; expanded negative fixtures cover missing
  owner, invalid overlay/subbattle indices, null parent, and unadmitted overlay.
  No factory is invoked in these cases. Existing accepted factory routing,
  font ownership, allocation retry and loading-cover checks still pass.
- Generated field context/target boundary test passed; typed native owner
  forwarding test passed (two existing forwarders, five unresolved unchanged).
- Actual compile database shows the two existing transporter owner modules
  and no separate center-overlay module. Native runtime boundary audit passes:
  375 compilation entries, no host diagnostics in build/link/ELF, 65 VPK
  entries, matching SELF.

## Next gate

Authoritative owner implementations and verified dependencies are required for
unavailable field targets and the separate center encounter. Existing native
integration may be extended when those implementations are available; no
placeholder or inferred substitute. Only then admit the relevant factory and
validate hardware: selectable supported targets, activation sequence, scene
transition, encounter initialization, result/return and onward progression.
Do not request a device test of this admission-only hardening to claim restored
progression; there is no new playable segment in this checkpoint.

## E.6I.3D - transporter critical path

The E.6H.22 Forbidden Zone battle log records the final key-return camera
ending at line 11541. The capture contains ordinary A7 battle entries and
no status 0x0E switch or center encounter entry.

In the generated Release sources, the center transporter publishes its own
typed native LCS callback. The callback selects the existing field script
from the returned-key count. At eight returns, the owner can proceed through
its activation states and create the compiled delayed-exit task. The task
passes status 0x0E to the shared field-exit helper. That helper either queues
the status directly or takes its deferred field-exit branch, according to
the live field state. None of the five unresolved model callbacks is called
by the inspected transporter owner, callback or delayed-exit task. This
local call-path result does not establish all prerequisites in the field
script or the live publication and exit conditions.

The generated module-manager status table maps 0x0E to story battle slot 2.
The supplied Disc 1 COMMON.DAT (SHA-256
c709b5cf2a23fe2969caca4b412885db52d13f4c27bcab4c89d7d7cd3c18c0e3)
maps that slot to overlay/subbattle 2/7. The existing battle manager remaps
2/7 to overlay 0x13, subbattle 0. The same COMMON overlay table names
BTL_A7_2.PRG at 0x13 and lists one subbattle. This route reaches the
separate overlay's current native admission rejection once preflight runs.
The two missing encounter factories remain prerequisites for admission.

The generated module manager has the 0x0E dispatch entry and a transition
switch entry. Its normal status-completion evaluator has no explicit 0x0E
case and falls through to its unsupported-status default if invoked for
that index. The victory-to-next-module handoff needs separate verification
and integration. The next numbered status alone does not establish the
correct result or destination.

First device milestone: confirm ordinary selection of the existing center
transporter and its native activation, then identify the actual status and
battle request if the existing build reaches them. The previously packaged
E.6I.2B diagnostic build can report entry and return of the transporter
callback. Its absence from the historical E.6H.22 log is expected because
that build predates the observer. Treat a blocked preflight as the end of
that test. This source review changes no build behavior and does not
establish a successful device activation or transport to the next area.
