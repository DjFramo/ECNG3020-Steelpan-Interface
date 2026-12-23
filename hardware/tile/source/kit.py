import math, os
from shapely.geometry import Point, box, Polygon
from shapely.ops import unary_union
import ezdxf
from reportlab.pdfgen import canvas
from reportlab.lib.units import mm
os.makedirs("out/dxf",exist_ok=True); os.makedirs("out/svg_cricut",exist_ok=True)
# full spacer grids: Tile Construction Package 5.3 caption (origin top-left, y down)
FULL={20:(26,26.5,26.2,10,12),25:(31,33.75,29.2,8,10),30:(36,33.0,40.9,7,8),
      35:(41,None,None,6,7)}
def full(d):
    p,x0,y0,n,R=FULL[d]
    if x0 is None:
        x0=(300-((n-1)*p+p/2))/2; y0=(300-(R-1)*p*math.sqrt(3)/2)/2
    return [[(x0+k*p+(p/2 if r%2 else 0), y0+r*p*math.sqrt(3)/2) for k in range(n)] for r in range(R)]
CW,CH=125,165
def coupon(d):
    p=d+6; h=p*math.sqrt(3)/2; bx=10
    n=int((CW-2*bx-d)//p)+1
    alt = n if (n-1)*p+d+p/2<=CW-2*bx+1e-6 else n-1
    R=int((CH-2*bx-d)//h)+1
    y0=(CH-(R-1)*h)/2; rows=[]
    for r in range(R):
        if alt==n: x0=(CW-((n-1)*p+p/2))/2+(p/2 if r%2 else 0); m=n
        else: m=n if r%2==0 else n-1; x0=(CW-(m-1)*p)/2
        rows.append([(x0+k*p,y0+r*h) for k in range(m)])
    return rows
def rows_poly(rows,d,xs=-1):
    return [unary_union([Point(x,y).buffer(d/2,128) for x,y in row]+[box(xs,row[0][1]-1,row[-1][0],row[0][1]+1)]) for row in rows]
def rrect(w,h,r=5): return box(r,r,w-r,h-r).buffer(r,64) if r else box(0,0,w,h)
def part(w,h,rows,d,r=5): return rrect(w,h,r).difference(unary_union(rows_poly(rows,d)))
def rings(g):
    gs=getattr(g,'geoms',[g]); out=[]
    for q in gs: out.append(q.exterior.coords); out+= [i.coords for i in q.interiors]
    return out
def dxf(name,geoms,h,circles=()):
    d=ezdxf.new("R2000"); d.units=4; m=d.modelspace(); d.layers.add("CUT",color=1)
    for g in geoms:
        for r in rings(g): m.add_lwpolyline([(x,h-y) for x,y in r[:-1]],close=True,dxfattribs={"layer":"CUT"})
    d.saveas(f"out/dxf/{name}.dxf")
def svg(name,geoms,w,h):
    P="".join('<path fill="none" stroke="#000" stroke-width="0.2" d="M'+"L".join(f"{x:.3f} {y:.3f}" for x,y in r[:-1])+'Z"/>' for g in geoms for r in rings(g))
    open(f"out/svg_cricut/{name}.svg","w").write(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}mm" height="{h}mm" viewBox="0 0 {w} {h}">{P}</svg>')
if __name__=="__main__":
    for d in (20,25,30,35):
        fr,cr=full(d),coupon(d)
        s=part(300,300,fr,d); c=part(CW,CH,cr,d); assert s.geom_type==c.geom_type=="Polygon"
        dxf(f"spacer_300x300_hole{d}",[s],300); dxf(f"sample_spacer_125x165_hole{d}",[c],CH); svg(f"sample_spacer_125x165_hole{d}",[c],CW,CH)
        # Cricut: holes and slots only, slots stop 8 mm from the left edge (finish by knife)
        rp=rows_poly(fr,d,8); svg(f"spacer_hole{d}_holes_only",rp,300,300)
        nf=sum(map(len,fr)); allx=[x for r in fr for x,_ in r]; ally=[y for r in fr for _,y in r]
        print(d,"full",nf,"margins",round(min(allx)-d/2,2),round(300-max(allx)-d/2,2),round(min(ally)-d/2,2),round(300-max(ally)-d/2,2),"open%",round(100*nf*math.pi*d*d/4/9e4,1),
              "| sample",[len(r) for r in cr],"margins",round(min(x for r in cr for x,_ in r)-d/2,2),round(min(y for r in cr for _,y in r)-d/2,2))
    bez=box(0,0,330,330).difference(box(14,14,316,316)).difference(box(145,315,185,331))
    dxf("bezel_330x330",[bez],330); dxf("base_or_lid_330x330",[box(0,0,330,330)],330); dxf("pet_plate_300x300",[rrect(300,300)],300); dxf("sample_plate_125x165",[rrect(CW,CH)],CH)
