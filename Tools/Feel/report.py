"""Measure real UE events with frame rollover. Run only on local logs after capture."""
import sys,datetime as dt,statistics as st,json,re,collections
from pathlib import Path
def report(name):
    log=Path('Saved/Logs',name+'.log').read_text(errors='replace')
    begin=log.split('LogAutomationController: Display: Test Completed')[0]
    ok='Result={Success}' in log and 'Result={Fail}' not in log and 'FIGHT_CHECK FAIL' not in log and 'WALK_FAIL ' not in log
    events=re.findall(r'^\[([\d.:-]+)\]\[ *(\d+)\]LogTemp: Display: ((?:FIGHT_STEP|WALK_STEP|COMBAT_IMPACT|WIRA_CONTACT|FEEL_FINAL_FIST|FEEL_SOUND|FEEL_TAG|FEEL_SAVE|FEEL_MASTER|PUSH distance|WIRA_FX|WALK_DEVICE|FIGHT_CHECK|DUEL stage|WIRA_UNLOCK|FINALE_WON|WALK_SOLVED|WIRA_SAVE verified|WIRA_VIP_RESOLVED).*)',begin,re.M)
    steps=[(dt.datetime.strptime(d,'%Y.%m.%d-%H.%M.%S:%f'),int(f),s) for d,f,s in events if s.startswith('FIGHT_STEP')]
    intervals=[]
    for (d,f,s),(d2,f2,n) in zip(steps,steps[1:]):
        t=(d2-d).total_seconds()
        if t>=.2 and t<7 and not s.startswith('FIGHT_STEP 14'):intervals.append((t,(f2-f)%1000))
    data=[s for _,_,s in events]
    def counts(prefix,pos):
        return dict(collections.Counter(s.split()[pos] for s in data if s.startswith(prefix)))
    result=dict(success=ok,checks=sum(s.startswith('FIGHT_CHECK PASS') for s in data),
         step_fps=round(sum(i[1] for i in intervals)/sum(i[0] for i in intervals),2) if intervals else None,
         impacts=counts('COMBAT_IMPACT',2),sounds=counts('FEEL_SOUND',1),
         fx=counts('WIRA_FX',1),takes=sorted(set(re.findall('FIN_CLIP (\\w+)',begin))),
         events=[s for s in data if s.startswith(('WIRA_CONTACT','FEEL_FINAL_FIST','FEEL_SAVE','FEEL_MASTER','PUSH distance','DUEL stage','WALK_DEVICE','WIRA_UNLOCK','FINALE_WON','WIRA_VIP_RESOLVED','WALK_SOLVED','WIRA_SAVE verified','COMBAT_IMPACT'))])
    print(name,ok,'checks',result['checks'],'fps',result['step_fps'],'fx',len(result['fx']),'takes',len(result['takes']),'events',len(result['events']))
    return result
summary={n:report(n) for n in sys.argv[1:]}
Path('Saved/Feel/review.json').write_text(json.dumps(summary,indent=2))
