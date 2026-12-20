// Run from the repository root. Optional argument is the packaged totals format.
const assert=require('assert'),fs=require('fs');
const html=fs.readFileSync('docs/Lagi_P14B10F_validation.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
new Function(script);
const review=new Function(script.slice(script.indexOf('function review'),script.indexOf("el('file').onchange"))+'return review')();
const prefix='[FieldSlots] version=1 staticOnly=1\n[FixedPacing] version=1 exchange=1 overlap=1\n[BaseStreams] version=1 liveFull=1 identity=1\n[VDP1RetainProbe] result=PASS\n';
const slotFmt='[FieldSlotTotals] frame=%llu plans=%llu fallback=%llu quads=%llu kept=%llu shifted=%llu uvHits=%llu xyzHits=%llu\n';
function slot(...args){return slotFmt.replace(/%llu/g,()=>args.shift());}
const fmt='[BaseStreamTotals] frame=%llu deferred=%llu skippedBytes=%llu restored=%llu\n';
if(process.argv[2])assert.strictEqual(fs.readFileSync(process.argv[2],'utf8'),slotFmt);
function totals(...values){return fmt.replace(/%llu/g,()=>values.shift());}
const log=prefix+slot(120,1,0,50,0,0,0,0)+slot(240,2,0,105,50,43,32,21)+totals(120,5,5000,1)+totals(240,10,8000,2)+
  '[FlightDeadlineContext] mode=7 area=3 sub=4 phase=4 boundary=0 overflow=0 intervals=100 late=9 early=0 maxVblanks=3\n';
const out=review(log);
assert(out.includes('9.00%') && out.includes('restores   2') && out.includes('preparations   10'),out);
assert(review(prefix).includes('No deferred preparations'));
assert(review(log.replace('boundary=0','boundary=1')).includes('Need Full Garil'));
for(const [a,b] of [['liveFull=1','liveFull=0'],['PASS','FAIL'],['deferred=10','deferred=4'],['restored=2','restored=11'],['8000','4000'],['frame=240','frame=120'],['late=9','late=101'],['deferred=10','deferred=x']])
    assert(review(log.replace(a,b)).startsWith('CHECK'),a);
assert(review(log+'[FieldRebuildTrace] version=1\n').startsWith('CHECK'));
assert(out.includes('offset change   43') && out.includes('UV 32   XYZ 21'));
assert(review(log.replace('intervals=100','intervals=120')).includes('9 / 120 late'));
for(const [a,b] of [['staticOnly=1','staticOnly=0'],['shifted=43','shifted=51'],
 ['kept=50','kept=56'],['xyzHits=21','xyzHits=-1'],['frame=240','frame=241'],
 ['FieldSlotTotals','Wrong'],['quads=105','quads=50']])
 assert(review(log.replace(a,b)).startsWith('CHECK'),a);
console.log('PASS field slot activity, complete A5 window, boundaries, empty and invalid logs');
