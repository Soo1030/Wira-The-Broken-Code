"""Read completed UE CSV Profiler windows. Correlate by UE frame counter, never by fixed FPS."""
from pathlib import Path
import csv,datetime as dt,json,re,sys,statistics as st,collections,math,bisect
keys=['FrameTime','GameThreadTime','RenderThreadTime','GPUTime','GPU/Lights','GPU/Translucency','GPU/ShadowDepths',
      'GPU/FXSystemPostRenderOpaque','Particles/GameThread/CoreSystems_CascadeSystemWorldManager','Exclusive/GameThread/Animation','PhysicalUsedMB','GPUMem/LocalUsedMB','LightCount/All']
def measure(run):
    assert re.fullmatch(r'\w+',run)
    raw=Path('Saved/Logs',run+'.log').read_text(errors='replace')
    starts=[]; maps=[]; closed={}; step=None
    for ln in raw.splitlines():
        m=re.match(r'\[([\d.:-]+)\]\[ *(\d+)\](.*)',ln)
        if not m or 'LogAutomationController:' in ln:continue
        stamp,idx,s=m.groups()
        if 'Capture Starting' in s:starts.append((int(idx),stamp))
        if 'Writing CSV to file' in s and starts:
            closed[Path(s.rsplit(' : ',1)[-1].strip()).name]=starts[-1]
        evt=re.search(r'WALK_STEP map=(-?\d+) step=(\d+)',s)
        if evt: step=tuple(map(int,evt.groups()))
        elif 'LogLoad: LoadMap:' in s:step=None
        else:continue
        maps.append((stamp,int(idx),step))
    times=[r[0] for r in maps]
    result=collections.defaultdict(list)
    used=0
    for f in sorted(Path('Saved/WalkQA',run,'Saved/Profiling/CSV').glob('*.csv')):
        if f.name not in closed:continue
        with f.open(encoding='utf-8-sig',errors='replace') as fi: rows=list(csv.reader(fi))
        if len(rows) not in (103,253,503) or rows[-1][0]!='[HasHeaderRowAtEnd]':continue
        head=rows[-2]; indexes=[head.index(k) if k in head else -1 for k in keys]
        if -1 in indexes[:4]:continue
        first,ts=closed[f.name];start=bisect.bisect_right(times,ts)
        # Cut before the overlapping audit interval. Do not use contaminated windows.
        if run=='FeelBase2' and not any(ts<t<'2026.12.27-05.59.23:000' for _,t in starts):continue
        step=maps[start-1][2] if start else None
        stop=next((stamp for _,stamp in starts if stamp>ts),'9999')
        changes={((idx-first)%1000):v for stamp,idx,v in maps[start:bisect.bisect_left(times,stop)]}
        for n,line in enumerate(rows[1:-2]):
            if n in changes:step=changes[n]
            if not step:continue
            level,kind=step
            label=None
            if kind in (7,8,9,10):label='Puzzles'
            elif kind in (43,44):label='Boss'
            elif kind==5:label=['Tutorial fight','Main fight','Lvl2 fight','Tower fight'][level] if 0<=level<=3 else None
            elif level==0 and kind in (4,24):label='Tutorial road'
            if not label:continue
            def val(i):
                if i<0 or i>=len(line) or not line[i]:return None
                try:return float(line[i])
                except ValueError:return None
            v=[val(i) for i in indexes]
            if v[0] and v[0]>0:result[label].append(v)
        used+=1
    out={}
    for k,rows in result.items():
        data=sorted(v[0] for v in rows)
        def quant(p):return round(data[math.ceil(len(data)*p)-1],2)
        row=dict(n=len(data),seconds=round(sum(data)/1000,2),avg_fps=round(1000/st.mean(data),2),p50=quant(.5),p95=quant(.95),p99=quant(.99),worst=quant(1),gt50=sum(x>50 for x in data),gt100=sum(x>100 for x in data))
        for i,col in enumerate(keys):
            values=[v[i] for v in rows if v[i]!=None]
            row[col]=round((max if 'MB' in col else st.mean)(values),4) if values else None
        out[k]=row
    print(run,'complete captures:',used)
    for k,v in out.items():print(k,*[v[q] for q in ['n','avg_fps','p95','worst','GameThreadTime','RenderThreadTime','GPUTime','GPU/Lights','PhysicalUsedMB']])
    Path('Saved/Feel',run+'_profile.json').write_text(json.dumps(dict(run=run,windows=used,segments=out),indent=2))
if __name__=='__main__':
    for name in sys.argv[1:]:measure(name)
