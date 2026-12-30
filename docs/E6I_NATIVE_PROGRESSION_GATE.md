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
