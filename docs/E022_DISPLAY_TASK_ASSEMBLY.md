# E.3K.2 — Native E022 display task assembly

The concrete E022 background and camera factories are staged in src/integration/lagi_e022_tasks.inc with interface include/lagi/native_e022_tasks.h. These are not yet included in the generated native translation unit or called by an active E022 owner. The dispatcher remains held.

## Native task behavior

The background follows the authored Init/Update/Draw arrangement. Init is invoked synchronously by Azel createSubTaskWithArg and verifies the current overlay, authenticated manager/owner and actual direct-child linkage before calling the previously tested background initializer. Update delegates to the ground-offset service. Draw samples cameraProperties2 position and signed 16-bit rotations (multiply by 65536, avoiding negative signed shifts), obtains the native clipping/projection coordinates, then calls the existing two-pass E022 background adapter. Rejected initialization or draw latches a fault and marks the task finished.

Camera creation uses Azel startCameraTask (verified in the supplied Azel town.cpp), which creates sCameraTask and publishes cameraTaskPtr. The adapter checks the new task and registers a concrete work-area disposer. Scene teardown marks only the tracked children after checking parentage, waits until both actual disposers have run, then returns a sticky fault receipt. The future owner must consume this receipt, retain any failure, and never restart display tasks after an unsuccessful entry or use display retirement alone as cinematic completion. The fixture recreates isolated display sessions to exercise multiple paths; production owner admission remains single-use.

The camera script callbacks from the prior checkpoint still need registration in the actual overlay. The owner must poll the display fault and stop/pause the remaining scene tasks before resource release. The background helper does not restore video state on exit by itself.

## Verification

Executed locally:
```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-omit-frame-pointer -no-pie -Iinclude tests/e022_tasks_test.cpp -o /tmp/e022-tasks
/tmp/e022-tasks
```

Output: E022 native display task lifecycle: PASS. The test includes the staged production adapter, exact prior E022 background and dispatch gate headers, and representative native scheduler/renderer declarations. It tests authenticated creation, rejected duplicate/foreign requests, initialization failure, 100 camera-driven draws with negative angles, draw rejection, unexpected camera disposal, retirement ordering, sticky failure propagation, normal shutdown and empty task/disposer maps. The three new committed files were fetched after upload and their Git blob SHA values matched the exact locally compiled files.

## Next

The borrowed dragon resource task still needs a concrete native factory and stream stop/detach adapter. The complete town overlay/setup and entry owner, main-logic callback mappings, stream/audio and exit services remain to be connected. No full Azel/Vita build or hardware test has been performed for this checkpoint. No runtime loader, status transition or main branch changes.
