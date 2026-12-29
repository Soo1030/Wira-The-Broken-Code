"""Report rough wall-clock frame intervals, not a replacement for a profiler.
Run with a packaged test log. Uses UE's modulo-1000 frame tag on WALK_POS.
"""
from pathlib import Path
import sys,re,statistics,datetime,collections
def estimate(path):
    intervals=collections.defaultdict(list)
    prev=None
    raw=Path(path).read_text(encoding='utf-8-sig',errors='replace')
    pattern=r'^\[([\d.:-]+)\]\[\s*(\d+)\].*?WALK_POS map=(\d+) step=(\d+).*?loc=X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)'
    for line in raw.splitlines():
        if ' [log]' in line:continue
        if 'LoadMap:' in line or 'WALK_FREELOOK' in line:prev=None
        match=re.match(pattern,line)
        if not match:continue
        now=datetime.datetime.strptime(match[1],'%Y.%m.%d-%H.%M.%S:%f')
        frame,stage,step=map(int,match.group(2,3,4))
        x,y,z=map(float,match.group(5,6,7))
        # Compare intervals with both samples on the same gameplay surface.
        mode='puzzle' if z>10000 else 'survey' if step in (23,31,32) else 'game' if step in (4,5,6,12,13,17,18,24,26,27,28,29,30,34,36,37,38,39,40,41) else 'other'
        if prev and prev[2]==stage and prev[3]==mode and mode!='other':
            dt=(now-prev[0]).total_seconds()
            frames=(frame-prev[1])%1000
            if 1.40<=dt<=2.10 and 0<frames<=dt*200:
                intervals[stage,mode].append((1000*dt/frames,round(x),round(y)))
        prev=now,frame,stage,mode
    for key,group in sorted(intervals.items()):
        samples=[g[0] for g in group]
        worst,x,y=max(group)
        print(*key,len(group),'windows, median',round(statistics.median(samples),1),'slowest',round(worst,1),'ms/frame, end',x,y)
if __name__=='__main__':estimate(sys.argv[1])
