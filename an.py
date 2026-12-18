import pandas as pd,glob
e=pd.concat([pd.read_csv(f,header=None) for f in glob.glob('res/[ed]_*.csv')]);e.columns=['algo','n','family','id','ms','kb','value','status']
g=pd.concat([pd.read_csv(f,header=None) for f in glob.glob('res/g_*.csv')]);g.columns=['algo','n','family','id','ms','kb','value','same']
ex=pd.concat([pd.read_csv(f,header=None,names=e.columns) for f in glob.glob('res/e_*.csv')])
dp=pd.concat([pd.read_csv(f,header=None,names=e.columns) for f in glob.glob('res/d_*.csv')])
for name,d in (('EX',ex),('DP',dp)):
    print(name);print(d.groupby(['n','algo']).apply(lambda x:(len(x),(x.status=='ok').sum(),(x.status=='timeout').sum(),(x.status=='memout').sum(),round(x[x.status=='ok'].ms.mean(),3),round(x[x.status=='ok'].kb.mean(),1))).to_string())
# correction
a=pd.concat([ex,dp]);a=a[a.status=='ok'];print('mismatch',(a.groupby('id').value.nunique()>1).sum(),(e.status=='invalid').sum())
# common instances
ok=ex.groupby('id').filter(lambda x:len(x)==5 and (x.status=='ok').all());print('common',ok.groupby(['n','algo']).ms.mean(),ok.groupby('n').id.nunique())
p=g.pivot_table(index=['n','id'],columns='algo',values='value')
print(g.groupby(['n','algo'])[['ms','value','kb']].mean().to_string())
for s in ['g1','g2']:
    gap=(p.g3-p[s])/p.g3*100;print(s,gap.mean(),(p[s]>p.g3+1e-6).sum(),((p.g3-p[s]).abs()<1e-6).sum())
print('same',g.groupby('algo').same.mean(),len(p))
