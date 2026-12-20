const assert=require('node:assert/strict');
const html=require('node:fs').readFileSync('docs/Lagi_P14B7_validation.html','utf8');
const js=html.split('<script>')[1].split('</script>')[0];
new Function(js);
const review=new Function('log',js.slice(js.indexOf('function review('),
    js.indexOf("el('file').onchange"))+'return review(log)');
let log='[ClearTrial] version=1 block=30 stride=5\n[VDP1RetainProbe] result=PASS\n';
for(let pub=2;pub<120;pub+=5){
    const b=pub>=30 && pub<90;
    log+='[ClearPace] pub='+pub+' mode=3 area=2 sub=7 composite=1 overlap='+Number(b)+
        ' ticks='+(b?2:3)+' interval='+(b?33333:50000)+' pre=1500 render='+(b?30500:32000)+
        ' post=500 present='+(b?833:16000)+' clear=1500 wait='+(b?10:1450)+
        ' light=5200 build=4300 submit=3000 finish=9000 tasks=4000 publish=300 visible=320'+
        ' polys=740 tests=1280 sprites=2 bbox=800 rbg=1200\n';
}
const score=review(log);
assert.match(score,/READY FOR REVIEW/);
assert.ok(score.includes('1500 (n=6) / 1500 (n=6)'));
assert.ok(score.includes('Field 2 / 7'));
assert.ok(score.includes('12/12   vs   0/12'));
for(const bad of [log.slice(0,-6),log.replace('wait=10','wait=2000'),log.replace('interval=33333','interval=33334'),
    log.replace('overlap=0','overlap=1'),log+log,log+'[NativeClearFailure]',log.replace('PASS','FAIL'),
    log.replaceAll('mode=3','mode=4'),log.replaceAll('pub=2 ','pub=3 '),log.slice(0,850)])
    assert.ok(!review(bad).startsWith('READY'));
console.log('Clear pacing report PASS');
