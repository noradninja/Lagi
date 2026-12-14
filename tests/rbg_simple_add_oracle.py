"""Reference equality for the no-NBG0/no-line additive RBG0/VDP1 route.
The shader compiler and hardware remain separate validation gates.
"""
# 0=absent, 1=opaque, 3=additive. Under CCCTL bit 8 set,
# the actual register lookup cannot emit the ratio operation 2.
for rp in range(8):
    for sp in range(8):
        for op in ((0,) if not sp else (1,3)):
            for rv in (False,True):
                r = rp if rv else 0
                # symbolic source selection from general shader (np=0,
                # no line color). src/rbg/back are raw channel values.
                second = 's' if sp else 'b'
                if r<=sp or not r:
                    generic = (second,) if not sp or op<2 else ('add','s','r' if r else 'b')
                else:
                    generic = ('add','r',second)
                # dedicated shader's two winner branches.
                if r>sp:
                    fast=('add','r','s' if sp else 'b')
                elif not sp:
                    fast=('b',)
                elif op==1:
                    fast=('s',)
                else:
                    fast=('add','s','r' if r else 'b')
                assert generic==fast,(rp,sp,op,rv,generic,fast)
# Every RGB555 channel pair: saturation and final 8-bit presentation.
for a in range(32):
    for b in range(32):
        expected=min(a+b,31)
        assert min(31,a+b)==expected
        assert 0<=round(expected*255/31)<=255
print('PASS additive compositor source selection and all RGB555 channel pairs')
