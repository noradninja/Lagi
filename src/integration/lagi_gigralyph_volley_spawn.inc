bool spawnGigralyphVolley(LagiGigralyphLargeActor* actor,unsigned form) {
    if(!actor || !actor->shared || !actor->shared->controller || form>0xff ||
        !actor->groups[3].registered || !actor->m0_fileBundle || !actor->m4_vd1Allocation)return false;
    // Slot-8 borrowers must share the actor's resource-owner subtree.
    // Controller-owned monitors can otherwise outlive resource failure cleanup.
    auto* task=createSiblingTaskWithCopy<LagiGigralyphVolley>(actor);if(!task)return true;
    lagi::tasks::register_work_area_disposer(task,[](void* p){delete static_cast<LagiGigralyphVolley*>(p);});
    task->actor=actor;task->m0_fileBundle=actor->m0_fileBundle;task->m4_vd1Allocation=actor->m4_vd1Allocation;
    for(unsigned i=0;i<4;++i)if(!createGigralyphVolleyProjectile(task,i,form)){task->getTask()->markFinished();return false;}
    for(unsigned n=0;n<20;++n) {
        const auto x=lagi::formationAdd(static_cast<s32>(randomNumber()&0x1fffu),-0x1000);
        const auto z=lagi::formationAdd(static_cast<s32>(randomNumber()&0x1fffu),-0x1000);
        const lagi::GigraParticleSeed seed{readGigralyphVector(actor->groups[3].records[0].m10_position),
            {lagi::formationAdd(x,x),-0x2000,lagi::formationAdd(z,z)},2};
        if(!spawnGigraParticle(task,seed)){task->getTask()->markFinished();return false;}
    }
    return true;
}
