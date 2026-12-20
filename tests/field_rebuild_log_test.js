const fs=require('fs'),assert=require('assert');
const html=fs.readFileSync('docs/Lagi_P14B10D_validation.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
new Function(script);
const review=new Function(script.slice(script.indexOf("function review"),script.indexOf("el('file').onchange"))+'return review')();
const startup='[FixedPacing] version=1 exchange=1 overlap=1\n[FieldRebuildTrace] version=1\n[VDP1RetainProbe] result=PASS\n';
// Run from repository root. Optional argument is the extracted format string.
const s=fs.readFileSync('src/platform/vita/neptune_renderer.cpp','utf8');
const fmt=s.slice(s.indexOf('[FieldRebuild] pub='),s.indexOf('\\n",',s.indexOf('[FieldRebuild] pub='))).replace(/"\s*"/g,'');
if(process.argv[2])assert.strictEqual(fs.readFileSync(process.argv[2],'utf8'),fmt+'\n');
const sample=o=>fmt.replace(/(\w+)=%(?:llu|u)/g,(_,k)=>k+'='+({area:3,sub:4,phase:4,ticks:2,rebuild:1,source:80,...o}[k]??0))+'\n';
const log=startup+sample({pub:10,lod:1,same:65})+sample({pub:11,add:1,shifted:30,ticks:3})+sample({pub:12,rebuild:0})+sample({pub:13,ambiguous:1,ticks:3})+sample({pub:14,sub:0,area:2});
const result=review(log);
assert(result.startsWith('A5 COMPARISON')&&/Rebuilt\s+2 \/ 3/.test(result)&&/Membership\s+1 \/ 1/.test(result)&&/shifted\s+0 \/ 30/.test(result)&&result.includes('Valley'),result);
for(const [a,b] of [['result=PASS','result=FAIL'],['version=1','version=2'],['pub=11','pub=10'],['same=65','same=81'],['pub=12','pub=x'],['ticks=3','ticks=0'],['rebuild=0','rebuild=2'],['rebuild=1','rebuild=0'],['copyUs=0',''],['FieldRebuildTrace','BankTrial']])assert(review(log.replace(a,b)).startsWith('CHECK'),a);
assert(review(startup).startsWith('NEED'));
assert(review(log.replaceAll('ticks=3','ticks=2')).startsWith('NEED'));
console.log('PASS actual renderer format, mixed causes, ambiguous IDs, two fields, 10 invalid inputs and 2 incomplete runs');
