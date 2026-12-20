// From the repository root, run node tests/native_gpu_lighting_report_test.cjs
const {readFileSync}=require('node:fs');
const assert=require('node:assert/strict');
const html=readFileSync('docs/Lagi_P14B6I_validation.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
new Function(script);
const review=new Function('log',script.slice(script.indexOf('function review('),
    script.indexOf("el('file').onchange"))+"return review(log)");

let log=`[GpuLightTrial] version=1 interval=81 quartet=4 stride=5 cpuFallback=1
[VDP1RetainProbe] result=PASS
[NativeOcclusionCandidate] audit=0 applied=0
[GpuLightProbe] result=PASS stage=ready rc=00000000 triangle=0 pointSize=1 controls=16 stride=32 capacity=8192
[GpuLightCoverage] size=1 result=PASS stage=ready rc=00000000
[GpuLightGrid] size=1 cells=8192 missing=0 wrong=0 coveredPixels=8192
`;
// Six verified spans, split equally between heavy and light work.
for(let n=0;n<6;n++){
    const pub=100+81*n,w=n<3?4800:1200,t=w/4;
    log+='[GpuLightPack] publication='+pub+' gatherUs=20 emitUs=20 requests='+t+
        ' hits='+w/2+' misses='+w/2+' merged=0\n';
    log+='[GpuLight] publication='+pub+' scene=2 triangle=0 tests='+w+' eligible='+t+
        ' tested='+t+' applied='+t+' fallback=0 unsupported=0 overflow=0 missing=0 corners=0'+
        ' channels=0 peak=0 lit=4 litApplied=4 cpuUs=9000 packUs=40 submitUs=600 waitUs=500'+
        ' verifyUs=2000 bytes='+(w+16)*32+' uploadUs=900 draws=17 uniformBytes=1360\n';
    for(let k=0;k<4;k++){
        const rev=k%2;
        log+='[GpuLightAB] first='+(pub+1+k*20)+' scene=2 reverse='+rev+' work='+[w,w,w,w]+
            ' visible=1200,1200,1200,1200 render='+(rev?'25000,27500,27500,25000':'27500,25000,25000,27500')+
            ' tasks=7000,7000,7000,7000 light=8100,8100,8100,8100 gather=100,100 emit=4500,4500'+
            ' upload=500,500 submit=100,100 wait=100,100 residual=100,100 read=300,300'+
            ' hits='+[w/2,w/2]+' misses='+[w/2,w/2]+' draws=20,20 merged=0,0\n';
    }
}
const ok=review(log);
assert.ok(ok.startsWith("READY"));
assert.ok(ok.includes("2500 µs (n=6) / 2500 µs (n=6)"));
assert.ok(ok.includes("0 / 24 of 24"));
assert.ok(review(log.replaceAll('25000','28500')).includes('Paired saving   -1000 µs'));
const cases=[
    log.replace("version=1","version=2"),
    log.replace("coveredPixels=8192","coveredPixels=8193"),
    log.replace("litApplied=4","litApplied=3"),
    log.replace("fallback=0","fallback=1"),
    log.replace("reverse=1","reverse=0"),
    log.replace("first=101","first=102"),
    log.slice(0,-4),
    log+'[GpuLightStop] reason=controls cpu=1',
    log.replaceAll('visible=1200','visible=860'),
    log.replaceAll("GpuLightTrial","GpuLightStart"),
    log.replace('hits=2400,2400','hits=0,2400'),
    log.replace("applied=1200","applied=1199"),
    log.replaceAll("GpuLightAB","Unknown"),''
];
for(const bad of cases)assert.ok(!review(bad).startsWith("READY"));
console.log('GPU lighting report PASS, both gain signs and '+cases.length+' invalid or incomplete cases');
