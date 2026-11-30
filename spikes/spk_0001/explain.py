"""Draws the pictures explain_*.png in pictures/ that explain the family lines and the swapping; needs rsvg-convert."""
import os
import pathlib
os.chdir(pathlib.Path(__file__).parent)
import subprocess
COL=['#1f6fb5','#d9660a','#2e8540','#8a4fb0']
W,H=84,40; CX=100   # card, column pitch
class S:
    def __init__(s,w,h): s.w,s.h,s.o=w,h,[]
    def t(s,x,y,txt,size=16,anchor='middle',col='#222',weight='normal'):
        s.o.append(f'<text x="{x}" y="{y}" font-family="DejaVu Sans" font-size="{size}" text-anchor="{anchor}" fill="{col}" font-weight="{weight}">{txt}</text>')
    def l(s,x1,y1,x2,y2,c,w=4,dash=''): s.o.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{c}" stroke-width="{w}" stroke-dasharray="{dash}" stroke-linecap="round"/>')
    def card(s,x,y,txt,c,hl=False,w=W):
        s.o.append(f'<rect x="{x-w/2}" y="{y}" width="{w}" height="{H}" rx="7" fill="{"#fff3b0" if hl else "#fff"}" stroke="{c}" stroke-width="{4 if hl else 3}"/>'); s.t(x,y+26,txt,17)
    def dot(s,x,y,c): s.o.append(f'<circle cx="{x}" cy="{y}" r="6" fill="{c}"/>')
    def ring(s,x,y): s.o.append(f'<circle cx="{x}" cy="{y}" r="14" fill="none" stroke="#d0021b" stroke-width="3"/>')
    def save(s,n):
        open(n+'.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{s.w}" height="{s.h}"><rect width="100%" height="100%" fill="#fafafa"/>'+''.join(s.o)+'</svg>')
        subprocess.run(['rsvg-convert','-z','1.4',n+'.svg','-o',n+'.png'],check=True); os.remove(n+'.svg')
def section(s,ox,oy,U,L,shift,order,names_u,names_l,hl=(),rings=True,row=46,port=0):
    """U,L: family per column; order: families from the top row down."""
    X=lambda c: ox+c*CX
    P=lambda i: X(i+shift)+port
    yt=oy+H; rows={f:yt+38+k*row for k,f in enumerate(order)}; yb=yt+38+(len(order)-1)*row+38
    sp={f:(min([i for i,v in enumerate(U) if v==f]+[i+shift for i,v in enumerate(L) if v==f]),max([i for i,v in enumerate(U) if v==f]+[i+shift for i,v in enumerate(L) if v==f])) for f in order}
    n=0; R=[]
    for f in order:
        xs=[X(i) for i,v in enumerate(U) if v==f]+[P(i) for i,v in enumerate(L) if v==f]
        s.l(min(xs),rows[f],max(xs),rows[f],COL[f])
    for i,v in enumerate(U):
        s.l(X(i),yt,X(i),rows[v],COL[v]); 
        for f in order:
            if f!=v and rows[f]<rows[v] and sp[f][0]<i<sp[f][1]: R.append((X(i),rows[f]))
    for i,v in enumerate(L):
        x=P(i); s.l(x,rows[v],x,yb,COL[v])
        for f in order:
            if f!=v and rows[f]>rows[v] and sp[f][0]<i+shift<sp[f][1]: R.append((x,rows[f]))
    for i,v in enumerate(U): s.dot(X(i),rows[v],COL[v]); s.card(X(i),oy,names_u[i],COL[v],i in hl)
    for i,v in enumerate(L): s.dot(P(i),rows[v],COL[v]); s.card(X(i+shift),yb,names_l[i],COL[v])
    if rings:
        for r in R: s.ring(*r)
    return {f:sp[f][1]-sp[f][0] for f in order},len(R),yb+H

# 1 overview
s=S(900,640)
s.t(450,30,'1. Your layout: generations and plumbing sections take turns',19,weight='bold')
xs=[140,260,400,520]
bands=[(60,'generation'),(120,'plumbing'),(250,'generation'),(310,'plumbing'),(440,'generation'),(500,'plumbing'),]
def band(y,h,txt,fill):
    s.o.append(f'<rect x="20" y="{y}" width="860" height="{h}" fill="{fill}"/>'); s.t(868,y+h/2+6,txt,15,'end','#555')
band(50,64,'generation','#e9eef5'); band(114,126,'plumbing','#ffffff'); band(240,64,'generation','#e9eef5'); band(304,126,'plumbing','#ffffff'); band(430,64,'generation','#e9eef5')
B,O,G=COL[0],COL[1],COL[2]
# blue: parents 1,2 ; children 3 (next row) and 12 (one row further, through a connection)
for x in (120,240): s.l(x,102,x,150,B)
for x in (180,420): s.l(x,150,x,252,B)
s.l(120,150,420,150,B)
for x in (120,240,180,420): s.dot(x,150,B)
# orange: C,D with child E
for x in (560,680): s.l(x,102,x,196,O)
s.l(560,196,680,196,O); s.l(620,196,620,252,O)
for x in (560,620,680): s.dot(x,196,O)
for x,t,c in ((120,'Anna',B),(240,'Bert',B),(560,'Clara',O),(680,'David',O)): s.card(x,62,t,c)
# connection in generation row 2
s.l(420,252,420,292,B,4)
s.o.append(f'<rect x="{420-42}" y="252" width="84" height="40" rx="7" fill="none" stroke="#888" stroke-width="2" stroke-dasharray="6 5"/>')
s.card(180,252,'Emma',B); s.card(300,252,'Finn',G); s.card(620,252,'Gerd',O); 
s.l(180,292,180,340,G); s.l(300,292,300,340,G); s.l(180,340,300,340,G); s.l(240,340,240,442,G)
for x in (180,240,300): s.dot(x,340,G)
s.l(420,292,420,386,B); s.l(420,386,500,386,B); s.l(500,386,500,442,B); s.dot(420,386,B); s.dot(500,386,B)
s.card(240,442,'Hans',G); s.card(500,442,'Ida',B)
s.t(40,535,'Dashed box: not a card but a connection. Ida is two rows below Anna and Bert, so their line',15,'start')
s.t(40,558,'takes a place of its own in the generation it passes, and no card can be in its way.',15,'start')
s.t(40,588,'In the lower section the blue line moves sideways in a family row of its own (my assumption).',15,'start')
s.t(40,618,'Dot: lines join. Colour: one per Family.',15,'start')
s.save('pictures/explain_1_overview')

