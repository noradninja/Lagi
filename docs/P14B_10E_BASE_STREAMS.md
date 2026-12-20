# P1.4B.10E | Base streams

## 10E.1 | Decision from 10D

57a8dd7, log 20261220-220621, 5627 intervals. Garil A5 phase 4
missed 468/726 rebuilds and 2/2609 retained frames. Of 726 rebuilds,
713 changed membership, 41 changed model offset and 28 did both.
No relative order, resource, transform or ambiguous deltas. All 726
reused allocation and texture state with zero texture uploads. Placement
lookups hit 23641/23756. All manual fields remained pending.

Median late rebuild copyUs 1548, subdivUs 1639, uploadUs 3190.5.
copyUs includes both base streams and sequential index initialization.
The 1.55 ms interval is an upper bound for this experiment. The
diagnostic log includes classification overhead. Use the untraced
[9E production baseline](P14B_9_FIXED_PACING.md) for acceptance.

## Buffer ownership

Audited neptune_renderer.cpp and include/lagi/vdp1_renderer.h.
Live sources alias vertices and lightingVertices in the CPU mesh.
No CPU pointer may survive a publication. prepare_vdp1_model owns
mapped storage and can reuse it for a different ordered scene.
The same allocation can outlive the validity of its contents.

* g_vdp1Vertices is the generic binding for flat, wire and other
  fallback draws. Textured, Gouraud and subdivided routes each select
  separate vertex and index streams. The wire restore rebinds the
  generic buffer. Resolve any deferred vertices before that route.
* g_vdp1LightingVertices is allocated, checked, written and released.
  No binding or payload read was found. The earlier [combat audit](COMBAT_PERFORMANCE.md)
  removed its steady live write. Preserve allocation, cold initialization,
  Basic Wing animation and static room updates.
* g_vdp1Indices is written as sequential U16 entries during preparation.
  Live wire replaces the start with quad edges. Auth Flat compacts
  ordinary and mesh indices from opposite ends. Only the final generic
  triangle draw requires the identity sequence. Its required length is
  vertexCount, bounded by 65535 at preparation.
* The separate base textured payload, subdivision slots, shade data,
  retained UV and position validity, lighting and draw order keep
  their existing contracts. No change to field selection or culling.
