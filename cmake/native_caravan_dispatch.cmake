# Status57 resolves via COMMON mode2/town pair9 to CARA overlay1, setup0.
# Keep unrelated Caravan setups and later overlays outside this admission.
function(lagi_caravan_dispatch_replace var old new)
 set(text "${${var}}")
 string(FIND "${text}" "${old}" first)
 string(FIND "${text}" "${old}" last REVERSE)
 if(first LESS 0 OR NOT first EQUAL last)
  message(FATAL_ERROR "Native Caravan dispatch boundary changed: ${old}")
 endif()
 string(REPLACE "${old}" "${new}" text "${text}")
 set(${var} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_caravan_town_dispatch input output)
 set(text "${input}")
 # Apply after the standard trim and Camp/E021/E022 transforms.
 if(text MATCHES "gFieldOverlayFunction = overlayStart_TWN_CARA;")
  message(FATAL_ERROR "Caravan dispatcher must be trimmed before opt-in admission")
 endif()
 set(anchor [=[    else if (overlayFileName == "TWN_E006.PRG")]=])
 lagi_caravan_dispatch_replace(text "${anchor}" [=[    else if (overlayFileName == "TWN_CARA.PRG" && gGameStatus.m4_gameStatus == 0x57 && r4 == 1 && r5 == 0)
    {
        gFieldOverlayFunction = overlayStart_TWN_CARA;
    }
    else if (overlayFileName == "TWN_E006.PRG")]=])
 set(${output} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_caravan_module_dispatch input output)
 set(text "${input}")
 # MAIN 06027AA4/060283F0: same exit as Camp, preserving explicit requests.
 lagi_caravan_dispatch_replace(text "    case 0x4A: // load savegame?" [=[    case 0x57: // native Caravan, return through the existing WORLD boundary
        setNextGameStatus(0x4F);
        break;
    case 0x4A: // load savegame?]=])
 # Shared town delete clears m8 before the second scheduler retirement pass.
 # The raw townDebugTask2 pointer is used only for linked-address lookup.
 lagi_caravan_dispatch_replace(text "void moduleManager_Draw(s_moduleManager* pWorkArea)\n{" [=[void moduleManager_Draw(s_moduleManager* pWorkArea)
{
    if (gGameStatus.m4_gameStatus == 0x57 && pWorkArea->state == 1 &&
        (lagi::tasks::find_linked_work_area_task(pWorkArea->m8) ||
         lagi::tasks::find_linked_work_area_task(townDebugTask2)))
        return; // Wait for the native owner to unlink before WORLD or next status.]=])
 string(PREPEND text "#include \"lagi/native_task_disposal.h\"\n")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()

function(lagi_adapt_town_subscene_owner input output)
 set(text "${input}")
 # registerNpcs can run after the prior town has retired. A borrowed global
 # address is not proof of a live task; never dereference a retired owner.
 lagi_caravan_dispatch_replace(text [=[    if (townVar0)
    {
        townVar0->getTask()->markFinished();
    }]=] [=[    if (auto* previous = townVar0 ? lagi::tasks::find_linked_work_area_task(townVar0) : nullptr)
    {
        if (!previous->isFinished() && !previous->isDeleting())
            previous->markFinished();
    }]=])
 string(PREPEND text "#include \"lagi/native_task_disposal.h\"\n")
 set(${output} "${text}" PARENT_SCOPE)
endfunction()
