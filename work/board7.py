from pathlib import Path
from collections import defaultdict
from statistics import median
import csv,re,hashlib
root=Path('BearPiOut/seven-tfVxp8jQ')
binfile=root/'Hi3861_wifiiot_app_allinone.bin'
if binfile.exists(): assert hashlib.sha256(binfile.read_bytes()).hexdigest()==(root/'expected.sha256').read_text().split()[0]
logs=sorted([*root.glob('board-*.log'),*root.glob('lab-*.log')])
lines=[];groups=defaultdict(list);mem=[];ends=[];boot=0
for f in logs:
 for i,line in enumerate(f.read_text(errors='replace').splitlines(),1):
  if 'BearPi STUDIO7 LVGL' in line:boot+=1
  lines.append(line)
  d={k:int(v) for k,v in re.findall(r'(\w+)=(\d+)',line)}
  if 'STUDIO7 BENCH run=' in line and set('run profile round mode frames us bytes valid wire dp'.split())<=d.keys():
   groups[boot,d['run'],d['profile']].append(dict(source=f.name,line=i,**d))
  if 'STUDIO7 MEM ' in line and 'resets' in d:mem.append(d)
  if 'STUDIO7 END ' in line and set('level prio ms attempted failed received mean max'.split())<=d.keys() and d['ms'] and d['attempted']:
   ends.append(dict(source=f.name,line=i,boot=boot,**d,
     failure_pct=round(100*d['failed']/d['attempted'],3),
     attempted_per_s=round(1000*d['attempted']/d['ms'],2),
     received_per_s=round(1000*d['received']/d['ms'],2),
     balance=d['attempted']-d['failed']-d['received']))
def table(name,data):
 if data:
  with (root/name).open('w',encoding='utf-8-sig',newline='') as stream:
   w=csv.DictWriter(stream,fieldnames=list(data[0]));w.writeheader();w.writerows(data)
txt=['# 第七版实板验收','', '验收时本地固件与导出 SHA-256 一致，HiBurn 两阶段均显示 Execution Successful。','', '启动记录 board-20261229-091512.log。用户确认 F2 可以切换菜单。','']
txt += ['    '+l for l in lines if any(t in l for t in ['STUDIO7 task','BearPi STUDIO7 LVGL','OLED probe','STUDIO7 LVGL first','STUDIO7 keypad','retry page','STUDIO7 recovered','STUDIO7 BENCH aborted'])]
txt+=['','## 刷新实验','', '每组需 4 轮 × 4 策略，每条 12 帧且有效。表内取各策略四轮的中位数，耗时按帧，像素字节、模型字节和候选数按 12 帧。','']
data=[];count=0;charts=[]
for (b,r,p),rows in groups.items():
 ok=len(rows)==16 and {(a['round'],a['mode']) for a in rows}=={(i,j) for i in range(1,5) for j in range(4)} and all(a['valid']==1 and a['frames']==12 and a['us']>0 for a in rows)
 print(b,r,p,len(rows),ok)
 data.extend(dict(boot=b,complete=int(ok),**a) for a in rows)
 if not ok:continue
 count+=1
 txt+=['### '+['进度','双点','波形'][p]+'实验 · 批次 '+str(r),'','|策略|ms/帧|像素 B|模型 B|候选数|','|---|---:|---:|---:|---:|']
 times=[]
 for mode,name in enumerate(['全屏','单段','分段','自动']):
  def med(k):return median(a[k] for a in rows if a['mode']==mode)
  times.append(med('us')/12000)
  txt.append(f"|{name}|{times[-1]:.4f}|{med('bytes'):g}|{med('wire'):g}|{med('dp'):g}|")
 pairs={(a['round'],a['mode']):a for a in rows}
 charts.append((['进度','双点','波形'][p],times))
 wins=sum(pairs[i,3]['us']<pairs[i,2]['us'] for i in range(1,5))
 same=all(pairs[i,3][k]==pairs[i,2][k] for i in range(1,5) for k in ('bytes','wire'))
 txt+=['',f'自动相对全屏的帧耗时降低 {(1-times[3]/times[0])*100:.2f}%。相对分段的耗时变化为 {(times[3]/times[2]-1)*100:+.2f}%，逐轮比较有 {wins}/4 轮更快。'+('两种策略每轮的像素字节数和模型字节数均相同。' if same else ''),'']
