exec(open('an.py').read().split("print(name)")[0].split("for name,d")[0])
import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt, numpy as np, pandas as pd
from reportlab.platypus import *; from reportlab.lib import colors; from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.pagesizes import A4; from reportlab.pdfbase import pdfmetrics; from reportlab.pdfbase.ttfonts import TTFont
import subprocess
def font(n,q): pdfmetrics.registerFont(TTFont(n,subprocess.check_output(['fc-match','-f','%{file}',q]).decode()))
font('R','Carlito');font('B','Carlito:bold');font('I','Carlito:italic');font('M','DejaVu Sans Mono')
pdfmetrics.registerFontFamily('R',normal='R',bold='B',italic='I',boldItalic='B')
PINK=colors.HexColor('#C2185B');LIGHT=colors.HexColor('#FCE4EC')
C=['#C2185B','#F06292','#6A1B4D','#455A64','#F4A000']
def plot(d,algos,col,ylab,file,log=True):
    plt.figure(figsize=(7,3.3))
    for i,(a,l) in enumerate(algos):
        s=d[(d.algo==a)&(d.status=='ok')] if 'status' in d else d[d.algo==a]
        m=s.groupby('n')[col].mean(); plt.plot(m.index,m.values,marker='os^dv'[i],color=C[i],label=l)
    if log: plt.yscale('log')
    if d.n.max()>100: plt.xscale('log')
    else: plt.xticks([10,20,30,50])
    plt.xlabel("Nombre d'objets n");plt.ylabel(ylab);plt.grid(alpha=.3);plt.legend();plt.tight_layout();plt.savefig(file,dpi=170);plt.close()
X=[('dfs_rec','DFS récursif'),('dfs_it','DFS itératif'),('bfs','BFS')];D=[('dp_bu','PD bottom-up'),('dp_td','PD top-down')];G=[('g1','Valeur max'),('g2','Poids min'),('g3','Ratio max')]
plot(ex,X,'ms','Temps moyen (ms)','f1.png');plot(dp,D,'ms','Temps moyen (ms)','f2.png');plot(ex,X+D,'ms','Temps moyen (ms)','f3.png')
plot(ex,X+D,'kb','Mémoire de pointe (Ko)','f4.png');plot(g,G,'ms','Temps moyen (ms)','f5.png')
pv=g.pivot_table(index=['n','id'],columns='algo',values='value')
plt.figure(figsize=(7,3.3))
for i,a in enumerate(['g1','g2']):
    m=((pv.g3-pv[a])/pv.g3*100).groupby('n').mean();plt.plot(m.index,m.values,marker='os'[i],color=C[i],label=G[i][1])
plt.xscale('log');plt.ylim(0);plt.xlabel("Nombre d'objets n");plt.ylabel('Écart moyen au ratio (%)');plt.grid(alpha=.3);plt.legend();plt.tight_layout();plt.savefig('f6.png',dpi=170);plt.close()
def S(n,**k): d=dict(fontName='R',fontSize=10.5,leading=14,spaceAfter=5,alignment=4);d.update(k);return ParagraphStyle(n,**d)
P_=S('p');H1=S('h1',fontName='B',fontSize=15,leading=19,textColor=PINK,spaceBefore=10,alignment=0,keepWithNext=1)
H2=S('h2',fontName='B',fontSize=12,leading=16,textColor=PINK,spaceBefore=6,alignment=0,keepWithNext=1)
CAP=S('c',fontName='I',fontSize=9.5,alignment=1);CODE=ParagraphStyle('m',fontName='M',fontSize=8,leading=10.5,backColor=LIGHT,borderPadding=5,spaceBefore=6,spaceAfter=10,leftIndent=5)
st=[]
def p(t): st.append(Paragraph(t,P_))
def h1(t): st.append(Paragraph('<u>%s</u>'%t,H1))
def h2(t): st.append(Paragraph('<u>%s</u>'%t,H2))
def code(t): st.append(Preformatted(t.strip('\n'),CODE))
nt=[0,0]
def table(cap,rows,w=None):
    nt[0]+=1
    cell=S('t',fontSize=9.5,leading=12,spaceAfter=0,alignment=0);hd=S('th',parent=cell) if False else S('th',fontSize=9.5,leading=12,spaceAfter=0,alignment=0,fontName='B',textColor=colors.white)
    t=Table([[Paragraph(str(c),hd if i==0 else cell) for c in r] for i,r in enumerate(rows)],colWidths=w or [481/len(rows[0])]*len(rows[0]),repeatRows=1)
    t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),PINK),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,LIGHT]),('GRID',(0,0),(-1,-1),.5,colors.HexColor('#F48FB1')),('VALIGN',(0,0),(-1,-1),'MIDDLE')]))
    st.append(KeepTogether([t,Spacer(1,3),Paragraph('Tableau %d : %s'%(nt[0],cap),CAP),Spacer(1,4)]))
