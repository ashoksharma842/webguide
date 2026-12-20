import json, subprocess, pathlib, hashlib, concurrent.futures
base=pathlib.Path(__file__).resolve().parent
data=base/'data'
p=json.load(open(data/'package_esp32_index.json'))['packages'][0]
v=next(v for v in p['platforms'] if v['version']=='3.3.7')
jobs=[(v,data/'packages/esp32/hardware/esp32/3.3.7')]
for d in v['toolsDependencies']:
 if d['name'] not in ('esp-x32','esp32-libs','esptool_py'):continue
 t=next(t for t in p['tools'] if t['name']==d['name'] and t['version']==d['version'])
 s=next(s for s in t['systems'] if s['host']=='x86_64-pc-linux-gnu')
 jobs.append((s,data/'packages/esp32/tools'/d['name']/d['version']))
p=next(p for p in json.load(open(data/'package_index.json'))['packages'] if p['name']=='builtin')
for name in ('serial-discovery','mdns-discovery','ctags','serial-monitor','dfu-discovery'):
 t=next(t for t in p['tools'] if t['name']==name)
 s=next(s for s in t['systems'] if s['host']=='x86_64-pc-linux-gnu')
 jobs.append((s,data/'packages/builtin/tools'/name/t['version']))
def run(job):
 s,dest=job
 if dest.exists():return
 f=base/'downloads'/s['archiveFileName']
 subprocess.run(['curl','-fLsS','--retry','2','--max-time','180',s['url'],'-o',str(f)],check=True)
 with f.open('rb') as h: assert hashlib.file_digest(h,'sha256').hexdigest()==s['checksum'].split(':')[1].lower()
 tmp=dest.parent/(dest.name+'.unpack')
 tmp.mkdir(parents=True,exist_ok=True)
 names=['unzip','-oq',str(f),'-d',str(tmp)] if f.suffix=='.zip' else ['tar','-xf',str(f),'-C',str(tmp)]
 subprocess.run(names,check=True)
 entries=list(tmp.iterdir())
 if len(entries)==1 and entries[0].is_dir():
  entries[0].rename(dest); tmp.rmdir()
 else: tmp.rename(dest)
 print(dest,flush=True)
with concurrent.futures.ThreadPoolExecutor(9) as e:list(e.map(run,jobs))
