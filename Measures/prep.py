import zipfile
for n in ['Chaos','Prism']:
 z=zipfile.ZipFile('../Backups/BeforeStars/'+n+'.zip')
 for fname in z.namelist():
  if fname.startswith('Source/') and fname.endswith(('.h','.inc')):z.extract(fname,n)

