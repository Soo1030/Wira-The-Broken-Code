"""Audit mandatory PC route and isolated combat evidence from UE logs. No asset or save writes."""
from pathlib import Path
from collections import Counter
import sys,re,json

base=Path('Saved/Logs')
def logged(name,task):
    raw=(base/(name+'.log')).read_text(encoding='utf-8-sig',errors='replace')
    s='\n'.join(l for l in raw.splitlines() if ' [log]' not in l)
    if not re.search(r'Test Completed\. Result=\{Success\} Name=\{'+task+'}',s):raise ValueError('Incomplete '+name)
    if re.search(r'Fatal error|Assertion failed|Ensure condition failed|: Error:|FIGHT_CHECK FAIL|WALK_FAIL|Result=\{Fail',s):raise ValueError(name)
    return s
def check(status,msg):
    if not status:raise ValueError(msg)
def fight(vip,attack,miss,bike,cable):
    results={}
    for run,tests in [(vip,['slot 2 locked','deliberate rifle pickup','20 live damage','shield at 70 percent','shield blocks live shot','phase three at 30 percent','disruption opens vulnerability','live finish','VIP retry reset','phase three burst 50 once']),
                      (attack,['device 50 once','stun 15 once','scanner tracking','one E arrest']),
                      (miss,['ambush hit 10','walk outside device radius','missed voltage no stack','voltage decays after eight seconds'])]:
        s=logged(run,'CombatLab')
        for item in tests:check('FIGHT_CHECK PASS '+item in s,item)
        results[run]=s.count('FIGHT_CHECK PASS')
    for run,expected in [(bike,[('40','0'),('0','0')]),(cable,[('30','1'),('30','2'),('30','3')])]:
        s=logged(run,'MainRoute')
        hits=re.findall(r'DUEL stage=\d round=\d loss=(\d+) stacks=(\d+)',s)
        check(hits==expected,(run,hits))
        results[run]=hits
    return results
def tower(name):
    s=logged(name,'MainRoute')
    for item in ['WALK_FREELOOK map=3','body=SK_Rover hp=250 normal=10 special=50','WIRA_UNLOCK stage=3 arrests=1 codex=3',
                 'DETECTIVE_ARCHIVE /Game/FirstPerson/Lvl_FirstPerson read=3 verified=3 resolved=3 codex=3 arrests=1',
                 'DETECTIVE_SUSPECT stage=3','WIRA_DEPLOY stage=3','WALK_CLICK CONTINUE EXPLORING','WALK_CLICK MAIN MENU']:
        check(item in s,item)
    check(any('/Game/FirstPerson/Lvl_FirstPerson' in line.split(' unlocked=')[0] for line in s.splitlines() if 'WIRA_SAVE verified completed=' in line),'save slot')
    check(s.count('WIRA_UNLOCK stage=3')==1,'duplicate unlock')
    check(s.index('WIRA_UNLOCK stage=3')<s.index('DETECTIVE_ARCHIVE /Game/FirstPerson/Lvl_FirstPerson'),'mission complete before terminal')
    for k in range(6,9):
        check(f'WALK_SOLVED kind={k} clues=0 H=3' in s,'hints')
        check(f'BAY_RETURN kind={k}' in s,'return')
        for key in ['LMB','E']:check(re.search(fr'HOLO_PRESS k={k} i=\d+ input={key}',s),f'input {k} {key}')
    for token in ['AUTH_LOCKED','GATE_REVEAL','DETECTIVE_ANALYSED','AUTH_REPAIRED']:
        values=set(re.findall(token+r' id=Tower\.(\w+)',s))
        check(values=={'Entry','Core','Archive'},(token,values))
    paths=set(re.findall('TOWER_PATH (.+?) full=1',s))
    check(len(paths)==6 and not re.search('TOWER_PATH .*full=0',s),'navigation')
    check('Campaign fall recovered' not in s,'route required a fall reset')
    if '-WiraTowerRetry' in s:
        check(s.count('TOWER_RETRY after first restored system')==1,'no F5 probe')
        first,last=s.split('TOWER_RETRY after first restored system')
        check('WALK_COLLECT stage=3 ID=L03_01 count=1' in first and 'WIRA_UNLOCK stage=3' not in first,'F5 baseline')
        check(re.findall(r'WALK_COLLECT stage=3 ID=(\S+) count=(\d)',last)==[('L03_01','1'),('L03_02','2'),('L03_03','3')],'F5 reset')
        check(s.count('WALK_FREELOOK map=3')==2,'both tower spawns')
        check('Set new viewmode:' not in last,'F5 triggered a debug view mode')
        check('TOWER_GLASS fallback=9' in last and set(re.findall(r'TOWER_INPUT locked puzzle=(\d)',last))==set('678'),'render fallback or combat lock after F5')
    if 'WALK_SUCCESS START' in s:
        maps=['/Game/Maps/TutorialMap','/Game/Maps/Main','/Game/FirstPerson/Lvl2','/Game/FirstPerson/Lvl_FirstPerson']
        saves=re.findall(r'WIRA_SAVE verified completed=(\S+) unlocked=(\S+)',s)
        check(len(saves)>=4,'not all stages saved')
        check(any(set(a.split(','))==set(maps[:3]) and set(b.split(','))==set(maps) for a,b in saves),'Tower must unlock from Lvl2')
        check(set(saves[-1][0].split(','))==set(maps) and set(saves[-1][1].split(','))==set(maps),'final save and no unavailable map')
        check(s.count('WALK_CLICK NEXT LEVEL')==2,'expected Main -> Lvl2 -> Tower')
        check(set(re.findall(r'WALK_FREELOOK map=(\d) no buttons',s))==set('0123'),'free mouse capture')
        check(Counter(re.findall(r'WIRA_UNLOCK stage=([123]) arrests=1 codex=3',s))==Counter('123'),'terminal unlock count')
        check(s.count('WALK_CLICK CONTINUE EXPLORING')==3,'terminal re-entry')
        if '-WiraRetryTest' in s:check(s.count('WALK_CLICK RETRY')==1 and s.count('WALK_FREELOOK map=1')==2,'defeat retry')
    return dict(log=name,paths=len(paths),collect=re.findall(r'WALK_COLLECT stage=3 ID=(\S+)',s),
                scan_samples=re.findall(r'DETECTIVE_SAMPLE stage=3 (.*)',s),
                warnings=dict(Counter(re.findall(r'(\w+): Warning:',s))))
if __name__=='__main__':
    result=fight('TowerVIP','TowerFighter','TowerAvoid','TowerBike','TowerCable')
    print('COMBAT',result)
    print('TOWER',tower(sys.argv[1]))
