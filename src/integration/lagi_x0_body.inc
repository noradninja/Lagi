// An authored hidden pose still drives the rider attachment and beam sources.
const bool hidden = !(pPrimary->m8 & 1);
const bool interpolated = pPrimary->m18_drawFunction == &playAnimationGenericSub0;
const unsigned state = (unsigned(pThis->m30D_flag1) << 3) |
    (unsigned(hidden) << 2) | (unsigned(interpolated) << 1) | !!pPrimary->m18_drawFunction;
static unsigned previous = ~0u, reports = 0;
if (state != previous && reports < 96) {
    previous = state;
    ++reports;
    lagi::platform::logging::writef(
        "[X0Body] model=%u hidden=%u interpolated=%u draw=%u cmd=%d sub=%u frame=%u\n",
        unsigned(pPrimary->mC_modelIndexOffset), unsigned(hidden), unsigned(interpolated),
        unsigned(!!pPrimary->m18_drawFunction), int(pThis->m30A_commandIndex),
        unsigned(pThis->m307_subState), unsigned(pPrimary->m10_currentAnimationFrame));
}
if (hidden && pPrimary->m40 && !(pPrimary->m8 & 2)) {
    unsigned bone = 0;
    auto* root = pPrimary->m4_pModelFile->getModelHierarchy(pPrimary->mC_modelIndexOffset);
    if (interpolated)
        lagiHiddenInterpolatedNode(root, *pPrimary, bone);
    else
        lagiHiddenPoseNode(root, *pPrimary, bone);
} else if (pPrimary->m18_drawFunction) {
    pPrimary->m18_drawFunction(pPrimary);
}
