# E.3K.2 — Native E022 borrowed dragon task assembly

The staged adapter src/integration/lagi_e022_dragon_task.inc now connects the native scheduler factory and original callback 060586B2 to the previously implemented slot/NPC, cue, matrix and root-pose services. The interface is include/lagi/native_e022_dragon.h. Neither the generated translation unit nor the live E022 dispatcher is modified.

## Native ownership

The supplied Azel townCutscene.cpp createEPKPlayer creates its stream task below twnMainLogicTask, while twn_e006.cpp setupDragonEntityForCutscene creates the dragon resource child below currentResTask. The E022 adapter verifies both direct-child paths, authenticated module-manager ownership, exact mounted overlay, live persistent dragon task, empty slot zero and NPC 8, and the pose, default-pose and matrix capacities before publication. It calls the shared setupModelAnimation(model,nullptr) after publication, as the original entry does. It does not allocate or free a dragon model. Cue and matrix operations use shared Azel interfaces. The native draw adapter currently initializes position and rotation to zero, matching the original overlay's initial values at 0605FB04/0605FB10; tracing their runtime writers remains a prerequisite for activation.

The future stream adapter must call lagiE022DragonCanDecode on the engine thread before the type-3 decoder, treating any rejection as a scene fault. The future close adapter must call lagiDetachE022Dragon while the original stream and its ancestors are still live, before closing it or marking the parent tasks finished; do not assume the ordinary stop routine does this. Detach clears the type-3 slot before marking the resource child finished. Delete restores the root translation and releases the matching NPC reference. Disposal records the retirement and sticky fault. Unexpected deletion attempts to clear only its own type-3 slot while the stream is live, never treats that cleanup as success, and clears its own NPC reference. If the stream identity or liveness has been lost, the owner must hold/fail rather than try to access old stream storage. There is no whole-scene completion receipt here.

The actual scene owner must latch negative callback returns, prevent repeated admission after retirement, and consume the retirement fault before any successful module exit. The mock fixture can recreate a binding to exercise independent cleanup paths; that is not permission to restart a scene. Cancellation before successful binding and partial publication still require integrated owner tests.

## Verification

Executed locally with the original TWN_E022.PRG, whose bytes were compared against PDS_Disc_1_contents.zip:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_dragon_task_test.cpp -o /tmp/e022-dragon-task
/tmp/e022-dragon-task /path/to/TWN_E022.PRG
```

Output: E022 dragon scheduler task lifecycle: PASS. This fixture includes the staged production adapter and representative Azel scheduler/model/stream interfaces. It tests authenticated script binding, wrong descriptors and duplicate calls, foreign stream and invalid pose-packet length rejection, original cue dispatch, 32 matrix rebuild operations, model/shadow submission, detachment before deletion, root translation restoration, retirement receipt, unexpected deletion fault and empty fixture scheduler/disposer maps. The three committed files were fetched after upload and their Git blob hashes matched the local compiled files.

## Next

Assemble the E022 overlay and entry owner, install the staged background, camera and dragon adapters in the native translation unit, map remaining main-logic callbacks, and connect the live stream admission/decoder/close and audio/subtitle services. Verify the actual persistent dragon topology and transforms. Full Vita build and hardware validation remain outstanding. The E022 loader stays held; main is unchanged by this checkpoint.
