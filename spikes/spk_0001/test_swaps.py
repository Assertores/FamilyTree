"""Swaps neighbours in random plumbing sections with two to five Families, and counts how the length of the family lines and the crossings change."""
# One plumbing section, rows of families (one family per card), every card in exactly one family.
# Upper cards at columns 0..n-1; lower cards at 0..m-1 plus a shift, so no two lines share a column.
import itertools,sys
def span(f,U,L,s):
    xs=[i for i,v in enumerate(U) if v==f]+[i+s for i,v in enumerate(L) if v==f]
    return min(xs),max(xs)
def cross(U,L,s,order,sp):
    c=0
    r={f:k for k,f in enumerate(order)} # 0 = top row
    for i,v in enumerate(U):
        for f in r:
            if f!=v and r[f]<r[v] and sp[f][0]<i<sp[f][1]: c+=1
    for i,v in enumerate(L):
        for f in r:
            if f!=v and r[f]>r[v] and sp[f][0]<i+s<sp[f][1]: c+=1
    return c
def ev(U,L,s):
    F=sorted(set(U))
    sp={f:span(f,U,L,s) for f in F}
    return {f:sp[f][1]-sp[f][0] for f in F}, min(cross(U,L,s,o,sp) for o in itertools.permutations(F))
def run(k,nmax,mmax):
    tot=neither=neither_less=eq=eq_less=0; ex1=ex2=ex3=None; short=short_more=0
    for n in range(k,nmax+1):
        for m in range(k,mmax+1):
            for U in itertools.product(range(k),repeat=n):
                if len(set(U))<k: continue
                for L in itertools.product(range(k),repeat=m):
                    if len(set(L))<k: continue
                    for s in (-1.25,-.25,.25,1.25,.5,-.5):
                        a,ca=ev(U,L,s)
                        for i in range(n-1):
                            x,y=U[i],U[i+1]
                            if x==y: continue
                            V=list(U);V[i],V[i+1]=y,x
                            b,cb=ev(tuple(V),L,s); tot+=1
                            if b[x]>=a[x]-1e-9 and b[y]>=a[y]-1e-9:
                                neither+=1
                                if cb<ca:
                                    neither_less+=1; ex1=ex1 or (U,L,s,i,a,b,ca,cb)
                            d=sum(b.values())-sum(a.values())
                            if abs(d)<1e-9:
                                eq+=1
                                if cb<ca:
                                    eq_less+=1; ex2=ex2 or (U,L,s,i,a,b,ca,cb)
                            if d<-1e-9:
                                short+=1
                                if cb>ca: short_more+=1; ex3=ex3 or (U,L,s,i,a,b,ca,cb)
    print(f"families={k} swaps={tot}\n neither line shorter: {neither}, crossings fewer in {neither_less} {ex1}\n total equal: {eq}, crossings fewer in {eq_less} {ex2}\n total shorter: {short}, crossings MORE in {short_more} {ex3}")
import random,importlib.util
random.seed(1)
from collections import Counter
C=Counter(); ex={}
# k families, sizes 2..4 ; lower row random distinct offsets on quarter grid never on integers
for k,N in ((2,20000),(3,40000),(4,30000),(5,6000)):
    c=Counter()
    for _ in range(N):
        n=random.randint(k,k+3);m=random.randint(k,k+3)
        U=list(range(k))+[random.randrange(k) for _ in range(n-k)];random.shuffle(U)
        L=list(range(k))+[random.randrange(k) for _ in range(m-k)];random.shuffle(L)
        s=random.choice((-2.25,-1.25,-.25,.25,.5,1.25,2.25))
        a,ca=ev(tuple(U),tuple(L),s)
        for i in range(n-1):
            x,y=U[i],U[i+1]
            if x==y: continue
            V=U[:];V[i],V[i+1]=y,x
            b,cb=ev(tuple(V),tuple(L),s)
            d=sum(b.values())-sum(a.values()); q=sum(v*v for v in b.values())-sum(v*v for v in a.values())
            res='fewer' if cb<ca else 'more' if cb>ca else 'same'
            nei=b[x]>=a[x]-1e-9 and b[y]>=a[y]-1e-9
            # does a third line end strictly between the two cards?
            third=any(any(i<e<i+1 for e in span(f,U,L,s)) for f in range(k) if f not in(x,y))
            if nei: c['neither',('third line ends between' if third else 'no line ends between'),res]+=1
            c['total',('shorter' if d<-1e-9 else 'longer' if d>1e-9 else 'equal'),res]+=1
            c['squares',('shorter' if q<-1e-9 else 'longer' if q>1e-9 else 'equal'),res]+=1
            if d<-1e-9 and cb>ca and ('more',k) not in ex: ex['more',k]=(U,L,s,i,a,b,ca,cb)
    print('families',k)
    for key in sorted(c): print('  ',*key,c[key])
print(ex)
