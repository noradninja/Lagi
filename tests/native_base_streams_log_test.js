// Run from the repository root. Optional argument is the packaged totals format.
const assert=require('assert'),fs=require('fs');
const html=fs.readFileSync('docs/Lagi_P14B10E_validation.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
new Function(script);
const review=new Function(script.slice(script.indexOf('function review'),script.indexOf("el('file').onchange"))+'return review')();
const prefix='[FixedPacing] version=1 exchange=1 overlap=1\n[BaseStreams] version=1 liveFull=1 identity=1\n[VDP1RetainProbe] result=PASS\n';
const fmt='[BaseStreamTotals] frame=%llu deferred=%llu skippedBytes=%llu restored=%llu\n';
if(process.argv[2])assert.strictEqual(fs.readFileSync(process.argv[2],'utf8'),fmt);
function totals(...values){return fmt.replace(/%llu/g,()=>values.shift());}
const log=prefix+totals(120,5,5000,1)+totals(240,10,8000,2)+
  '[FlightDeadlineContext] mode=7 area=3 sub=4 phase=4 boundary=0 overflow=0 intervals=100 late=9 early=0 maxVblanks=3\n';
const out=review(log);
assert(out.includes('9.00%') && out.includes('restores   2') && out.includes('preparations   10'),out);
assert(review(prefix).includes('No deferred preparations'));
assert(review(log.replace('boundary=0','boundary=1')).includes('Need Full Garil'));
for(const [a,b] of [['liveFull=1','liveFull=0'],['PASS','FAIL'],['deferred=10','deferred=4'],['restored=2','restored=11'],['8000','4000'],['frame=240','frame=120'],['late=9','late=101'],['deferred=10','deferred=x']])
    assert(review(log.replace(a,b)).startsWith('CHECK'),a);
assert(review(log+'[FieldRebuildTrace] version=1\n').startsWith('CHECK'));
console.log('PASS base stream log, boundaries, empty and nine invalid cases');