def fig(f,cap):
    nt[1]+=1; st.append(KeepTogether([Image(f,width=440,height=440*3.3/7),Paragraph('Figure %d : %s'%(nt[1],cap),CAP)]))
def num(v,d=3): return ('%.*f'%(d,v)).replace('.',',')
def cellx(d,n,a,col='ms',dg=3):
    s=d[(d.n==n)&(d.algo==a)];ok=s[s.status=='ok'];fail=len(s)-len(ok)
    if not len(ok): return 'aucune (0/%d)'%len(s)
    return num(ok[col].mean(),dg)+(' (%d/%d)'%(len(ok),len(s)) if fail else '')

st+= [Spacer(1,90),Paragraph('USTHB Bab Ezzouar, 2026 / 2027<br/>Faculté d’informatique, SOFT.ENG-ING3<br/>Algorithmique avancée et complexité',S('a',alignment=1,fontSize=13,leading=20)),Spacer(1,50),
 Paragraph('<u>Projet : le problème du sac à dos</u>',S('ti',fontName='B',fontSize=26,leading=32,alignment=1,textColor=PINK)),
 Paragraph('Implémentation et analyse expérimentale des performances',S('s',alignment=1,fontSize=13)),Spacer(1,80)]
table('composition du groupe',[['Membre','Nom','Matricule','Partie'],['1','Ghaibouche Sarra','242432215218','Recherche exhaustive'],['2','Djeghlal Meriem','242431404720','Programmation dynamique'],['3','Ouldhamouda Rania','242431433105','Glouton et utilitaires'],['4','Abbas Nesrine','242431447819','Expérimentations et intégration']],[55,140,100,186])
st.append(PageBreak())
h1('1. Introduction')
p('Le problème du sac à dos est un problème classique d’optimisation combinatoire. On dispose d’objets ayant chacun une valeur et un poids, et l’on veut choisir ceux qui donnent la plus grande valeur totale sans dépasser la capacité du sac. On le retrouve dans le chargement de marchandises, la découpe de matériaux ou le choix de projets avec un budget limité.')
p('Nous étudions deux variantes. Dans le sac à dos 0/1, un objet est pris entièrement ou pas du tout : nous le résolvons par recherche exhaustive (DFS récursif, DFS itératif, BFS) et par programmation dynamique (top-down et bottom-up). Dans le sac à dos fractionnaire, on peut prendre une partie d’un objet : nous comparons trois stratégies gloutonnes. Le but est d’implémenter ces algorithmes en C++, de les mesurer sur les données fournies et de confronter les résultats à la théorie.')
h1('2. Définition des problèmes')
p('<b>Sac à dos 0/1.</b> On a n objets, l’objet i ayant une valeur v<sub>i</sub> et un poids w<sub>i</sub> entiers, et une capacité W. On cherche x<sub>i</sub> dans {0, 1} qui maximise Σ v<sub>i</sub>x<sub>i</sub> avec Σ w<sub>i</sub>x<sub>i</sub> ≤ W. La réponse est la valeur optimale et les indices des objets choisis.')
p('<b>Sac à dos fractionnaire.</b> Même problème avec x<sub>i</sub> dans [0, 1]. La réponse contient la valeur, les objets choisis et la fraction prise de chacun. Le ratio d’un objet est r<sub>i</sub> = v<sub>i</sub> / w<sub>i</sub>.')
h1('3. Algorithmes et complexité')
h2('3.1 Recherche exhaustive')
p('On parcourt l’arbre de décision binaire : au niveau i, on inclut ou on exclut l’objet i. La branche « inclure » n’est suivie que si le poids reste inférieur à W. L’arbre a au plus 2<super>n</super> feuilles.')
p('<b>DFS récursif.</b> Une seule liste d’objets est modifiée par ajout puis retrait.')
code('''
explorer(i, poids, valeur):
  si i = n:
    si valeur > meilleure: meilleure <- valeur ; objets <- copie(courant)
    retourner
  si poids + w[i] <= W:
    ajouter i à courant
    explorer(i+1, poids + w[i], valeur + v[i])
    retirer i de courant
  explorer(i+1, poids, valeur)''')
