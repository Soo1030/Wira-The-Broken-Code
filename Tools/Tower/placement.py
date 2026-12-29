"""Build a projection from measured UE trace samples and the active C++ spawn definitions."""
from pathlib import Path
import re, json, csv, math
root=Path.cwd()
out=root/'Saved/TowerQA'
def read(file):return Path(file).read_text(encoding='utf-8-sig')
def dump(path,data):path.write_text(json.dumps(data,ensure_ascii=False,indent=1),encoding='utf8')
campaign=read('Source/Wira/Game/WiraCampaign.cpp')
files=read('Source/Wira/Game/WiraField.cpp')
actors=json.loads(read(out/'original.json'))['actors']
grid=json.loads(read(out/'grid.json'))
folder=out/'Level3'
folder.mkdir(exist_ok=True)
rows=[]
def add(name,category,xyz,source):
    x,y,z=xyz
    rows.append(dict(label=name,kind=category,x_cm=x,y_cm=y,z_cm=z,source=source))
start=next(a for a in actors if a['actor_class']=='PlayerStart')
add('Start','PlayerStart',start['location_cm'],'Editor')
for j,line in enumerate(files.split('const FPanelSpec Tower[]={')[1].split('};')[0].splitlines()):
    match=re.search(r'\{\{([^}]+)\},[^,]+,TEXT\("Tower\.([^"]+)',line)
    if match:add(match[2],'Evidence',list(map(float,match[1].split(','))),'SetupField')
for line in campaign.split('const FEntry TowerEntries[]={')[1].split('};')[0].splitlines():
    if 'EWiraPuzzleKind' not in line:continue
    name=line.split('EWiraPuzzleKind::')[1].split(',')[0]
    for k,xyz in zip(['Pad','Return','Sphere'],re.findall(r'\{([-0-9.,]+)\}',line)):
        add(name,k,list(map(float,xyz.split(','))),'BuildRepairRooms')
spawn=re.search(r'Stage==2\?FVector\(-45,3200,102\):FVector\(([^)]+)',campaign)
add('Scavenger','Spawn',list(map(float,spawn[1].split(','))),'SetupCampaign')
for k in ['PatrolPoints','Cover','RetreatPoints']:
    for j,pair in enumerate(re.findall(r'Post\(([-0-9]+),([-0-9]+)\)',campaign.split('E->'+k+'={')[1].split('};')[0])):
        add(k+str(j+1),'AI',[int(pair[0]),int(pair[1]),2540],'SetupCampaign')
kiosk=next(a for a in actors if a['label']=='Cube_004')
add('Terminal','Exit',[(kiosk['min_cm'][0]+kiosk['max_cm'][0])/2,kiosk['max_cm'][1],kiosk['min_cm'][2]+102],'ConfigureDeployment / mesh face')
dump(folder/'Gameplay_Actors.json',rows)
with (folder/'Gameplay_Actors.csv').open('w',encoding='utf-8-sig',newline='') as f:
    w=csv.DictWriter(f,rows[0].keys());w.writeheader();w.writerows(rows)
dump(folder/'Environment_Layout.json',[{k:a.get(k) for k in ('label','actor_class','asset','min_cm','max_cm','trace','primitive_modes_pawn')} for a in actors if a['actor_class'] in ['StaticMeshActor','PlayerStart']])
dump(folder/'Map_Bounds.json',dict(unit='cm',sample_rect=[-1750,-1750,1750,3750],step=50,deck_top_z=[1700,1803,2110,2160,2447,2781],notes='Trace window only. Uppermost hit is not a walkability test. Excludes sky and bottom of shaft.'))
svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1140" height="830" viewBox="0 0 1140 830"><rect width="1140" height="830" fill="#04111e"/><g font-family="Segoe UI,Arial" fill="#dff8ff">']
def txt(x,y,s,color='#dff8ff',size=16):svg.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}">{s}</text>')
def pos(x,y):return 328+.121*x,540-.121*y
txt(35,40,'WIRA    /    03     CORE TOWER',size=25)
txt(35,71,'UE collision samples  +  configured mission anchors   ·   50 cm grid','#73dbee')
for x,y,s,c in grid:
    if not s:continue
    X,Y=pos(x,y)
    tone=['#214363','#225967','#285778','#326181','#40618a','#534885'][min(5,max(0,round((s[0]-1700)/210)))]
    svg.append(f'<rect x="{X-3:.1f}" y="{Y-3:.1f}" width="6.2" height="6.2" fill="{tone}"/>')
legend={'PlayerStart':'#ffffff','Evidence':'#ffba51','Pad':'#55ecff','Return':'#92b1bc','Sphere':'#59ffb1','Spawn':'#ff4b69','AI':'#ff9275','Exit':'#d0a3ff'}
# Keep the physical anchor in place. Offset only its numbered badge in dense clusters.
badges={'Return:Firewall':(-12,-10),'Sphere:Firewall':(-14,14),
        'Return:Memory':(-14,14),'Sphere:Memory':(-6,-11),
        'Return:Integrity':(-32,-29),'Sphere:Integrity':(0,-16),
        'Spawn:Scavenger':(18,-20),'AI:PatrolPoints1':(9,28),
        'AI:RetreatPoints1':(-16,20),'AI:Cover2':(11,-15)}
used=[]
for j,r in enumerate(rows,1):
    x,y=pos(r['x_cm'],r['y_cm']);k=r['kind'];color=legend[k]
    dx,dy=badges.get(k+':'+r['label'],(0,0))
    if dx or dy:
        svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3" fill="{color}" stroke="#00151c"/>')
        svg.append(f'<path d="M{x:.1f} {y:.1f}l{dx} {dy}" stroke="{color}" fill="none"/>')
        x+=dx;y+=dy
    for n,a,b in used:
        if math.hypot(x-a,y-b)<21:raise ValueError(f'Overlapping badges {j}, {n}')
    used.append((j,x,y))
    svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="10" fill="{color}" stroke="#00151c"/>')
    txt(x-(6 if j>=10 else 3),y+4,str(j),'#00151c',11)
    yy=131+27*j
    txt(625,yy,str(j).zfill(2),color);txt(670,yy,r['label'],color);txt(805,yy,k)
    txt(912,yy,'  /  '.join(str(round(r[t])) for t in ['x_cm','y_cm','z_cm']),'#b4d3ec',14)
for x,heading in [(625,'ID'),(670,'ANCHOR'),(805,'TYPE'),(912,'X   /   Y   /   Z    cm')]:txt(x,113,heading,'#73dbee',14)
txt(28,164,'+Y ↑');txt(28,190,'+X →')
svg.append('<path d="M112 781v8h121v-8" stroke="#8dffff" stroke-width="3" fill="none"/>')
txt(248,793,'10 m');txt(625,772,'Deck heights  17.0  /  18.03  /  21.1  /  21.6  /  24.47  /  27.81 m')
txt(625,801,'Diagram only. Samples may include obstacles, not NavMesh.','#73dbee',14)
svg.append('</g></svg>')
(folder/'Annotated_Map.svg').write_text(''.join(svg),encoding='utf8')
print(len(rows),len(grid))
