import re,sys,collections
mapa,nm=sys.argv[1],sys.argv[2]
flash=collections.Counter(); ram=collections.Counter(); sec=None
for line in open(mapa,errors='ignore'):
    m=re.match(r'^ (\.[\w.$-]+)\s*$',line)
    if m: sec=m.group(1); continue
    m=re.match(r'^ (\.[\w.$-]+)?\s+0x([0-9a-f]{8,16})\s+0x([0-9a-f]+)\s+(\S+)',line)
    if not m: continue
    if m.group(1): sec=m.group(1)
    adr=int(m.group(2),16); sz=int(m.group(3),16); obj=m.group(4)
    if adr==0 or sz==0 or sec is None: continue
    a=re.search(r'([^/]+\.a)\(',obj); dueño=a.group(1) if a else obj.split('/')[-1]
    if '/sketch/' in obj or 'sketch' in obj: dueño='SKETCH:'+obj.split('/')[-1]
    elif '/libraries/' in obj: dueño='LIB:'+obj.split('/libraries/')[1].split('/')[0]
    elif '/core/' in obj or 'core.a' in obj: dueño='CORE:'+dueño
    s=sec
    if s.startswith(('.bss','.sbss','.dram0.bss','.noinit')) or ('.bss' in s): ram[dueño]+=sz
    elif s.startswith(('.data','.sdata','.dram0.data')) or ('.data' in s and 'rodata' not in s): ram[dueño]+=sz; flash[dueño]+=sz
    else: flash[dueño]+=sz
print('== FLASH por dueño (KB) =='); 
for k,v in flash.most_common(45): print(f'{v/1024:8.1f} {k}')
print('== RAM fija por dueño (KB) ==')
for k,v in ram.most_common(30): print(f'{v/1024:8.1f} {k}')
rows=[]
for l in open(nm):
    p=l.split(None,3)
    if len(p)==4: rows.append((int(p[1],16),p[2],p[3].strip()))
print('== simbolos RAM (b/B/d/D) mayores ==')
for s,t,n in sorted([r for r in rows if r[1] in 'bBdDsSgG'],reverse=True)[:45]: print(f'{s:8d} {t} {n[:110]}')
print('== simbolos FLASH (t/T/r/R) mayores ==')
for s,t,n in sorted([r for r in rows if r[1] in 'tTrRwW'],reverse=True)[:90]: print(f'{s:8d} {t} {n[:110]}')