p('<b>DFS itératif.</b> La récursion est remplacée par une pile ; chaque état garde sa propre liste d’objets. « Exclure » est empilé en premier pour que « inclure » soit traité en premier.')
code('''
empiler (0, 0, 0, [])
tant que la pile n'est pas vide:
  (i, poids, valeur, choisis) <- dépiler()
  si i = n: mettre à jour la meilleure solution ; continuer
  empiler (i+1, poids, valeur, choisis)
  si poids + w[i] <= W:
    empiler (i+1, poids + w[i], valeur + v[i], choisis + [i])''')
p('<b>BFS.</b> Le même traitement avec une file : l’arbre est exploré niveau par niveau.')
code('''
enfiler (0, 0, 0, [])
tant que la file n'est pas vide:
  (i, poids, valeur, choisis) <- défiler()
  si i = n: mettre à jour la meilleure solution ; continuer
  si poids + w[i] <= W:
    enfiler (i+1, poids + w[i], valeur + v[i], choisis + [i])
  enfiler (i+1, poids, valeur, choisis)''')
table('comparaison théorique des approches exhaustives',[['Critère','DFS récursif','DFS itératif','BFS'],['Structure','pile d’appels','pile','file'],['Temps (pire cas)','O(n·2<super>n</super>)','O(n·2<super>n</super>)','O(n·2<super>n</super>)'],['Mémoire (pire cas)','O(n)','O(n²)','O(n·2<super>n</super>)']])
h2('3.2 Programmation dynamique')
p('Un même couple (objet, capacité) est atteint par de nombreux chemins de l’arbre. La programmation dynamique le calcule une seule fois.')
p('<b>Top-down.</b> F(i, c) est le profit maximal avec les objets i à n−1 et la capacité restante c. Si w<sub>i</sub> > c, F(i, c) = F(i+1, c), sinon F(i, c) = max(F(i+1, c), v<sub>i</sub> + F(i+1, c−w<sub>i</sub>)). Cas de base : F(n, c) = F(i, 0) = 0.')
code('''
F(i, c):
  si i = n ou c = 0: retourner 0
  si memo[i][c] != -1: retourner memo[i][c]
  memo[i][c] <- F(i+1, c)
  si w[i] <= c:
    memo[i][c] <- max(memo[i][c], v[i] + F(i+1, c - w[i]))
  retourner memo[i][c]
Reconstruction: c <- W ; pour i de 0 à n-1:
  si F(i, c) != F(i+1, c): prendre i ; c <- c - w[i]''')
p('<b>Bottom-up.</b> DP(i, c) est le profit maximal avec les i premiers objets et la capacité c, avec DP(0, c) = 0. La table est remplie ligne par ligne.')
code('''
pour i de 1 à n, pour c de 0 à W:
  DP[i][c] <- DP[i-1][c]
  si w[i-1] <= c:
    DP[i][c] <- max(DP[i][c], v[i-1] + DP[i-1][c - w[i-1]])
Reconstruction: c <- W ; pour i de n à 1:
  si DP[i][c] != DP[i-1][c]: prendre i-1 ; c <- c - w[i-1]''')
p('Les deux versions sont en O(nW) en temps et en mémoire. Cette complexité est pseudo-polynomiale : elle dépend de la valeur de W et non du nombre de bits nécessaires pour l’écrire.')
h2('3.3 Stratégies gloutonnes')
p('On trie les indices des objets selon un critère, on les prend tant qu’ils rentrent, puis on prend une fraction du premier qui ne rentre plus. Critères : (1) valeur décroissante, (2) poids croissant, (3) ratio décroissant. Temps O(n log n), mémoire O(n).')
code('''
trier les indices selon la stratégie
reste <- W ; valeur <- 0
pour i dans l'ordre:
  si reste <= 0: arrêter
  f[i] <- min(1, reste / w[i])
  valeur <- valeur + f[i] * v[i] ; reste <- reste - f[i] * w[i]''')
