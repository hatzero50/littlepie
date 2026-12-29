"""Usage: python results7.py board.log. Host timings are not board measurements."""
import re,sys,statistics
from pathlib import Path
from collections import defaultdict
groups=defaultdict(dict)
boot=0
for line in Path(sys.argv[1]).read_text(encoding='utf-8-sig',errors='replace').splitlines():
    if 'BearPi STUDIO7 LVGL' in line:boot+=1
    if 'STUDIO7 END' in line or 'STUDIO7 recovered' in line or 'STUDIO7 retry' in line:print(line)
    if 'STUDIO7 BENCH run=' not in line:continue
    d={k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)}
    if not set('run profile round mode frames us bytes valid wire dp'.split())<=d.keys():continue
    group=groups[boot,d['run'],d['profile']]
    k=d['round'],d['mode']
    group[k]=None if k in group else d
complete=set()
for (b,r,p),g in groups.items():
    if set(g)!={(i,j) for i in range(1,5) for j in range(4)} or not all(x and x['valid']==1 and x['frames']==12 and x['us']>0 for x in g.values()):
        print('INCOMPLETE',b,r,p);continue
    complete.add(p)
    print('boot/run/profile',b,r,p)
    for j in range(4):
        def med(k):return statistics.median(g[i,j][k] for i in range(1,5))
        print(['full','span','split','adaptive'][j],round(med('us')/12000,4),'ms/frame',med('bytes'),'pixels_B',med('wire'),'model_B',med('dp'),'candidates / 12 frames')
if complete!={0,1,2}:sys.exit('Missing complete profiles: '+str({0,1,2}-complete))
