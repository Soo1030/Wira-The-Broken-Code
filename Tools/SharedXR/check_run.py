"""Read-only acceptance checks against Development log evidence. Never treats a mono run as HMD."""
import sys
import re
import datetime
import statistics
from pathlib import Path
from collections import Counter, defaultdict


def verify(run):
    assert re.fullmatch(r"\w+",run)
    text = (Path("Saved/Logs") / (run+".log")).read_text(encoding="utf-8-sig",errors="replace")
    assert "Result={Success} Name={MainRoute}" in text and "Result={Fail}" not in text
    assert not any(item in text for item in ("WALK_FAIL", "Fatal error:", "Assertion failed", "Ensure condition failed", ": Error:"))
    text = "\n".join(line for line in text.splitlines() if "LogAutomationController: LogTemp" not in line)
    vr = "XR_SIM synthetic poses" in text
    assert "WALK_SUCCESS START" in text
    solved = Counter(map(int,re.findall(r"WALK_SOLVED kind=(\d+) clues=\d+ H=3",text)))
    assert set(solved) == set(range(9)), solved
    collected = []
    for stage,expected in enumerate((1,3,3,3)):
        rows = re.findall(rf"WALK_COLLECT stage={stage} ID=(\w+) count=(\d+)",text)
        ids = [name for name,_ in rows]
        assert len(set(ids)) == expected and sorted(int(n) for _,n in rows)==list(range(1,expected+1)),rows
        assert text.count(f"WIRA_UNLOCK stage={stage} arrests=1 codex={expected}")==1,stage
        collected.extend(ids)
        print("Stage",stage,ids)
    assert len(set(collected))==10
    assert text.count('WIRA_SAVE verified') >= 5
    assert 'WALK_COLLECT stage=0 ID=Training_01 count=1' in text
    assert text.count('FINALE_DECK clear=1 nav=1') == 2
    assert text.count('FINALE_READY hp=100 vip=500 codex=3 arrest=1') == 2
    click = "XR_SIM_MENU" if vr else "WALK_CLICK"
    events = [click+" START", "WIRA_UNLOCK stage=1", click+" CONTINUE EXPLORING", click+" NEXT LEVEL",
              "WIRA_UNLOCK stage=2", click+" NEXT LEVEL", "WIRA_UNLOCK stage=3", click+" FINAL ENCOUNTER",
              "FINALE_ARMED", click+" RETRY", "FINALE_ARMED", "WIRA_VIP_RESOLVED", "WIRA_SAVE verified",
              "FINALE_WON", click+" MAIN MENU"]
    cursor = 0
    for event in events:
        at = text.find(event,cursor)
        assert at >= 0,event
        cursor = at+len(event)
    for event, expected in (("FINALE_WON",1), ("WIRA_VIP_RESOLVED",1), ("FINALE_ARMED",2),
                            (click+" NEXT LEVEL",2),(click+" FINAL ENCOUNTER",1)):
        assert text.count(event)==expected,(event,text.count(event))
    if vr:
        assert set(re.findall(r"XR_SIM_POSE stage=(\d)",text))==set("0123")
        assert "XR_SIM_PUNCH valid=1" in text and "XR_SIM_CUFF" in text
        assert "XR_HAND XRGloveL bones=4 poses=7" in text and "XR_HAND XRGloveR bones=4 poses=7" in text
        assert "hmd=1" not in text and "-NoHMD" in text
        assert text.count("XR_SIM_MENU RESUME") >= 1
        if "-WiraXRBoth" in text:
            assert text.count("XR_SIM_PUNCH valid=1 hp=100->90 left=0")==1
            assert text.count("XR_SIM_PUNCH valid=1 hp=90->80 left=1")==1
            assert text.count("XR_SIM_KICK hp=80->70")==1
            assert "XR_SIM_KICK" in text and set(re.findall(r"XR_SIM_PUNCH valid=1 .*left=(\d)",text))=={"0","1"}
    previous = {}
    samples = defaultdict(list)
    for t,idx,stage in re.findall(r"\[([\d.:-]+)\]\[\s*(\d+)\].*?WALK_POS map=(\d)",text):
        now = datetime.datetime.strptime(t,"%Y.%m.%d-%H.%M.%S:%f")
        if stage in previous:
            prior,frame=previous[stage]
            seconds=(now-prior).total_seconds()
            if 1.0<=seconds<=2.25:
                samples[stage].append(((int(idx)-frame)%1000)/seconds)
        previous[stage]=(now,int(idx))
    print(run,"simulated VR" if vr else "PC", "monoscopic log frame intervals")
    for stage,vals in sorted(samples.items()):
        print(stage,len(vals),"median_fps %.2f min_fps %.2f"%(statistics.median(vals),min(vals)))
    print("WIRA_CHECK_PASS",run,"kinds",sorted(solved))


if __name__=="__main__":
    for run in sys.argv[1:]:
        verify(run)
