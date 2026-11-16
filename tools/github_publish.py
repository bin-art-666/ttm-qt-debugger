"""Use existing GCM login; never print or persist credentials."""
import argparse,json,os,subprocess
from urllib.request import Request,urlopen
from urllib.error import HTTPError
parser=argparse.ArgumentParser();parser.add_argument('--create',action='store_true');parser.add_argument('--verify',action='store_true');args=parser.parse_args()
env=os.environ.copy();env.update(GIT_TERMINAL_PROMPT='0',GCM_INTERACTIVE='never')
r=subprocess.run(['git','credential','fill'],input='protocol=https\nhost=github.com\n\n',text=True,capture_output=True,env=env,timeout=30)
c=dict(x.split('=',1) for x in r.stdout.splitlines() if '=' in x)
if not c.get('password'):raise SystemExit('No credential')
def api(path,data=None):
 req=Request('https://api.github.com'+path,data=json.dumps(data).encode() if data is not None else None,headers={'Authorization':'Bearer '+c['password'],'Accept':'application/vnd.github+json','Content-Type':'application/json'})
 with urlopen(req,timeout=30) as response:return json.load(response)
u=api('/user')
if u['login']!='bin-art-666':raise SystemExit('Unexpected account')
name='ttm-qt-debugger';path='/repos/'+u['login']+'/'+name
if args.create:
 try:api(path)
 except HTTPError as e:
  if e.code!=404:raise
 else:raise SystemExit('Already exists; refusing to reuse')
 repo=api('/user/repos',{'name':name,'description':'Qt C++ serial TCP UDP debugger for Windows and i.MX6ULL with hardware control and course report','private':True,'auto_init':False,'has_wiki':False,'has_projects':False})
else:repo=api(path)
if not repo['private']:raise SystemExit('Repository is not private')
print(json.dumps({'url':repo['html_url'],'private':repo['private'],'identity':u['login'],'email':str(u['id'])+'+'+u['login']+'@users.noreply.github.com'}))
if args.verify:
 branch=api(path+'/branches/main');print('Remote main:',branch['commit']['sha'])
 tree=api(path+'/git/trees/'+branch['commit']['sha']+'?recursive=1')
 files=[x for x in tree['tree'] if x['type']=='blob']
 print('Remote files:',len(files));print('Report present:',any(x['path'].endswith('.docx') for x in files));print('Archive present:',any(x['path'].endswith('.zip') for x in files))