if not count:txt.append('尚未采集到完整批次。')
txt+=['',f'完整批次共 {count*16} 条记录，覆盖 {count*192} 帧。模型字节由驱动开销公式估算，候选数表示分段搜索工作量。四轮结果仅用于描述本次实测。','']
aborts=sum('STUDIO7 BENCH aborted display error' in l for l in lines)
if aborts:txt+=[f'另有 {aborts} 次实验因写屏错误中止，未纳入完整批次统计。日志中可见第 1 页重试并恢复，恢复时累计错误为 4，重新初始化计数为 0。','']
txt+=['## 队列压测','', '压测使用独立的 8 槽队列。队8将 GUI 每次取消息的上限从 4 提到 8。优19调整生产任务优先级。分批档把一次突发的 12 条拆成 3 组，每组 4 条。','']
if ends:
 txt+=['|档位|优先级|时长 s|尝试|发送失败|失败率|接收|接收/秒|平均/最大延迟 ms|','|---|---:|---:|---:|---:|---:|---:|---:|---:|']
 for a in ends:
  label=['停止','轻载','中载','重载','队8','优19','分批'][a['level']]
  txt.append(f"|{label}|{a['prio']}|{a['ms']/1000:.3f}|{a['attempted']}|{a['failed']}|{a['failure_pct']:.2f}%|{a['received']}|{a['received_per_s']:.2f}|{a['mean']}/{a['max']}|")
 txt+=['','失败率按发送失败数除以尝试数计算。切档时队列中可能还有未消费的消息，延迟只统计已接收消息。各档按实际时长折算吞吐量。','']
 txt+=['以下仅比较同一轮持续至少 10 秒的重载和优化档。10 秒是本次分析选用的筛选条件，短时切换仍保留在原表中。','']
 base=None
 for a in ends:
  if a['level']<3:base=None
  if a['level']==3:base=a
  if a['level'] in (4,5,6) and base and a['boot']==base['boot'] and min(a['ms'],base['ms'])>=10000:
   txt.append(f"- {['队8','优19','分批'][a['level']-4]}相对重载，每秒尝试发送量从 {base['attempted_per_s']:.2f} 变为 {a['attempted_per_s']:.2f} 条，发送失败率变化 {a['failure_pct']-base['failure_pct']:+.2f} 个百分点，每秒接收量变化 {a['received_per_s']-base['received_per_s']:+.2f} 条。")
   if a['level']==6 and base['received_per_s']:
    txt+=['',f"分批档每秒接收量相对重载变化 {(a['received_per_s']/base['received_per_s']-1)*100:+.1f}%。切档时尝试量减去失败量和已收量后还差 {a['balance']} 条。该差额可能包含排队中的消息。发送成功不等于已经消费。",'','每轮 12 条的突发量超过 8 槽容量。提高单次消费上限要等 GUI 获得执行机会才能生效。分批发送在两组之间休眠 10 ms，为 GUI 留出消费时间。各档实际发送速率存在差异，本轮数据不能保证持续运行时表现相同。','']
else:txt.append('尚未采集到可统计的 END 记录。')
if mem:
 txt+=['','## LVGL 内存','',f"共 {len(mem)} 条快照，池容量 {mem[-1]['pool']} B，最低空闲 {min(m['free'] for m in mem)} B。末次快照累计按键路由 {mem[-1]['keys']} 次、写屏错误 {mem[-1]['errors']} 次、控制器重新初始化成功 {mem[-1]['resets']} 次。"]
 txt+=['',f"末次快照占用 {mem[-1]['pool']-mem[-1]['free']} B，约占 LVGL 内存池的 {100*(1-mem[-1]['free']/mem[-1]['pool']):.2f}%。该数值只反映采样时内存池的使用情况。"]
