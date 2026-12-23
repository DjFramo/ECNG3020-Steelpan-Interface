from kit import *
W,H=215.9,279.4
c=canvas.Canvas("out/Tile templates.pdf",pagesize=(W*mm,H*mm)); c.setTitle("Tile templates, 1:1")
F="Helvetica"; page=0
def T(x,y,s,z=10,b=False,a="l"): 
    c.setFont(F+("-Bold" if b else ""),z); getattr(c,{"l":"drawString","c":"drawCentredString","r":"drawRightString"}[a])(x*mm,(H-y)*mm,s)
def L(x1,y1,x2,y2,w=.3,g=0): c.setStrokeGray(g); c.setLineWidth(w*mm*.5); c.line(x1*mm,(H-y1)*mm,x2*mm,(H-y2)*mm)
def poly(g,ox,oy,w=.3,gray=0,fill=None):
    p=c.beginPath()
    for r in rings(g):
        for i,(x,y) in enumerate(r): (p.lineTo if i else p.moveTo)((ox+x)*mm,(H-oy-y)*mm)
        p.close()
    c.setStrokeGray(gray); c.setLineWidth(w*mm*.5)
    if fill is not None: c.setFillGray(fill)
    c.drawPath(p,stroke=1,fill=int(fill is not None),fillMode=0); c.setFillGray(0)
def end():
    global page; page+=1; T(W/2,H-8,f"Tile templates, page {page}. Print at 100 %",8,a="c"); c.showPage()
def bar(x,y): 
    L(x,y,x+100,y,.6); [L(x+k,y-(3 if k%50==0 else 1.5),x+k,y) for k in range(0,101,10)]; T(x+50,y+5,"100 mm: measure this first",9,a="c")
def cross(x,y,s=2.5): L(x-s,y,x+s,y,.15); L(x,y-s,x,y+s,.15)
# 1 guide
T(15,20,"Tile templates, full size",18,True)
y=32
for s in ["Print on Letter paper at 100 % (\"actual size\"). Turn off \"fit to page\".",
 "Check that the bar below measures 100 mm. If it does not, the print is the wrong size: do not use it.",
 "Pages 2 to 5: test sample spacers with 20, 25, 30 and 35 mm holes. Make 20, 25 and 30 first; 35 is a fallback.",
 "Page 6: test sample plate (cut 2 for each sample).",
 "Pages 7 to 22: full spacers, four pages for each hole size. Print ONE set, after the press test picks the size.",
 "Every template is seen from above, with the lead (outer) edge at the bottom and the vent edge on the left.",
 "Cut on the lines. Cut the thin slots too: they let trapped air out."]: T(15,y,s,9.5); y+=6.5
bar(15,92)
T(15,115,"Test pad, 50 mm across. Glue this to stiff board or wood and cut it out.",10)
c.setLineWidth(.4); c.setStrokeGray(0); c.circle(50*mm,(H-148)*mm,25*mm); cross(50,148,4); T(50,155,"50 mm",9,a="c")
T(90,135,"Pages to print for each hole size",10,True)
for i,(d,p) in enumerate(((20,"7 to 10"),(25,"11 to 14"),(30,"15 to 18"),(35,"19 to 22"))): T(90,143+7*i,f"{d} mm holes: pages {p}",10)
end()
ox,oy=(W-CW)/2,58
def spots(rows,d):
    cx,cy=CW/2,CH/2
    hs=[(x,y,r) for r,row in enumerate(rows) for x,y in row]
    A=min(hs,key=lambda q:(q[0]-cx)**2+(q[1]-cy)**2)
    best=None
    from itertools import combinations
    p=d+6
    for t in combinations(hs,3):
        if all(abs(math.dist(a[:2],b[:2])-p)<1e-6 for a,b in combinations(t,2)):
            m=(sum(q[0] for q in t)/3,sum(q[1] for q in t)/3); e=math.dist(m,(cx,cy))
            if best is None or e<best[0]-1e-9: best=(e,m)
    return A[:2],best[1]
