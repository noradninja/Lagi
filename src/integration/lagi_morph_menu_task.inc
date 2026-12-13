// Generated menu_dragon.cpp adaptation. The native child owns status20/30;
// the existing menu graphics owner owns the independent restoration child.
struct s_lagiMorphVolumeRestore : public s_workAreaTemplateWithArg<s_lagiMorphVolumeRestore,std::uint32_t>
{
    static const TypedTaskDefinition* getTypedTaskDefinition()
    {
        static const TypedTaskDefinition definition={&Init,nullptr,&Draw,&Delete};
        return &definition;
    }
    std::uint32_t owner=0;
    int countdown=4;
    static void Init(s_lagiMorphVolumeRestore* pThis,std::uint32_t generation)
    {
        pThis->owner=generation;
        pThis->countdown=4;
    }
    static void Delete(s_lagiMorphVolumeRestore* pThis)
    {
        if(pThis->owner){
            lagiRestoreMorphSound(pThis->owner);
            pThis->owner=0;
        }
    }
    static void Draw(s_lagiMorphVolumeRestore* pThis)
    {
        // MAIN0601B2B0 decrements, returns while result >=0, then restores.
        // Starting at 4 means restore on the fifth callback, not the fourth.
        if(--pThis->countdown>=0)return;
        Delete(pThis);
        pThis->getTask()->markFinished();
    }
};

void s_dragonMenuSubTask1WorkArea::dragonMenuSubTask1Init(s_dragonMenuSubTask1WorkArea* pWorkArea)
{
    pWorkArea->status=0;
    pWorkArea->lagiMorphSoundOwner=lagiBeginMorphSound();
}

static void dragonMenuSubTaskAdjustSoundFromCursor(s_dragonMenuSubTask1WorkArea* pWorkArea)
{
    lagiUpdateMorphSound(pWorkArea->lagiMorphSoundOwner,
        mainGameState.gameStats.m1A_dragonCursorX,mainGameState.gameStats.m1C_dragonCursorY);
}

static void dragonMenuSubTask1DrawSub1(s_dragonMenuSubTask1WorkArea* pWorkArea)
{
    lagiTriggerMorphSound(pWorkArea->lagiMorphSoundOwner,
        mainGameState.gameStats.m1A_dragonCursorX,mainGameState.gameStats.m1C_dragonCursorY);
}

void s_dragonMenuSubTask1WorkArea::dragonMenuSubTask1Draw(s_dragonMenuSubTask1WorkArea* pWorkArea)
{
    switch (pWorkArea->status)
    {
    case 20:
        dragonMenuSubTask1DrawSub1(pWorkArea);
        pWorkArea->status++;
        break;
    case 30:
        dragonMenuSubTaskAdjustSoundFromCursor(pWorkArea);
        break;
    default:
        pWorkArea->status++;
        break;
    }
}

void s_dragonMenuSubTask1WorkArea::dragonMenuSubTask1Delete(s_dragonMenuSubTask1WorkArea* pWorkArea)
{
    const auto generation=pWorkArea->lagiMorphSoundOwner;
    pWorkArea->lagiMorphSoundOwner=0;
    if(!generation)return;
    lagiReleaseMorphSound(generation);
    // MAIN0601B4B6 creates the restore task under MAIN0604FD5C (menu
    // graphics), not under the retiring dragon submenu. If the entire
    // graphics owner is dying, restore immediately instead of orphaning it.
    auto* parent=graphicEngineStatus.m40AC.mC;
    auto* task=parent?lagi::tasks::find_linked_work_area_task(parent):nullptr;
    if(!task || task->isFinished()){
        lagiRestoreMorphSound(generation);
        return;
    }
    auto* restore=createSubTaskWithArg<s_lagiMorphVolumeRestore,std::uint32_t>(parent,generation);
    lagi::tasks::register_work_area_disposer(restore,[](void* area){delete static_cast<s_lagiMorphVolumeRestore*>(area);});
}
