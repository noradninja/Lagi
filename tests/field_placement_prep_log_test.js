// Run from the repository root. Optional argument is the packaged totals format.
const assert=require('assert'),fs=require('fs');
const html=fs.readFileSync('docs/Lagi_P14B10G_validation.html','utf8');
const script=html.split('<script>')[1].split('</script>')[0];
new Function(script);
const review=new Function(script.slice(script.indexOf('function review'),script.indexOf("el('file').onchange"))+'return review')();
const prefix='[PlacementBuild] version=1\n[FieldSlots] version=1 staticOnly=1\n[FixedPacing] version=1 exchange=1 overlap=1\n[BaseStreams] version=1 liveFull=1 identity=1\n[VDP1RetainProbe] result=PASS\n';
const prepFmt='[PlacementPrep] frame=%llu rebuilds=%u late=%u slotUs=%u materialUs=%u uvUs=%u indexUs=%u ranges=%u uvSkipped=%u xyzTransferred=%u audits=%u faults=%u\n';
function prep(...args){return prepFmt.replace(/%(?:llu|u)/g,()=>args.shift());}
const slotFmt='[FieldSlotTotals] frame=%llu plans=%llu fallback=%llu quads=%llu kept=%llu shifted=%llu uvHits=%llu xyzHits=%llu\n';
function slot(...args){return slotFmt.replace(/%llu/g,()=>args.shift());}
const fmt='[BaseStreamTotals] frame=%llu deferred=%llu skippedBytes=%llu restored=%llu\n';
if(process.argv[2])assert.strictEqual(fs.readFileSync(process.argv[2],'utf8'),prepFmt);
function totals(...values){return fmt.replace(/%llu/g,()=>values.shift());}
const log=prefix+prep(120,5,1,5,5,5,5,0,0,0,0,0)+prep(240,10,4,111,999,553,563,6,43,23,2,0)+slot(120,1,0,50,0,0,0,0)+slot(240,2,0,105,50,43,32,21)+totals(120,5,5000,1)+totals(240,10,8000,2)+
  '[FlightDeadlineContext] mode=7 area=3 sub=4 phase=4 boundary=0 overflow=0 frame=240 intervals=100 late=9 early=0 maxVblanks=3\n';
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
const full=log.replace('intervals=100','intervals=120');
const summary=review(full+'[FieldEndStall] frame=7504 endUs=485217\n');
for(const str of ['485.22 ms','10 rebuilds, 4 late','UV quads skipped   43','visible XYZ checks avoided   23','Slot planning   11.1'])
 assert(summary.includes(str),summary);
for(const [a,b] of [['PlacementBuild','Other'],['faults=0','faults=1'],['late=4','late=10'],
 ['PlacementPrep','Other'],['xyzTransferred=23','xyzTransferred=44'],['frame=240 intervals','frame=239 intervals'],
 ['slotUs=111','slotUs=x'],['rebuilds=10','rebuilds=121']])
 assert(review(full.replace(a,b)).startsWith('CHECK'),a);
assert(review(full+'[PlacementFault] frame=1\n').startsWith('CHECK'));
if(process.argv[3]){
 const baseline=fs.readFileSync(process.argv[3],'utf8');
 assert(review(baseline).startsWith('CHECK BUILD'));
 const mock='[PlacementBuild] version=1\n'+baseline.replace(/^\[FieldSlotTotals\] frame=(\d+)/gm,
    (row,n)=>prep(n,0,0,0,0,0,0,0,0,0,0,0)+row);
 assert(review(mock).includes('missed 7.07%') && review(mock).includes('32 / 120 late across 34'),review(mock));
}
console.log('PASS placement costs, exceptional waits, full and partial windows, build and fault rejection');