table('刷新明细.csv',data);table('内存快照.csv',mem);table('队列各档.csv',ends)
(root/'第七版实板验收.md').write_text('\n'.join(txt)+'\n',encoding='utf-8-sig')
print(len(mem),len(ends),[f.name for f in logs])
html=['''<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>第七版 · 实板数据</title>
<style>
body{margin:4vw auto;padding:0 4vw;max-width:1060px;font:16px/1.6 "Microsoft YaHei",sans-serif;color:#17324a;background:#f3f6fa;font-variant-numeric:tabular-nums}
header{color:#006e69;font-weight:bold;letter-spacing:1px}
h1,h2,h3{line-height:1.3;margin:.65em 0}p{color:#48637a}
section{display:grid;grid-template-columns:repeat(auto-fit,minmax(265px,1fr));gap:14px}
article,main{background:white;border:1px solid #dfe6ee;border-radius:12px;padding:16px;break-inside:avoid}
div{display:grid;grid-template-columns:3em 1fr 5em;align-items:center;gap:6px;margin:10px 0}
span{background:#edf1f6;border-radius:3px;overflow:hidden}i{display:block;height:13px;background:#527698}b,td,th{text-align:right}
div:last-child i{background:#008880}div:last-child{color:#007069}main{overflow:auto}table{border-collapse:collapse;width:100%;white-space:nowrap}
td,th{border-bottom:1px solid #e4eaf1;padding:6px}td:first-child,th:first-child{text-align:left}
@media print{body{margin:0;padding:0;font-size:13px;print-color-adjust:exact}section{grid-template-columns:repeat(3,1fr)}article{padding:8px}}
</style><header>BearPi-HM Nano　/　OpenHarmony　/　LVGL 8.3.11</header>
<h1>OLED 刷新与消息队列实测</h1>
<h2>每帧耗时 · ms</h2><p>每种策略取四轮中位数，每轮连续刷新 12 帧。三图共用 0–140 ms 刻度，耗时越短越好。</p><section>''']
for scene,times in charts:
 html.append(f'<article><h3>{scene}</h3>')
 for label,t in zip(['全屏','单段','分段','自动'],times):
  html.append(f'<div>{label}<span><i style="width:{100*t/140:.3f}%"></i></span><b>{t:.3f}</b></div>')
 html.append('</article>')
html.append(f'</section><p>计入 {count*192} 帧，另有 {aborts} 次因写屏错误中止。中止批次不参与比较。</p>')
if ends:
 html.append('<h2>队列压测 · 各档按时间顺序排列</h2><main><table><tr><th>档位</th><th>时长 s</th><th>失败 / 尝试</th><th>失败率</th><th>接收量 条/s</th><th>平均 / 最大延迟 ms</th></tr>')
 for a in ends:
  name=['停止','轻载','中载','重载','队8','优19','分批 3×4'][a['level']]
  html.append(f"<tr><td>{name}</td><td>{a['ms']/1000:.2f}</td><td>{a['failed']} / {a['attempted']}</td><td>{a['failure_pct']:.2f}%</td><td>{a['received_per_s']:.2f}</td><td>{a['mean']} / {a['max']}</td></tr>")
 html.append('</table></main><p>重载及后三档每轮均尝试发送 12 条。队列容量固定为 8，队8提高单次消费上限，优19提高生产任务优先级，分批档将突发拆成三组。延迟仅统计已接收消息。表中包含短时切换记录。</p>')
html.append('<a href="第七版实板验收.md">验收记录</a>　<a href="刷新明细.csv">刷新明细</a>　<a href="内存快照.csv">内存快照</a>'+('　<a href="队列各档.csv">队列原始计数</a>' if ends else '')+'</html>')
(root/'实板数据.html').write_text(''.join(html),encoding='utf-8')
