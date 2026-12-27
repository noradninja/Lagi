# E.6H.19A — Formation/effect native service preflight

## Build-grounded evidence

Native field interface work E.6H.17–18 has passed host and Release build
checks. The new field forwarders only invoke existing native functions.
No new field, actor, formation, effect, or progression logic was supplied.

The pinned shared formation header and implementation expose native group
cleanup, all-dead queries, position updates, attack signalling and transition
interfaces. This is an engine service inventory, not proof of an available
formation implementation. The following actual *definitions* were found in
the linked E.6H.18 production ELF (arm-vita-eabi-nm -C):

| Shared service | Linked native definition | What this establishes |
| --- | --- | --- |
| formationCleanupEntityArray | Yes | Shared group cleanup available |
| formationAreAllEntitiesDead | Yes | Shared completion query available |
| formationUpdatePosition | Yes | Base position service available |
| initTargetable / deleteTargetable | Yes | Existing native target lifetime services |
| createParticleEffect | Yes | Existing parent-owned particle task factory |
| formationTriggerAttack / formationTriggerAttackFollowup | Not observed as separate symbols | Present in pinned source, not evidence of live use in this build |

A symbol can be stripped or inlined; absence from this ELF is not evidence
that the service is absent in the source. Conversely, presence of a definition
does not prove its use by Forbidden Zone or correctness of an actor's state.

Reproduce the check on the unstripped linked ELF, for example:

```powershell
& "$env:VITASDK/bin/arm-vita-eabi-nm.exe" -C vita/lagi |
    Select-String ' [Tt] (formationCleanupEntityArray|formationAreAllEntitiesDead|formationUpdatePosition|initTargetable|deleteTargetable|createParticleEffect|formationTriggerAttack|formationTriggerAttackFollowup)\('
```

## Remaining owner dependency

The generated A7 dispatcher still enters the existing provisional adapter.
The native pinned A7 formation update has an unimplemented *entity-position*
operation, separate from the base position service, and the formation
initialization has an unimplemented enemy creation path. There is no verified
native source-owned handler for those missing operations in the available
checkout. Connecting the shared base service indiscriminately to the
per-entity operation would be a substitution, not a verified integration.

The existing targetable and particle interfaces are reusable once an
authoritative native owner supplies actor state, real target lifetime,
and effect requests. They do not establish underwater protection rules,
continuous detection effect scheduling, placement or timing on their own.

Current E.6G evidence: 204 matched sampled mesh-bearing submissions and
appends. Do not change Neptune material/shading/mesh behavior or tune the
provisional adapter based on those counts. A sampled match is not evidence
of ongoing visibility or the authored duration.

## Regression and next gate

MSVC generic formation actor-signal and native target-storage fixtures pass.
The sampled native-effect forwarding fixture passes. No new owner logic,
scheduling rules, target protection or effect durations were manufactured.

E.6H.19A is a preflight, not completion of the native formation work.
E.6H.19–21 remain gated on verified native source-owned field, actor and
effect handler implementations from an authorized source. Obtain those
interfaces or implementations before adding live bindings, then reuse the
shared native services above. Retain the current field guard and progression
gate. The E.6H.18 forwarding change still needs short transporter regression
on device when the next meaningful candidate is tested; a full area or
performance validation is not warranted for this inventory alone.
