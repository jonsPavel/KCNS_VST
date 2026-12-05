from pathlib import Path
import hashlib,zipfile
here = Path(__file__).resolve().parent
current = ['Chaos','Stars','Landing']
old = ['Chaos','Prism','Landing']
def rel(n): return f'{n}.vst3/Contents/x86_64-win/{n}.vst3'
def sha(data):return hashlib.sha256(data).hexdigest()
def render(root):
    known={}
    for n in old:
        with zipfile.ZipFile(here.parent/'Backups'/'BeforeStars'/(n+'.zip')) as z:
            known[n]=[sha(z.read('Dist/'+rel(n)))]
            if n=='Chaos': known[n].append(sha(z.read('Tests/Initial/'+rel(n))))
    for n,d in {'Chaos': '9008ee6b3a2f732e7e262599f38b39fbdb521f82144d37544c0ef3dbc90040a9', 'Stars': '07b92f4dfffe03d7249c45e45b137eb6cb1fa0cb209e512a67436b17a0003284', 'Landing': 'b929abec22417b73e24576ba2bbf31153fc3c65983a0bf0ea099a37e864f4824'}.items(): known.setdefault(n,[]).append(d)
    wanted={n:sha((root/rel(n)).read_bytes()) for n in current}
    for n,d in wanted.items(): known.setdefault(n,[]).append(d)
    def psdict(items): return '@{'+'; '.join(k+"='"+','.join(v)+"'" for k,v in items.items())+'}'
    s=(here/'dev'/'installer.in').read_text('utf8')
    s=s.replace('__KNOWN__',psdict(known)).replace('__NEW__',psdict({k:[v] for k,v in wanted.items()}))
    for n,d in wanted.items(): assert d in s
    return s
if __name__=='__main__':
    (here/'KillingCNS.ps1').write_text(render(here),encoding='utf-8-sig')
    print('Verified package inputs. Installer generated.')