p('<b>Optimalité du ratio (argument d’échange).</b> Supposons qu’une solution place un poids δ sur un objet j alors qu’un objet i de meilleur ratio n’est pas entièrement pris. En déplaçant ce poids de j vers i (δ assez petit), le poids total ne change pas et la valeur varie de δ(r<sub>i</sub> − r<sub>j</sub>) ≥ 0. En répétant l’échange on obtient la solution gloutonne par ratio, qui est donc optimale.')
p('<b>Contre-exemples (W = 10).</b> Pour A(10, 10), B(6, 1), C(6, 1), donnés sous la forme (valeur, poids), la stratégie 1 obtient 10 et le ratio 20. Pour A(1, 1), B(100, 10), la stratégie 2 obtient 91 et le ratio 100. En 0/1, le ratio n’est plus optimal : avec W = 50 et (60, 10), (100, 20), (120, 30), il obtient 160 au lieu de 220.')
h1('4. Protocole expérimental')
p('<b>Données.</b> Le jeu fourni contient 15 tailles, de n = 10 à n = 10 000, avec 1000 instances par taille réparties en 10 familles (uncorrelated, weakly_correlated, strongly_correlated, subset_sum, inverse_strongly_correlated, almost_equal_weights, multiple_optima, greedy_trap, small_capacity, large_capacity).')
table('instances utilisées pour chaque groupe d’algorithmes',[['Algorithmes','Tailles','Instances par taille','Répétitions'],['Exhaustif et comparaison avec la PD','10, 20, 30, 50','10 (une par famille)','jusqu’à 3'],['Programmation dynamique','15 tailles','30 (trois par famille)','jusqu’à 3'],['Gloutons','15 tailles','1000 (toutes)','5']],[190,95,120,76])
p('<b>Environnement.</b> Processeur Intel Xeon 2,30 GHz, 4 Go de RAM, Ubuntu 24.04, g++ 13.3 avec les options -std=c++14 -O2. Toutes les mesures ont été faites sur cette machine.')
p('<b>Mesures.</b> Le temps est pris avec std::chrono::steady_clock et moyenné ; une exécution de plus d’une seconde n’est pas répétée. La mémoire est le pic des allocations dynamiques, compté en redéfinissant operator new et operator delete (la pile d’appels n’y figure pas). Pour l’exhaustif et la PD, chaque mesure s’exécute dans un processus séparé.')
p('<b>Limites et correction.</b> Une exécution est arrêtée après 60 s (timeout) ou au-delà de 1,5 Go (mémoire dépassée). Aucun temps n’est estimé pour ces cas. Chaque solution est vérifiée (somme des valeurs et capacité), puis comparée aux autres algorithmes, la PD bottom-up servant de référence.')
h1('5. Résultats expérimentaux')
h2('5.1 Recherche exhaustive')
table('temps moyen en ms des instances résolues (résolues / testées)',[['n','DFS récursif','DFS itératif','BFS']]+[[n]+[cellx(ex,n,a) for a,_ in X] for n in (10,20,30,50)])
fig('f1.png','temps des algorithmes exhaustifs (instances résolues)')
p('Entre n = 10 et n = 20 puis 30, le temps du DFS récursif est multiplié à chaque fois par plusieurs centaines, proche du facteur 2<super>10</super> = 1024 attendu. Le DFS itératif est environ dix fois plus lent à n = 20 et n = 30. À n = 30, le BFS dépasse la mémoire sur 8 instances sur 10 ; il ne résout que greedy_trap et small_capacity, où peu de branches sont valides. C’est pourquoi ses moyennes à n = 30 et 50 sont très basses : elles ne portent que sur les cas faciles et ne se comparent pas aux autres.')
p('À n = 50, les deux DFS ne terminent que sur greedy_trap et small_capacity, et le BFS seulement sur greedy_trap. Les huit autres instances atteignent la limite de temps ou de mémoire.')
h2('5.2 Programmation dynamique')
rows=[['n','Résolues / 30','Bottom-up (ms)','Top-down (ms)','Mémoire (Mo)']]
for n in sorted(dp.n.unique()):
    s=dp[(dp.n==n)&(dp.status=='ok')];m=s.groupby('algo')[['ms','kb']].mean()
    rows.append([n,len(s)//2,num(m.ms.dp_bu),num(m.ms.dp_td),num(m.kb.dp_bu/1024,1)])
table('programmation dynamique, moyennes sur les instances résolues',rows)
fig('f2.png','PD top-down et bottom-up')
p('Jusqu’à n = 400, toutes les instances sont résolues et le temps croît avec le produit nW. À partir de n = 650, certaines tables dépassent 1,5 Go : les moyennes ne portent alors que sur les petites capacités, ce qui explique leur baisse. Le bottom-up est le plus rapide en moyenne à partir de n = 20, avec un rapport qui atteint environ 4,5 à n = 2500. À n = 10, le top-down est légèrement devant.')
h2('5.3 Exhaustif contre programmation dynamique')
table('temps moyen en ms sur les mêmes instances, résolues par les deux DFS et la PD',[['n','Instances','DFS récursif','DFS itératif','PD bottom-up','PD top-down']]+[[n,len(ids)]+[num(ex[ex.id.isin(ids)&(ex.algo==a)].ms.mean()) for a in ('dfs_rec','dfs_it','dp_bu','dp_td')] for n in (10,20,30,50) for ids in [ex[(ex.n==n)&(ex.algo=='dfs_it')&(ex.status=='ok')].id]])
fig('f3.png','exhaustif et programmation dynamique');fig('f4.png','mémoire de pointe')
p('À n = 10, les DFS sont plus rapides que la PD, car explorer un millier de feuilles coûte moins que remplir une table de plusieurs milliers de cases. La situation s’inverse dès n = 20. À n = 30, le DFS récursif demande plusieurs secondes sur les instances difficiles alors que la PD reste à quelques millisecondes. En contrepartie, la PD utilise plusieurs Mo quand les DFS se contentent de quelques Ko.')
h2('5.4 Sac à dos fractionnaire')
rows=[['n','Valeur max : valeur / ms','Poids min : valeur / ms','Ratio : valeur / ms']]
for n in sorted(g.n.unique()):
    m=g[g.n==n].groupby('algo')[['value','ms']].mean()
    rows.append([n]+['%s / %s'%(format(round(m.value[a]),',').replace(',',' '),num(m.ms[a],4)) for a,_ in G])
table('valeur moyenne et temps moyen sur les 1000 instances de chaque taille',rows,[50,144,144,143])
fig('f5.png','temps des trois stratégies');fig('f6.png','perte de valeur par rapport au ratio')
p('Sur les 15 000 instances, aucune stratégie n’a dépassé le ratio. En moyenne, la stratégie par valeur perd 7,8 % et la stratégie par poids 8,6 %. Les valeurs égalent celle du ratio dans 6523 cas pour la première et 4551 pour la seconde. La solution complète (mêmes fractions) n’est identique que dans 33 % et 20 % des cas.')
h1('6. Analyse et discussion')
def q(a,b): p('<b>%s</b> %s'%(a,b))
h2('6.1 Recherche exhaustive')
q('Les trois algorithmes donnent-ils la même valeur ?','Oui. Sur toutes les instances qu’ils terminent, les valeurs sont identiques entre eux et avec la PD, car ils examinent toutes les combinaisons valides.')
q('Les deux DFS ont-ils la même complexité ?','Oui en temps. L’écart mesuré, d’un facteur d’environ dix, vient des allocations et des copies de listes du DFS itératif, alors que la version récursive réutilise la même liste.')
q('DFS et BFS en mémoire ?','Le DFS ne garde qu’une branche, donc quelques Ko. Le BFS garde un niveau entier, dont la taille peut doubler à chaque objet : environ 52 Mo en moyenne à n = 20, puis dépassement de la limite à n = 30.')
q('Effet du nombre d’objets ?','La croissance est exponentielle : dans le pire cas, chaque objet ajouté double l’arbre.')
q('Quand l’exhaustif devient-il impraticable ?','Pour le BFS, dès n = 30 sur la plupart des familles. Pour le DFS itératif, n = 30 demande déjà de 13 à 55 s sur les instances difficiles. À n = 50, les deux DFS échouent sur 8 instances sur 10.')
h2('6.2 Programmation dynamique')
q('Les deux versions donnent-elles la même valeur ?','Oui, sur toutes les instances résolues : elles appliquent la même récurrence.')
q('Avantages et limites ?','La mémoïsation suit directement la récurrence et ne calcule que les états atteints, mais elle paie les appels récursifs et utilise une profondeur de pile n. La tabulation n’a pas de récursion et parcourt la mémoire de façon régulière, mais elle calcule toutes les cases.')
q('Une version est-elle toujours plus rapide ?','Non. Le bottom-up gagne en moyenne dès n = 20, mais le top-down est devant à n = 10 et sur certaines instances, par exemple multiple_optima à n = 30 et 50, probablement parce que peu d’états y sont atteints.')
q('Effet de la capacité ?','La taille de la table est (n+1)(W+1), donc le temps de remplissage et la mémoire augmentent avec W. C’est la mémoire qui nous a arrêtés, jamais le temps.')
q('Pourquoi la PD va-t-elle plus loin ?','Elle remplace un nombre exponentiel de chemins par au plus environ nW états calculés une seule fois.')
q('Reste-t-elle efficace si W est très grand ?','Non. À n = 10 000, seules 3 des 30 instances testées tiennent dans 1,5 Go.')
h2('6.3 Exhaustif contre programmation dynamique')
table('bilan',[['Critère','Exhaustif','Programmation dynamique'],['Temps','O(n·2<super>n</super>)','O(nW)'],['Mémoire','de O(n) (DFS) à O(n·2<super>n</super>) (BFS)','O(nW)'],['Plus grande taille testée avec toutes les instances résolues','DFS : n = 30 ; BFS : n = 20','n = 400'],['Solution','optimale','optimale']],[140,171,170])
p('Les mesures suivent la théorie : croissance exponentielle pour l’exhaustif, croissance liée à nW pour la PD. Les constantes, elles, ne se voient qu’à l’expérience, comme l’écart entre les deux DFS.')
h2('6.4 Sac à dos fractionnaire')
q('Les trois stratégies donnent-elles la même solution ?','Non, seulement dans une partie des cas.')
q('Laquelle donne la plus grande valeur ?','La stratégie par ratio.')
q('Valeur maximale d’abord, est-ce optimal ?','Non : un objet de grande valeur peut occuper trop de place (premier contre-exemple).')
q('Poids minimal d’abord, est-ce optimal ?','Non : des objets légers mais peu rentables gaspillent la capacité (second contre-exemple).')
q('Pourquoi le ratio est-il optimal ?','Par l’argument d’échange de la section 3.3.')
q('Même complexité théorique ?','Oui, O(n log n), dominée par le tri.')
q('Différence de temps ?','Oui à grande taille : la stratégie par ratio met environ deux fois plus de temps (0,95 ms contre 0,48 ms à n = 10 000), car chaque comparaison calcule deux divisions. L’ordre de grandeur reste le même.')
h1('7. Conclusion')
p('La recherche exhaustive est exacte mais ne convient qu’aux petites tailles, et le BFS est le premier limité, par la mémoire. La programmation dynamique résout des instances bien plus grandes, tant que la capacité permet de stocker la table. Pour le problème fractionnaire, le glouton par ratio est à la fois optimal et très rapide.')
p('Nos mesures ont des limites : elles dépendent de la machine, et l’exhaustif et la PD ont été testés sur un échantillon d’instances. Ce projet nous a montré que la structure de données choisie change beaucoup la mémoire et le temps réel, même lorsque la complexité théorique est proche.')
h1('8. Contributions des membres')
table('répartition du travail',[['Membre','Contribution'],['Ghaibouche Sarra','DFS récursif, DFS itératif, BFS, pseudo-code et analyse de l’exhaustif'],['Djeghlal Meriem','PD top-down et bottom-up avec reconstruction, récurrence et analyse'],['Ouldhamouda Rania','Stratégies gloutonnes, parseur, interface commune, vérificateur, preuve d’optimalité'],['Abbas Nesrine','Exécuteur de benchmarks, résultats CSV, graphiques, introduction, protocole, conclusion, assemblage']],[130,351])
def pn(c,d):
    if d.page>1: c.setFont('R',9);c.drawCentredString(A4[0]/2,28,str(d.page))
SimpleDocTemplate('/mnt/user-data/outputs/Rapport_Knapsack.pdf',pagesize=A4,leftMargin=57,rightMargin=57,topMargin=55,bottomMargin=50,title='Projet Knapsack').build(st,onFirstPage=pn,onLaterPages=pn)
ex.to_csv('res_ex.csv',index=False);pd.concat([ex,dp,g]).to_csv('results.csv',index=False)
