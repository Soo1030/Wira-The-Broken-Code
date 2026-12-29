"""Validate a complete Wira.Play.MainRoute run. Reads logs only, including retries."""
import argparse
import collections
import re
from pathlib import Path

IDS = [('Training.Patrol','Training.Uplink'), ('Aid.Receipt','Aid.Fault','Aid.Dispatch'),
       ('Haze.Air','Haze.Cable','Haze.Cargo'), ('Tower.Entry','Tower.Core','Tower.Archive')]

def require(condition, detail):
    if not condition:
        raise ValueError(detail)

def check(path):
    lines = path.read_text(encoding='utf8', errors='replace').splitlines()
    log = '\n'.join(row for row in lines if ' [log]' not in row)
    require('WALK_SUCCESS START' in log and 'Result={Success} Name={MainRoute}' in log, 'Missing completion')
    require(not re.search(r'WALK_FAIL|Fatal error|Ensure condition failed|: Error:|ObjectSerializationError|Result=\{Fail\}',log), 'Runtime failure')
    runs = re.split(r'(?=AUTH_LOCKED id=Training\.Uplink\b|KIT_MOUNT id=(?:Aid\.Receipt|Haze\.Air|Tower\.Entry)\b)', log)[1:]
    completed = {}
    for scene in runs:
        first = scene.split('id=',1)[1].split()[0]
        stage = next(i for i, names in enumerate(IDS) if first in names)
        ids = set(IDS[stage])
        locks = re.findall(r'AUTH_LOCKED id=(\S+)',scene)
        expected = ids - {'Training.Patrol'}
        require(collections.Counter(locks) == collections.Counter(expected), ('locked gates',locks))
        analysed = re.findall(r'DETECTIVE_ANALYSED id=(\S+)',scene)
        logged = re.findall(r'CITY_LOG stage=\d+ node=.+? id=(\S+)',scene)
        revealed = re.findall(r'GATE_REVEAL id=(\S+)',scene)
        live = re.findall(r'GATE_LIVE pad=\d+ stepOff=(\d)',scene)
        restored = re.findall(r'AUTH_REPAIRED id=(\S+)',scene)
        order = [int(k) for k in re.findall(r'WALK_SOLVED kind=(\d)',scene)]
        require(analysed==logged and len(set(logged))==len(logged) and set(logged)<=ids, ('verify',logged))
        require(revealed==[k for k in logged if k in expected] and len(live)==len(revealed), ('activation',revealed,live))
        if stage:
            require(not re.search(r'DETECTIVE_VERIFIED stage=[123] file=\d inspect=1',scene), 'Manual city verification')
            require(not re.search(r'CITY_POWER .*?valid=0',scene), 'Light bank mismatch')
            require(len(set(restored))==len(restored) and restored==[IDS[stage][k-3*(stage-1)] for k in order], ('wrong restoration', restored,order))
            for key in restored:
                require(scene.index('GATE_REVEAL id='+key)<scene.index('AUTH_REPAIRED id='+key), key)
        collected = re.findall(r'WALK_COLLECT stage=\d ID=(\S+)',scene)
        require(len(set(collected))==len(collected), ('duplicate pickup',collected))
        if len(collected)==(3 if stage else 1):
            require(set(logged)==ids, ('incomplete case',stage))
            if stage:
                require(set(restored)==ids, ('incomplete physical check',stage))
                require(set(order)==set(range(3*(stage-1),stage*3)), ('wrong puzzle set',order))
                require(set(re.findall(r'CITY_POWER stage=\d solved=(\d)',scene))==set('0123'),'Missing power levels')
                if stage==2:
                    require(set(re.findall(r'INDUSTRIAL POWER\s+(\d+)%',scene))=={'0','33','67','100'}, 'Wrong power sequence')
            completed[stage]=order
        print('Stage',stage,'logged',logged,'puzzles',order,'stepOff',live,'items',len(collected))
    require(set(completed)=={0,1,2,3}, 'Missing campaign stage')
    require('WIRA_UNLOCK stage=3 arrests=1 codex=3' in log,'Tower requirements')
    require('DETECTIVE_ARCHIVE /Game/FirstPerson/Lvl_FirstPerson read=3 verified=3 resolved=3 codex=3 arrests=1' in log,'Tower archive')
    require('TOWER_PATH ' in log and log.count(' full=1')>=6 and not re.search(r'TOWER_PATH .*?full=0',log),'Tower tactical paths')
    require('TOWER_GLASS fallback=9' in log,'Tower glass fallback')
    require(set(re.findall(r'TOWER_INPUT locked puzzle=(\d)',log))==set('678'),'Tower puzzle input locks')
    if '-WiraTowerRetry' in log:
        require(log.count('AUTH_REPAIRED id=Tower.Entry')>=2,'Tower retry not verified')
    require('WIRA_SAVE verified completed=' in log,'Run with -WiraSaveProbe')
    if '-WiraPadProbe' in log:
        require('GATE_LIVE pad=1 stepOff=1' in log,'Missing overlap-at-activation test')
    if '-WiraOcclusionProbe' in log:
        require('DETECTIVE_OCCLUDED' in log,'Missing occlusion test')
    if '-WiraPowerRetry' in log:
        require(log.count('AUTH_REPAIRED id=Haze.Cable')>=2, 'Missing post-retry solve')
    if '-WiraRetryTest' in log:
        require(log.count('AUTH_LOCKED id=Aid.Receipt')>=2,'Missing retry')
    print('PASS',path.name,'visits',len(runs))
    return completed

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('logs',type=Path,nargs='+')
    parser.add_argument('--check-orders',action='store_true')
    args=parser.parse_args()
    results=[check(path) for path in args.logs]
    if args.check_orders:
        for stage in (1,2):
            require(len({tuple(x[stage]) for x in results})>1, ('Need alternate order',stage))
        print('PASS two distinct completion orders in each city')
