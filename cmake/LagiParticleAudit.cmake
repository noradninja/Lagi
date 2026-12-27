# Generic lifetime observation; use the same animation completion and timer checks.
function(lagi_adapt_particle_audit input_text output_var)
 set(src "${input_text}")
 set(struct_begin [=[struct sParticleTask : public s_workAreaTemplateWithCopy<sParticleTask> {]=])
 set(struct_begin_new [=[namespace lagi::audit {
static std::uint32_t particleId=0;
std::uint32_t set_particle_id(std::uint32_t id) {
    const auto previous=particleId;
    particleId=id;
    return previous;
}
}
struct sParticleTask : public s_workAreaTemplateWithCopy<sParticleTask> {
    std::uint32_t auditId=0, auditTicks=0;]=])
 set(update0 [=[void sParticleTask_update0(sParticleTask* pThis) {]=])
 set(update0_new [=[void sParticleTask_update0(sParticleTask* pThis) {
    if(pThis->auditId) ++pThis->auditTicks;]=])
 set(update1 [=[void sParticleTask_update1(sParticleTask* pThis) {]=])
 set(update1_new [=[void sParticleTask_update1(sParticleTask* pThis) {
    if(pThis->auditId) ++pThis->auditTicks;]=])
 set(end_anim [=[            pThis->m_DrawMethod = nullptr;
            pThis->getTask()->markFinished();]=])
 set(end_anim_new [=[            if(pThis->auditId)
                lagi::platform::logging::writef("[ParticleAudit] id=%u stage=end reason=animation ticks=%u\n",unsigned(pThis->auditId),unsigned(pThis->auditTicks));
            pThis->m_DrawMethod = nullptr;
            pThis->getTask()->markFinished();]=])
 set(end_timer [=[    if (--pThis->m40_lifetime < 0) {]=])
 set(end_timer_new [=[    if (--pThis->m40_lifetime < 0) {
        if(pThis->auditId)
            lagi::platform::logging::writef("[ParticleAudit] id=%u stage=end reason=timer ticks=%u\n",unsigned(pThis->auditId),unsigned(pThis->auditTicks));]=])
 set(data_guard [=[{
    sParticleTask* pNewParticleEffect = nullptr;]=])
 set(data_guard_new [=[{
    // Missing immutable animation data must not create an inert live task.
    if (!pParent || !pParent->m4_vd1Allocation || !pVdp1Quad ||
        pVdp1Quad->empty() || !pPosition) {
        if(lagi::audit::particleId)
            lagi::platform::logging::writef("[ParticleAudit] id=%u stage=rejected reason=missing-data\n",unsigned(lagi::audit::particleId));
        return;
    }
    sParticleTask* pNewParticleEffect = nullptr;]=])
 set(create [=[    if (pNewParticleEffect == nullptr)
        return;]=])
 set(create_new [=[    if (pNewParticleEffect == nullptr) {
        if(lagi::audit::particleId)
            lagi::platform::logging::writef("[ParticleAudit] id=%u stage=rejected reason=allocation\n",unsigned(lagi::audit::particleId));
        return;
    }
    pNewParticleEffect->auditId=lagi::audit::particleId;
    pNewParticleEffect->auditTicks=0;]=])
 set(animation [=[    pNewParticleEffect->m40_lifetime= lifetime;]=])
 set(animation_new [=[    pNewParticleEffect->m40_lifetime= lifetime;
    if(pNewParticleEffect->auditId) {
        unsigned ticks=0, frames=0, terminal=0;
        const auto* descriptor=pNewParticleEffect->m8_quad.m0_quad;
        if(descriptor) for(const auto& frame:*descriptor) {
            ++frames; ticks+=unsigned(frame.m1)+1;
            if(frame.m0_isLast==1) { terminal=1; break; }
        }
        lagi::platform::logging::writef("[ParticleAudit] id=%u stage=create frames=%u cycleTicks=%u terminal=%u lifetime=%d scale=%d\n",
            unsigned(pNewParticleEffect->auditId),frames,ticks,terminal,int(lifetime),int(scale));
    }]=])
 foreach(site struct_begin update0 update1 end_anim end_timer data_guard create animation)
  string(FIND "${src}" "${${site}}" found)
  if(found LESS 0)
   message(FATAL_ERROR "Particle audit ${site} boundary changed")
  endif()
  string(REPLACE "${${site}}" "${${site}_new}" src "${src}")
 endforeach()
 set(${output_var} "#include \"lagi/platform.h\"\n#include \"lagi/particle_audit.h\"\n${src}" PARENT_SCOPE)
endfunction()