for d in (20,25,30,35):
    rows=coupon(d); T(15,18,f"Test sample spacer, {d} mm holes"+("  (fallback)" if d==35 else ""),16,True)
    T(15,26,f"2 mm EVA foam, 125 x 165 mm. {sum(map(len,rows))} holes, {d} mm across, {d+6} mm between centres. Cut 1.",10)
    T(15,32,"Grey circles show where to press: A is over a hole, B is over the solid point between three holes.",10)
    bar(58,42); poly(part(CW,CH,rows,d),ox,oy,.4)
    for row in rows:
        for x,y in row: cross(ox+x,oy+y)
    for n,(x,y) in zip("AB",spots(rows,d)):
        c.setStrokeGray(.6); c.setLineWidth(.9); c.circle((ox+x)*mm,(H-oy-y)*mm,25*mm)
        c.setFillGray(1); c.setStrokeGray(0); c.setLineWidth(.6); c.circle((ox+x)*mm,(H-oy-y)*mm,3.2*mm,fill=1); c.setFillGray(0); T(ox+x,oy+y+1.7,n,13,True,"c")
        assert 25<=x<=CW-25 and 25<=y<=CH-25,(d,n,x,y)
    c.saveState(); c.translate((ox-6)*mm,(H-oy-CH/2)*mm); c.rotate(90); c.setFont(F,9); c.drawCentredString(0,0,"VENT EDGE: leave this edge untaped"); c.restoreState()
    T(W/2,oy+CH+7,"LEAD EDGE",9,a="c"); end()
T(15,18,"Test sample plate",16,True); T(15,26,"0.2 mm PET, 125 x 165 mm. Cut 2 for each sample (6 for three samples). Foil side shown.",10)
T(15,32,"Grey: aluminium tape, 5 mm in from every edge. Dark: copper tape across both strips, with a folded tab.",10); bar(58,42)
poly(rrect(CW,CH),ox,oy,.4)
poly(box(5,5,81.2,160),ox,oy,.2,.4,.88); poly(box(81.2,5,120,160),ox,oy,.2,.4,.80); poly(box(5,152.65,120,159),ox,oy,.2,.3,.45)
poly(box(41.8,152.65,48.2,185),ox,oy,.2,.3,.45)
T(ox+43,oy+75,"76.2 mm strip",9,a="c"); T(ox+100.6,oy+75,"38.8 mm strip",9,a="c"); T(ox+52,oy+175,"Tab centre 45 mm from the left, 20 mm past the edge",9); end()
MX,MY=12.95,34; PW,PH=150,190
for d in (20,25,30,35):
    g=part(300,300,full(d),d); cs=[q for r in full(d) for q in r]
    for j in range(2):
        for i in range(2):
            x0,y0=i*150,(0 if j==0 else 150); vh=150
            ex=5
            T(15,14,f"Full spacer, {d} mm holes: {['top','bottom'][j]} {['left','right'][i]} quarter",14,True)
            T(15,21,"2 mm EVA, 300 x 300 mm. Tape the four pages together so the dashed lines and crosses meet.",9.5)
            OX=(W-150)/2; OY=45
            c.saveState(); p=c.beginPath(); p.rect((OX-10)*mm,(H-OY-160)*mm,170*mm,170*mm); c.clipPath(p,stroke=0)
            poly(g,OX-x0,OY-y0,.4)
            for x,y in cs: cross(OX-x0+x,OY-y0+y)
            c.restoreState()
            c.setDash(4,3); 
            lx=OX+(150 if i==0 else 0); ly=OY+(150 if j==0 else 0)
            L(lx,OY-10,lx,OY+160,.2,.35); L(OX-10,ly,OX+160,ly,.2,.35); c.setDash()
            for t in (25,75,125): cross(lx,OY+t,4); cross(OX+t,ly,4)
            if i==0: T(OX-12,OY+75,"VENT",8,a="r"); T(OX-12,OY+79,"EDGE",8,a="r")
            if j==1: T(OX+75,OY+168,"LEAD EDGE",9,a="c")
            bar(58,225); end()
c.save(); print(page)
