// Form1 may be completed by Gigra's signal, not by the large actor's
// damage path. A live old meter must not borrow the next form's HP.
bool retireSupersededFormMeter(sEnemyLifeMeterTask*& value) {
    return lagi::retireSupersededGigralyphMeter(value,
        [](sEnemyLifeMeterTask* m) {
            auto* task=lagi::tasks::find_linked_work_area_task(m);
            return task && !task->isFinished() && !task->isDeleting();
        },
        [&](sEnemyLifeMeterTask*& m,u8 bits) {return releaseFormMeter(m,bits);});
}
