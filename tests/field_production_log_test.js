// Run from repo root. Optional argument is the original 10G device log.
const fs=require('fs'), assert=require('assert');
const script=fs.readFileSync('docs/Lagi_P14B11_validation.html','utf8').split('<script>')[1].split('</script>')[0];
new Function(script);
const review=new Function(script.slice(script.indexOf('function review'),script.indexOf("el('file').onchange"))+'return review')();
const build='[FieldProduction] version=1 compact=1 sampledChecks=1\n';
const startup=build+'[FixedPacing] version=1 exchange=1 overlap=1\n[PlacementBuild] version=1\n[FieldSlots] version=1 staticOnly=1\n[BaseStreams] version=1 liveFull=1 identity=1\n[VDP1RetainProbe] result=PASS\n';
const row='[FlightDeadlineContext] mode=7 area=3 sub=4 phase=4 boundary=0 overflow=0 intervals=120 late=3 early=0 maxVblanks=3\n';
const log=startup+row+row.replace('boundary=0','boundary=1')+row.replace('mode=7','mode=3');
const result=review(log+'[FieldEndStall] frame=7504 endUs=485217\n');
for(const str of ['2.50%','485.22 ms','3 / 120 late','intervals  240'])assert(result.includes(str),result);
assert(review(startup).includes('Need Full Garil'));
for(const bad of [log+build,log.replace('PASS','FAIL'),log.replace('late=3','late=121'),
 log.replace('compact=1','compact=0'),log+'[PlacementFault] frame=3',log+'[PlacementPrep] frame=3',
 log+'[VDP2SnapshotTextPublish] totalMismatch=1',log+'[NativeScenePresent] displayFailed'])
 assert(review(bad).startsWith('CHECK'),bad);
if(process.argv[2]){
 const raw=fs.readFileSync(process.argv[2],'utf8');
 assert(review(raw).startsWith('CHECK BUILD'));
 const mock=build+raw.split(/\r?\n/).filter(x=>!/^\[(PlacementPrep|FlightPresentOutlier|FlightPresentSubmit|FieldSlotTotals|BaseStreamTotals)\]/.test(x)).join('\n');
 const out=review(mock);
 for(const expected of ['28 late / 3910','missed 0.72%','7 / 120 late across 29'])assert(out.includes(expected),out);
}
console.log('PASS production profile, deadline totals, exclusions, stalls and failure detection');
