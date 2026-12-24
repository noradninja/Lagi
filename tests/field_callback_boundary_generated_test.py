from pathlib import Path
import sys
root=Path(sys.argv[1])
lcs=(root/'LCS.cpp').read_text()
field=(root/'field_fieldModelRender.cpp').read_text()
for source,var,region,flag,register in [
    (lcs,'r14->m4_callback','void updateLCSTarget','m18_diableFlags','r13->m10++'),
    (field,'pCtx->m4_initCallback','void updateFieldModelRenderContext','m18_visibilityFlags','pLCSTask->m10++')]:
    text=source[source.index(region):]
    assert text.index('unresolved_guest_callback('+var+')') < text.index(register),region
    assert 'disposition=unavailable' in source,region
text=lcs[lcs.index('void LCSTaskDrawSub1Sub2Sub0Sub1(s_LCSTask*'): ]
assert text.index('unresolved_guest_callback(r14->m4_callback)') < text.index('r14->m19 |= 2') < text.index('r14->m4_callback(r14->m0, r14)')
assert 'disposition=rejected' in text
assert 'r13->m14 &= ~1;' in text
assert text.index('auto* next = r13->m4_next;') < text.index('removeLCSTarget(r4, r13);') < text.index('r13 = next;')
print('PASS: generated LCS target publication and interaction consumption guarded')
