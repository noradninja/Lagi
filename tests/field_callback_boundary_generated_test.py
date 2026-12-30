from pathlib import Path
import sys
root=Path(sys.argv[1])
lcs=(root/'LCS.cpp').read_text()
field=(root/'field_fieldModelRender.cpp').read_text()
for source,var,region,register in [
    (lcs,'r14->m4_callback','void updateLCSTarget','r13->m10++'),
    (field,'pCtx->m4_initCallback','void updateFieldModelRenderContext','pLCSTask->m10++')]:
    text=source[source.index(region):]
    assert text.index('unresolved_guest_callback('+var+')') < text.index(register),region
    assert 'disposition=unavailable' in source,region
# Owner-chain checks must precede any target mutation or list count update.
for source, begin, end, guard, first_write in [
    (lcs, 'void updateLCSTarget(', 'void LCSTaskDrawSub3(',
     'if (!r14 || !r13) return;', 'r14->m19 &= ~0x30;'),
    (field, 'void updateFieldModelRenderContext(', None,
     'if (!pCtx || !pLCSTask) return;', 'pCtx->m19_drawFlags &= 0xCF;'),
]:
    body = source[source.index(begin):]
    if end:
        body = body[:body.index(end)]
    assert body.count('publication_list(getFieldTaskPtr())') == 1
    assert body.index('publication_list(getFieldTaskPtr())') < body.index(guard) < body.index(first_write)
    assert 'getFieldTaskPtr()->m8_pSubFieldData->m340_pLCS' not in body
assert 'prepare_registration(r6)' in lcs
assert 'r4->m4_callback = registration.callback;' in lcs
assert 'prepare_registration(callback)' in field
assert 'pCtx->m4_initCallback = registration.callback;' in field
lock=lcs[lcs.index('void LCSTaskDrawSub1Sub2Sub2Sub1(s_LCSTask* r4, sLCSTarget* r5)\n{'):]
assert lock.index('unresolved_guest_callback(r5->m4_callback)') < lock.index('r4->m83C_time0 = 3;') < lock.index('r5->m1A++')
assert 'stage=lock' in lock
text=lcs[lcs.index('void LCSTaskDrawSub1Sub2Sub0Sub1(s_LCSTask*'): ]
assert text.index('unresolved_guest_callback(r14->m4_callback)') < text.index('r14->m19 |= 2') < text.index('r14->m4_callback(r14->m0, r14)')
assert 'disposition=rejected' in text
assert 'r13->m14 &= ~1;' in text
assert text.index('auto* next = r13->m4_next;') < text.index('removeLCSTarget(r4, r13);') < text.index('r13 = next;')
assert 'native_context_storage_contract<sFieldModelRenderContext, sLCSTarget, p_workArea>()' in field
assert 'prepare_registration(callback)' in field
print('PASS: generated registration, publication, lock, consumption and native storage contract and publication owner guarded')