# 2 stuck: children held in place
def two(fn,title,cases,w,h,notes,port=0):
    s=S(w,h); s.t(w/2,32,title,19,weight='bold')
    for (x,y,head,U,L,sh,order,nu,nl,hl) in cases:
        s.t(x-42,y-16,head,15,'start',weight='bold')
        d,c,yb=section(s,x,y,U,L,sh,order,nu,nl,hl,port=port)
        s.t(x-42,yb+26,'Lengths: '+' + '.join(f'{["blue","orange","green","purple"][f]} {d[f]:g}' for f in sorted(d))+f' = {sum(d.values()):g}.  Crossings: {c}',15,'start')
    for k,n in enumerate(notes): s.t(28,h-24-24*(len(notes)-1-k),n,15,'start')
    s.save(fn); 
nl=['c','a']
two('pictures/explain_2_stuck','2. Where swapping neighbours gets stuck',[
 (70,90,'Start: both children are held by other Families',(0,0,1,1),(1,0),1,(1,0),'ABCD',['cd','ab'],()),
 (560,90,'Swap B and C: no gain',(0,1,0,1),(1,0),1,(1,0),'ACBD',['cd','ab'],(1,2)),
 (70,390,'Move the couple C, D as one block',(1,1,0,0),(1,0),1,(1,0),'CDAB',['cd','ab'],(0,1)),
],960,690,['Any swap of two neighbours in the upper row leaves the total at 4. Moving the couple as a block halves it.'],port=14)
two('pictures/explain_3_claim','3. Your argument: both lines already run past',[
 (70,90,'Before: X and Y are inside both lines',(0,1,0,1,0,1),(0,1),1.5,(0,1),['','','X','Y','',''],['',''],(2,3)),
 (70,370,'After swapping X and Y',(0,1,1,0,0,1),(0,1),1.5,(0,1),['','','Y','X','',''],['',''],(2,3)),
],700,680,['Y crosses the blue line wherever it stands: no length changes, no crossing changes.'])
two('pictures/explain_4_tie','4. One line shorter, the other longer: a tie',[
 (170,90,'Before',(0,1),(1,0),-1.25,(0,1),'XY',['y','x'],(0,1)),
 (170,380,'After swapping X and Y; the family rows change places, too',(1,0),(1,0),-1.25,(1,0),'YX',['y','x'],(0,1)),
],720,690,['The total stays 2.5, but the crossing is gone. The way back is a tie, too:','it would bring the crossing back, and the length would not notice.'])
two('pictures/explain_5_third','5. A third line ends between the two cards',[
 (220,90,'Before',(0,2,0,1,2),(0,2,1,2),-1.5,(0,1,2),['X','Y','','',''],['','','',''],(0,1)),
 (220,430,'After swapping X and Y',(2,0,0,1,2),(0,2,1,2),-1.5,(0,1,2),['Y','X','','',''],['','','',''],(0,1)),
],720,790,['Blue and green run past X and Y, and no length changes. But orange starts between them:','Y crosses it in the first picture, and not in the second.'])
# 6 overlap
s=S(900,360); s.t(450,32,'6. When two lines share a column',19,weight='bold')
def ov(x0,head,dx,bad):
    s.t(x0-40,66,head,15,'start',weight='bold')
    yo,yb_=140,200   # orange row above blue row
    P=x0+120
    s.l(x0,122,x0,yb_,B); s.l(P-dx,122,P-dx,yb_,B); s.l(x0,yb_,P-dx,yb_,B); s.l(x0+36,yb_,x0+36,262,B)
    s.l(P+dx,yo,P+dx,262,O); s.l(P+dx,yo,P+140,yo,O); s.l(P+140,122,P+140,yo,O); s.l(P+230,122,P+230,yo,O); s.l(P+140,yo,P+230,yo,O)
    if bad: s.o.append(f'<rect x="{P-14}" y="{yo-6}" width="28" height="{yb_-yo+12}" rx="9" fill="none" stroke="#d0021b" stroke-width="3"/>')
    for x in (x0,x0+36,P-dx): s.dot(x,yb_,B)
    for x in (P+dx,P+140,P+230): s.dot(x,yo,O)
    for x,t,c in ((x0,'A',B),(P,'B',B),(P+140,'C',O),(P+230,'D',O)): s.card(x,82,t,c,w=70)
    s.card(x0+36,262,'ab',B,w=70); s.card(P,262,'cd',O,w=70)
ov(70,'Same column: the two lines merge',0,True); ov(510,'Shifted on the card: both can be read',14,False)
s.t(28,338,'B is a Parent in blue; cd, straight below, is a Child in orange.',15,'start')
s.save('pictures/explain_6_overlap')
