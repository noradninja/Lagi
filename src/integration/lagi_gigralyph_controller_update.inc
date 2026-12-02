// 06054122..0605426E: publish activity before exactly one native mode
// callback. The debug-input tail is intentionally not part of gameplay.
bool stepControllerNativeFrame(s_battleEngine& engine) {
    ++engine.m3B2_numBattleFormationRunning;
    // Host failure containment: no missing turn task or partial factory
    // may turn into a zero formation count and therefore false victory.
    if(!shared.constructionReady || shared.fault || !engine.m3CC)return false;
    switch(mode) {
    case 0:return stepControllerIntro(engine);
    case 1:
        switch(shared.form) {
        case 0:stepControllerInitialForm(engine);break;
        case 1:stepControllerFirstForm(engine);break;
        case 2:stepControllerSecondForm(engine);break;
        case 3:stepControllerThirdForm(engine);break;
        case 4:stepControllerFourthForm(engine);break;
        default:break; // original unmatched form returns
        }
        break;
    case 3:completeControllerCommand(engine);break;
    case 4:
        // 06064A42 returns 1 only when engine flag 20 is clear.
        if(!engine.m188_flags.m20_battleIntroRunning)mode=1;
        break;
    case 5:stepControllerFinalWait(engine);break;
    default:break; // original unmatched mode returns
    }
    return !shared.fault;
}
