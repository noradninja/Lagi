const fs=require('node:fs'), vm=require('node:vm'), assert=require('node:assert/strict');
const html=fs.readFileSync('docs/Lagi_E6F_validation.html','utf8');
const ctx={};vm.createContext(ctx);vm.runInContext(html.match(/<script>([\s\S]*?)<\/script>/)[1],ctx);
const log=`
[BattleXPEnemy] engine=e meter=m1 entry=29 xpBefore=0 xpAfter=20 dyneBefore=0 dyneAfter=10
[BattleXPEnemy] engine=e meter=m2 entry=30 xpBefore=20 xpAfter=30 dyneBefore=10 dyneAfter=15
[BattleXPResult] engine=e result=r rank=4 dragon=1 base=30 rated=45 xpBefore=100 xpAfter=145 dyneGrant=15 dyneBefore=100 dyneAfter=115 level=4
[BattleXPLevel] result=r old=4 new=5 gained=1 xp=145
[BattleXPThreshold] result=r stage=crossed level=5 xp=140
[BattleXPThreshold] result=r stage=next level=6 xp=180
[BattleXPProficiency] result=r stage=award axis=1 level=4 xp=100
[A7VisualAudit] id=1 actor=a formation=f number=0 age=10 previous=0 current=2 previousTicks=5 depth=0 loop=108
[NativeEffectSubmit] id=1 model=b generation=2 accepted=1 polygons=3 mesh=3
[NativeEffectAppend] id=1 model=b generation=2 polygons=3 mesh=3
[A7SplashAudit] id=2 actor=a age=12 crossing=1 depth=-2
[ParticleAudit] id=2 stage=create frames=2 cycleTicks=5 terminal=1 lifetime=0 scale=393216
[ParticleAudit] id=2 stage=end reason=animation ticks=6
[FieldCamera] stage=request keys=6
[FieldCamera] stage=tracking task=c
`;
const report=ctx.review(log);
assert.match(report,/2 meters, raw ledger 30/);
assert.match(report,/player level 4 -> 5/);
assert.match(report,/appended 1 \(3 mesh polygons\)/);
assert.match(report,/natural end 6 ticks/);
assert.match(report,/Consistency alerts: 0/);
assert.match(ctx.review(log.replace('xpAfter=145','xpAfter=146')),/Cumulative XP mismatch/);
assert.match(ctx.review(log.replace('stage=next level=6 xp=180','stage=next level=6 xp=130')),/Level threshold mismatch/);
assert.match(ctx.review(log.replace('reason=animation ticks=6','reason=animation ticks=8')),/Particle tick mismatch/);
assert.match(ctx.review('old log'),/No E.6F diagnostic markers/);
assert.match(ctx.review(log.replace(/\[NativeEffectAppend\].*/,'')).toString(),/append unconfirmed/);
console.log('E.6F offline diagnostic review: PASS (valid ledger, mismatch, thresholds, particle duration, missing append, old log)');
