# Sky Strike's art as SVG, one function per asset in docs/art/assets.json; a function of f for an
# asset of several frames. Units are game units; svg() sets 16 px per unit.
import json, math, random, pathlib
AS=json.loads((pathlib.Path(__file__).resolve().parent/'..'/'docs'/'art'/'assets.json').read_text())['assets']
O='#12202d'
BG=(0,0,30)
def svg(w,h,body,defs='',view=None):
    v=view or f'0 0 {w} {h}'
    return f'<svg xmlns="http://www.w3.org/2000/svg" width="{w*16}" height="{h*16}" viewBox="{v}"><defs>{defs}</defs><g stroke-linejoin="round" stroke-linecap="round">{body}</g></svg>'
def grad(id,colors,x1='0%',y1='0%',x2='20%',y2='100%'):
    return f'<linearGradient id="{id}" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}">'+''.join(f'<stop offset="{o}" stop-color="{c}"/>' for o,c in colors)+'</linearGradient>'
def radial(id,colors):
    return f'<radialGradient id="{id}" cx="40%" cy="32%" r="70%">'+''.join(f'<stop offset="{o}" stop-color="{c}"/>' for o,c in colors)+'</radialGradient>'
def path(d,fill,stroke=O,sw=.16,extra=''):
    return f'<path d="{d}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" {extra}/>'
def line(d,stroke,sw=.1,extra=''):
    return path(d,'none',stroke,sw,extra)
def rect(x,y,w,h,fill,stroke=O,sw=.12,rx=.0,extra=''):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" {extra}/>'
def ellipse(x,y,rx,ry,fill,stroke=O,sw=.12,extra=''):
    return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" {extra}/>'
def circ(x,y,r,fill,stroke=O,sw=.12,extra=''):
    return ellipse(x,y,r,r,fill,stroke,sw,extra)
def poly(points,fill,stroke=O,sw=.16,extra=''):
    return f'<polygon points="{points}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}" {extra}/>'
def group(b,attr):return '<g '+attr+'>'+b+'</g>'
def clipped(ident,shape,b):
    return f'<defs><clipPath id="{ident}"><path d="{shape}"/></clipPath></defs><g clip-path="url(#{ident})">{b}</g>'
def weather(ident,shape,bounds,seed,n,light='#e2eef1',dark='#20344b'):
    rng=random.Random(seed);x0,y0,x1,y1=bounds;s=''
    for i in range(n):
        x=rng.uniform(x0,x1);y=rng.uniform(y0,y1);w=rng.uniform(.045,.42)
        if i%4==0:s+=line(f'M{x:.3f} {y:.3f} l{w:.3f} -.035',light,rng.uniform(.035,.057),extra='opacity=".43"')
        elif i%4==1:s+=line(f'M{x:.3f} {y:.3f} l{w:.3f} .02',dark,rng.uniform(.035,.054),extra='opacity=".48"')
        else:s+=circ(x,y,rng.uniform(.025,.052),light if i%4==2 else dark,'none',extra='opacity=".36"')
    return clipped(ident,shape,s)
def bolt(x,y,r=.08,col='#c4d4dc'):
    return circ(x,y,r,'#293c4a','none')+circ(x-.02,y-.02,r*.43,col,'none')
def vents(x,y,n=4,s=.25,h=.42,skew=.05):
    a=''
    for j in range(n):
        xx=x+j*s
        a+=path(f'M{xx:.3f} {y} h.115 l{skew} {h} h-.115 Z','#172c3a','none')
        a+=line(f'M{xx+.12:.3f} {y} l{skew} {h}','#809aa5',.045)
    return a
def ship():
    # Strict side-on profile. A high mounted power pod, upright twin-fin silhouette,
    # chunky cockpit armor, long keel and broad low wing seen edge-on.
    D=grad('white',[('0%','#ffffff'),('38%','#e8f2f7'),('68%','#b8ccd9'),('100%','#748a9c')])+grad('pod',[('0%','#f8fdff'),('30%','#e1edf1'),('66%','#9ab8c8'),('100%','#607e98')])+grad('wing',[('0%','#e9f8fa'),('57%','#a3c4d5'),('100%','#617f99')])+grad('glass',[('0%','#c6fdff'),('34%','#37deff'),('68%','#0c95c8'),('100%','#214b71')])+grad('nozzle',[('0%','#b4d0d9'),('47%','#637f92'),('100%','#273d51')])
    # Tail assembly, in the same side plane as the body.
    a=poly('1.00,3.50 .75,.25 2.90,.17 4.68,3.37 4.55,3.69 1.0,3.69','url(#white)',O,.19)
    a+=poly('1.00,.49 2.76,.40 3.31,1.34 1.15,1.34','#21cdec',O,.10)
    a+=poly('1.47,1.68 3.47,1.53 4.27,3.04 1.49,3.20','#9dbece',O,.082)
    a+=line('M.98 .40 L2.76 .39 L4.23 2.98','#fcffff',.13)
    # Tailplane viewed edge-on rather than a wing pointed down toward the viewer.
    a+=poly('.19,3.34 4.70,3.35 5.34,3.89 4.93,4.21 .20,4.02','.','none') if False else ''
    a+=poly('.19,3.34 4.70,3.35 5.34,3.89 4.93,4.21 .20,4.02','url(#wing)',O,.17)
    # Armored fuselage: blunt elongated nose and low wing, separated cockpit.
    body='M.90 3.66 L3.09 3.34 7.62 3.43 9.38 2.91 11.16 2.68 13.08 2.76 14.15 3.19 16.32 3.37 17.84 4.02 17.84 4.75 17.40 5.23 15.79 5.75 13.51 6.02 7.08 6.08 3.01 5.32 .88 4.53Z'
    a+=path(body,'url(#white)',O,.19)
    a+=poly('.97,3.71 3.18,3.45 7.62,3.53 9.39,3.02 13.06,2.87 14.18,3.32 16.28,3.49 17.64,4.07 13.89,3.91 10.65,3.48 7.64,3.98 3.16,3.89','#f5faff','none')
    a+=poly('.98,4.23 3.11,4.80 7.21,5.38 13.44,5.40 15.73,5.19 17.78,4.67 17.40,5.23 15.79,5.75 13.51,6.02 7.08,6.08 3.01,5.32 .88,4.53','#7899b0','none')
    # A-10 style top mounted nacelle adapted into a squared fusion propulsion module.
    pod='M.15 2.56 L.85 2.13 5.56 1.94 7.12 2.19 7.45 2.62 7.45 3.58 6.79 4.06 1.20 4.12 .15 3.76Z'
    a+=path(pod,'url(#pod)',O,.19)
    a+=poly('.29,2.58 .91,2.28 5.57,2.10 7.08,2.36 7.24,2.63 1.15,2.77','#f7ffff','none')
    a+=poly('1.20,3.64 7.29,3.53 6.76,3.99 1.17,4.03 .25,3.71','#64879f','none')
    a+=rect(.15,2.68,.73,1.13,'url(#nozzle)',O,.13,.09)
    a+=rect(.24,2.85,.20,.78,'#193f55',O,.055,.03)
    a+=rect(.52,2.83,.17,.83,'#6ee5f4','none',rx=.035)
    a+=poly('1.08,2.57 6.21,2.43 6.66,2.65 6.66,3.42 1.10,3.58','#b0cbd9',O,.10)
    a+=poly('1.45,2.79 3.99,2.73 4.29,2.91 4.29,3.27 1.44,3.37','#1ac4e9',O,.075)
    a+=line('M1.63 2.88 L3.91 2.82','#bbffff',.105)
    a+=rect(6.55,2.51,.70,1.00,'#44718a',O,.115,.12)
    a+=rect(6.74,2.65,.41,.72,'#63dcec',O,.07,.06)
    a+=line('M6.84 2.77 v.48','#d5ffff',.09)
    for x in [4.78,5.17,5.56]:
        a+=poly(f'{x},2.74 {x+.17},2.74 {x+.27},3.31 {x+.10},3.31','#344f68','none')
    # Raised armored cockpit perched near the front, a long cyan glazing band.
    a+=path('M9.55 2.94 L10.51 1.88 11.12 1.56 12.49 1.56 13.30 2.15 14.04 3.17 13.27 3.44 10.21 3.42Z','url(#white)',O,.18)
    a+=path('M9.88 2.96 L10.72 2.00 11.30 1.73 12.44 1.73 13.05 2.20 13.66 3.07 12.99 3.20 10.46 3.16Z','url(#glass)',O,.12)
    a+=line('M10.45 2.75 L10.96 2.13 11.45 1.89 H12.29','#c9ffff',.14)
    a+=poly('11.81,1.76 12.01,1.76 12.20,3.18 11.98,3.18','#234e68',O,.05)
    a+=poly('13.04,2.23 13.20,2.48 12.96,3.18 12.78,3.18','#224e68',O,.045)
    # Low straight wing with machinery on the underside, seen strictly side-on.
    a+=poly('6.58,4.11 11.85,4.05 12.73,4.67 12.33,5.09 7.39,5.12 6.00,4.70','url(#wing)',O,.17)
    a+=poly('6.64,4.24 11.79,4.18 12.44,4.63 6.24,4.62','#edf6fa','none')
    a+=poly('7.27,4.68 11.93,4.65 12.14,4.9 7.53,4.97','#3e91be',O,.075)
    a+=line('M7.63 4.76 H11.57','#89edff',.10)
    # ventral armored keel (underwing payload bay, not a wing facing the camera).
    a+=poly('6.41,5.54 11.79,5.58 12.36,6.13 11.91,6.82 6.88,6.83 6.01,6.25','url(#white)',O,.15)
    a+=poly('6.17,6.19 12.15,6.15 11.87,6.73 6.96,6.73','#516f87','none')
    a+=poly('7.12,5.78 11.47,5.78 11.81,6.09 6.87,6.12','#74cce4',O,.08)
    # Forward armor and bright sensor, giving a characteristic blunt attack-craft nose.
    a+=poly('14.26,3.92 16.30,3.81 17.70,4.23 17.69,4.48 15.83,4.60 14.34,4.45','#22cbe9',O,.11)
    a+=line('M14.60 4.06 L16.20 3.99 17.23 4.24','#b9ffff',.115)
    a+=poly('15.14,4.79 17.56,4.78 17.65,5.10 16.41,5.46 15.10,5.44','#7b96ac',O,.09)
    a+=rect(16.78,4.98,1.00,.31,'#415d77',O,.10,.05)
    a+=line('M17.02 5.05 h.59','#c4ddeb',.075)
    # Few broad lines, not microscopic scratches.
    a+=line('M8.04 3.69 L9.37 3.20 M13.65 3.61 L14.06 4.80 M3.23 4.28 L3.31 4.76 M13.10 5.15 L13.07 5.79','#5a7b94',.10)
    a+=line('M1.53 4.40 L3.11 4.81 M12.65 5.47 L14.62 5.42','#d6f0fb',.12)
    return a,D
def jet(f):
    D=grad('jetmetal',[('0%','#e0f0f9'),('34%','#adc5d8'),('65%','#7395b5'),('100%','#506982')])+grad('darkmetal',[('0%','#d5e7f2'),('50%','#85a6be'),('100%','#496880')])+grad('glass',[('0%','#b2ffff'),('30%','#48c5e9'),('100%','#18365e')])+grad('flame',[('0%','#fffac9'),('27%','#ffd25b'),('57%','#ff7927'),('100%','#cb3624')],x2='100%',y2='0%')
    l=16.82 if f==0 else 16.43
    a=path(f'M13.05 2.65 L14.07 2.52 15.18 2.76 {l} 3.04 15.62 3.22 14.02 3.50 13.04 3.35Z','url(#flame)','#bc491e',.10)
    a+=poly(f'13.71,2.9 15.16,2.87 {l-.62},3.05 15.3,3.2 13.71,3.21','#fff5ae','none')
    a+=poly('9.70,2.42 10.52,.16 12.03,.11 13.38,2.78','url(#darkmetal)',O,.17)
    a+=poly('10.64,.35 11.97,.27 12.31,.82 10.45,.97','#ee4f50',O,.065)
    a+=line('M10.68 .34 L11.97 .27 L12.83 1.85','#e5faff',.085)
    a+=poly('9.55,3.66 11.32,4.85 12.52,4.79 12.97,3.38','url(#darkmetal)',O,.14)
    body='M.12 2.68 L1.51 2.19 L3.30 2.03 Q3.94 1.61 4.55 1.75 L6.32 2.14 9.74 2.05 12.83 2.31 13.81 2.82 13.82 3.41 12.20 3.90 7.60 4.16 2.37 3.93 .12 3.20Z'
    a+=path(body,'url(#jetmetal)',O,.17)
    a+=poly('.14,2.71 1.53,2.21 3.16,2.10 3.04,2.44 1.41,2.89 .20,3.02','#69d3ec',O,.06)
    a+=path('M2.91 2.13 Q3.62 1.39 4.38 1.45 L5.43 1.99 L5.23 2.39 L3.30 2.48Z','url(#glass)',O,.12)
    a+=line('M3.41 2.10 Q3.84 1.66 4.32 1.68 L4.86 1.89','#c8fdff',.12)
    a+=poly('4.22,1.52 4.43,1.57 4.32,2.40 4.13,2.42','#253c55','none')
    a+=poly('1.03,3.41 4.78,3.61 12.08,3.46 13.78,3.22 13.81,3.42 12.21,3.90 7.6,4.16 2.37,3.93','#587592','none')
    a+=poly('5.05,2.73 9.05,2.43 12.17,3.26 9.95,3.72 6.38,3.51 4.36,3.14','url(#darkmetal)',O,.14)
    a+=poly('4.77,3.10 5.25,2.85 9.02,2.57 10.68,3.02 8.56,2.94 5.94,3.14','#bad4d9','none')
    a+=poly('7.13,3.13 8.59,3.08 9.08,3.25 7.52,3.31','#f35959','none')
    a+=poly('11.05,2.54 12.59,2.5 13.26,2.77 12.56,3.06 11.48,2.98','#56758e',O,.09)
    a+=vents(11.67,2.68,3,.29,.30,.01)
    a+=rect(13.30,2.72,.5,.76,'#213442',O,.12,.06)
    a+=line('M13.40 2.81 v.57','#9aacb6',.10)
    a+=line('M5.55 2.15 L8.98 2.15 9.12 2.39 M2.36 3.05 L2.37 3.66 M10.90 3.66 L11.09 3.89','#26445c',.08)
    a+=line('M6 2.30 L8.56 2.26','#c1dce4',.10)
    for x,y in [(2.59,2.64),(5.41,3.17),(6.69,3.50),(9.99,3.65),(12.50,3.47)]:a+=bolt(x,y,.07)
    return a,D
def bomber(f):
    D=grad('fuse',[('0%','#e5f4ff'),('25%','#a7d6f3'),('53%','#639ee1'),('80%','#3c6fa9'),('100%','#315a8a')])+grad('wing',[('0%','#c6eafa'),('39%','#82b7e1'),('100%','#497aab')])+grad('canopy',[('0%','#b6f8f8'),('32%','#49cee0'),('100%','#163b5a')])+grad('engine',[('0%','#d1edfc'),('40%','#96c1e1'),('100%','#477294')])
    a=poly('16.88,2.65 18.60,.14 19.94,.12 21.02,2.55','url(#wing)',O,.18)
    a+=poly('18.67,.40 19.89,.35 20.2,.87 18.36,.94','#48bbff',O,.06)
    a+=poly('17.45,2.15 18.62,1.16 19.87,1.44 20.76,2.48','#659cc5','none')
    a+=line('M18.71 .36 L19.88 .32 L20.72 2.28','#d1eced',.10)
    a+=poly('9.1,3.57 7.71,4.73 11.88,4.86 16.42,3.44','url(#wing)',O,.15)
    body='M.15 2.61 Q.44 2.13 1.30 1.74 L3.23 1.17 Q5.02 .84 8.03 1.01 L14.33 1.18 17.45 1.59 19.01 2.19 21.81 2.50 21.85 2.97 19.52 3.59 15.75 4.15 6.37 4.14 2.74 3.98 .17 3.25Z'
    a+=path(body,'url(#fuse)',O,.19)
    a+=poly('1.28,1.77 3.16,1.20 5.83,1.00 8.06,1.13 7.16,1.63 3.46,1.60 2.5,2.22','#acc8ce','none')
    a+=path('M.30 2.61 L1.15 1.94 2.55 1.50 3.41 1.34 4.04 2.08 2.56 2.53 1.28 2.79 .36 2.88Z','url(#canopy)',O,.13)
    a+=line('M1.0 2.24 L1.46 1.98 2.11 1.74 3.27 1.48','#c4ffff',.12)
    a+=line('M1.72 1.80 L1.99 2.65 M2.69 1.51 L3.01 2.45','#1a3c56',.155)
    a+=poly('1.12,3.18 3.81,3.53 7.3,3.57 15.51,3.52 19.18,3.18 21.85,2.82 21.85,2.97 19.52,3.59 15.75,4.15 6.37,4.14 2.74,3.98 .22,3.26','#396d9d','none')
    # broad main wing in side perspective, with leading edge armour and panel demarcation
    a+=poly('5.84,1.96 9.78,1.75 14.65,2.07 17.12,2.87 14.31,3.34 8.65,3.23 4.87,2.69','url(#wing)',O,.15)
    a+=poly('5.91,2.09 9.85,1.86 14.60,2.19 16.36,2.77 13.90,2.51 8.90,2.33 5.49,2.51','#d4ecf7','none')
    a+=line('M9.69 2.03 L9.58 3.21 M13.37 2.17 L13.64 3.22','#37566d',.09)
    a+=poly('9.55,2.68 12.44,2.74 13.61,3.03 12.98,3.15 9.77,2.97','#4b9ad9',O,.07)
    a+=line('M6.03 2.11 L9.81 1.91 L14.57 2.26','#ddf5ef',.11)
    for x in [5.9,13.1]:
        sh=f'M{x} 2.87 Q{x+.23} 2.66 {x+.65} 2.67 L{x+1.59} 2.83 Q{x+2.29} 3.13 {x+2.15} 3.72 L{x+1.94} 4.55 {x+1.26} 4.86 {x+.30} 4.78 Q{x-.07} 4.53 {x-.08} 4.15 Z'
        a+=path(sh,'url(#engine)',O,.16)
        a+=poly(f'{x+.06},2.98 {x+.65},2.81 {x+1.54},2.95 {x+1.75},3.22 {x+.40},3.07','#b7cdd4','none')
        a+=poly(f'{x+.02},4.24 {x+.48},4.45 {x+1.90},4.37 {x+1.91},4.57 {x+1.24},4.75 {x+.34},4.69','#52798d','none')
        a+=line(f'M{x+.42} 3.28 l.02 1.06 M{x+1.64} 3.17 l.02 .91','#3d586f',.085)
        a+=vents(x+.72,3.36,3,.27,.48,.025)
        a+=ellipse(x-.14,3.79,.26,.47,'#243b4b',O,.10)
        # A full straight blade and a foreshortened blur for alternating prop frames; retain readable hubs
        a+=ellipse(x-.25,3.78,.23,1.75,'#b1d4dd','none',extra=f'opacity="{.18 if f==0 else .34}"')
        if f==0:
            a+=poly(f'{x-.36},2.02 {x-.12},2.18 {x-.15},3.66 {x-.35},3.85 {x-.09},5.51 {x-.40},5.55 {x-.44},3.80','#a6cbd3','#354a5d',.075)
            a+=line(f'M{x-.29} 2.16 L{x-.23} 3.08','#f0fbeb',.11)
        else:
            a+=ellipse(x-.23,3.78,.30,.86,'#d0e5e3','#637d91',.06,extra='opacity=".73"')
        a+=ellipse(x-.19,3.78,.25,.26,'#b9ced5',O,.10)
        a+=circ(x-.23,3.72,.08,'#e8f6eb','none')
    for x in [7.4,8.7,11.0,12.33,15.16]:
        a+=rect(x,1.28,.42,.29,'#1f3d58','#283d50',.06,.08)
        a+=line(f'M{x+.08} 1.35 h.22','#ace3e5',.07)
    a+=line('M16.85 2.18 L18.62 2.28 19.31 2.75 M17.67 3.62 L17.67 3.90','#2b475d',.08)
    a+=poly('18.94,2.49 21.45,2.60 21.64,2.75 19.17,2.81','#72c0f1','none')
    a+=circ(21.36,2.71,.11,'#fa6c50',O,.05)
    for x,y in [(4.46,1.48),(4.68,3.57),(8.36,3.39),(10.27,3.44),(16.19,3.71),(18.61,3.36)]:a+=bolt(x,y,.074)
    return a,D
def house():
    D=grad('stucco',[('0%','#dcca9f'),('30%','#c3ad83'),('65%','#a28761'),('100%','#6d5a48')])+grad('tile',[('0%','#f47754'),('30%','#b64a3b'),('72%','#793332'),('100%','#542b31')])+grad('glass',[('0%','#c4fbf6'),('48%','#67cfe1'),('100%','#1d697b')])+grad('wood',[('0%','#987550'),('100%','#584736')])
    wall='M1.03 3.47 H12.0 V7.87 H1.03Z'
    a=path(wall,'url(#stucco)',O,.18)
    a+=rect(1.15,3.59,10.72,.68,'#665143','none')
    a+=poly('1.17,4.23 1.78,4.23 1.78,7.78 1.17,7.78','#cfba98','none')
    # irregular masonry seams and weathering
    for y in [4.72,5.72,6.72,7.55]:
        a+=line(f'M1.3 {y} H11.79','#806f56',.065,extra='opacity=".60"')
        for j in range(7):
            x=1.51+j*1.5+(.41 if int(y*100)%2 else 0)
            if x<11.85:a+=line(f'M{x:.2f} {y-.48} v.77','#856e54',.055,extra='opacity=".63"')

    a+=path('M9.44 .67 L10.51 .67 10.51 2.75 9.44 2.23Z','#8a483c',O,.12)
    for y in [.97,1.23,1.54,1.85]:a+=line(f'M9.48 {y} h.99','#503039',.07)
    a+=rect(9.28,.57,1.40,.25,'#d0a17d',O,.12,.03)
    roof='M.14 3.79 L6.25 .16 6.61 .10 12.85 3.79 12.64 4.07 .33 4.07 Z'
    a+=path(roof,'url(#tile)',O,.18)
    # individual lapped shingles stepped in rows, small highlights and repairs 
    rr=random.Random(5);sh=''
    for r in range(4):
        yy=1.04+r*.84
        for j in range(11):
            x=-.2+j*1.23+(r%2)*.61
            col=rr.choice(['#c85d49','#a4473b','#a74236','#b54c38','#904039','#d66349'])
            sh+=path(f'M{x:.2f} {yy-.75:.2f} h1.18 l.075 .67 q-.59 .16 -1.19 0Z',col,'#713338',.045)
            sh+=line(f'M{x+.04:.2f} {yy-.62:.2f} h1.03','#e78662',.052,extra='opacity=".70"')
    a+=clipped('rooftileclip',roof,sh)
    a+=poly('6.25,.16 6.61,.10 12.85,3.79 12.64,4.07 6.53,.48 .43,4.03 .14,3.79','#6f3436',O,.10)
    a+=line('M.31 3.79 L6.47 .20 12.64 3.77','#f58f6f',.12)
    a+=rect(.34,3.82,12.3,.25,'#60373a',O,.09,.025)
    for x in [2.02,9.18]:
        a+=rect(x-.17,4.58,1.96,2.05,'#63534a',O,.1,.04)
        a+=rect(x,4.74,1.63,1.72,'url(#glass)',O,.13,.025)
        a+=line(f'M{x+.81} 4.8 v1.61 M{x+.06} 5.54 h1.5','#344d56',.13)
        a+=line(f'M{x+.14} 4.91 h.51 l-.25 .3','#e1ffef',.10)
        a+=rect(x-.21,6.54,2.07,.21,'#dacfaa',O,.12,.02)
        a+=path(f'M{x-.19} 4.54 h1.98 v.16 h-1.98Z','#c5bc98',O,.08)
    a+=path('M5.52 7.84 V5.75 L6.46 5.13 7.48 5.13 8.07 5.74 V7.84Z','#66564a',O,.12)
    a+=path('M5.79 7.84 V5.88 L6.53 5.39 7.37 5.39 7.81 5.88 V7.84Z','url(#wood)',O,.10)
    for x in [6.23,6.65,7.07,7.49]:a+=line(f'M{x} 5.87 V7.73','#513e35',.075)
    a+=rect(5.86,6.25,1.88,.17,'#b6a080',O,.06)
    a+=circ(7.52,6.87,.12,'#dbbc76',O,.08)
    a+=rect(.94,7.52,11.14,.36,'#78695a',O,.12)
    a+=rect(5.36,7.63,2.9,.24,'#9e9180',O,.09,.04)
    return a,D
def tree():
    D=grad('bark',[('0%','#c4a16f'),('44%','#8b7353'),('100%','#493c37')])+grad('folage',[('0%','#84ba56'),('29%','#55a746'),('69%','#21643d'),('100%','#154d37')])
    a=path('M3.58 12.84 Q4.53 12.14 4.72 10.76 L4.81 8.99 3.24 6.47 4.09 6.11 5.45 8.06 6.78 5.99 7.37 6.42 6.44 8.86 6.21 10.55 Q6.37 11.93 7.35 12.82 L6.61 12.86 5.72 12.5 5.0 12.83 4.53 12.53Z','url(#bark)',O,.17)
    a+=path('M4.89 8.90 L5.14 6.94 5.58 9.43 5.2 11.58 4.65 12.47 4.21 12.62 4.83 10.94Z','#b8a071','none')
    a+=line('M5.86 9.28 Q5.63 11.03 6.38 12.31 M5.29 10.25 L5.08 11.26','#493b35',.135)
    crown='M1.24 7.79 L.45 7.31 .13 6.21 .48 5.37 .89 4.88 .62 3.91 1.21 2.86 2.24 2.59 2.47 1.65 3.23 1.32 3.72 .53 4.84 .53 5.62 .16 6.52 .51 7.51 .46 8.27 1.06 9.25 1.37 9.65 2.42 10.22 3.23 10.72 4.26 10.38 5.28 10.80 6.25 10.28 7.48 9.37 7.67 9.09 8.87 8.28 9.43 7.20 9.21 6.37 10.12 5.37 9.70 4.53 10.09 3.60 9.38 2.45 9.11 2.10 8.19Z'
    a+=path(crown,'url(#folage)',O,.19)
    # hand-faceted leafy clusters with serrated silhouette and bright high edges, NOT a generic circular blob
    rng=random.Random(181)
    patches=[(2.2,3.35,1.65,1.57),(4.1,1.91,1.74,1.35),(6.0,1.66,1.54,1.36),(8.08,2.54,1.75,1.54),(9.19,4.47,1.32,1.51),(2.0,5.31,1.58,1.74),(4.15,4.03,1.54,1.45),(6.29,3.88,1.74,1.55),(4.01,6.08,1.64,1.60),(6.90,5.89,1.59,1.64),(8.77,7.01,1.43,1.56),(3.22,8.05,1.47,1.27),(5.46,8.07,1.50,1.58),(7.2,8.27,1.36,1.25)]
    greens=['#3c873e','#589c42','#74bc48','#296c38','#438539','#64a746','#2d793c']
    patch=''
    for k,(cx,cy,rx,ry) in enumerate(patches):
        nn=15;pts=[]
        for j in range(nn):
            t=j*math.tau/nn; r=rng.uniform(.77,1.13)
            pts.append((cx+math.cos(t)*rx*r,cy+math.sin(t)*ry*r))
        c=greens[k%len(greens)] if cy<6 else ['#2d793c','#20623d','#347e3c'][k%3]
        patch+=poly(' '.join(f'{x:.3f},{y:.3f}' for x,y in pts),c,'#255f37',.075)
        patch+=poly(' '.join(f'{x:.3f},{y:.3f}' for x,y in ([pts[8],pts[9],pts[10],pts[11],pts[12],(cx+.04,cy-.18),(cx-.42,cy+.38)])),'#8fca59' if cy<5 else '#5ca445','none',extra='opacity=".74"')
        patch+=poly(' '.join(f'{x:.3f},{y:.3f}' for x,y in ([pts[1],pts[2],pts[3],pts[4],pts[5],(cx-.13,cy+.36),(cx+.41,cy+.02)])),'#1f5c38','none',extra='opacity=".65"')
    # textured leafy strokes concentrated in grouped clusters, enough detail to survive 1080p
    for i in range(62):
        cx,cy,rx,ry=patches[rng.randrange(len(patches))]
        theta=rng.random()*math.tau;r=rng.random()**.5
        x=cx+rx*r*math.cos(theta)*.74; y=cy+ry*r*math.sin(theta)*.72
        size=rng.uniform(.18,.34)
        col=rng.choice(['#a1ce6c','#72af4e','#3d8d42','#245f38','#28683c'])
        patch+=path(f'M{x:.3f} {y:.3f} q{size*.45:.3f} {-size:.3f} {size*1.25:.3f} {-size*.85:.3f} q{-size*.10:.3f} {size*.8:.3f} {-size*1.25:.3f} {size*.85:.3f}Z',col,'none',extra='opacity=".73"')
    a+=clipped('treeleaf',crown,patch)
    a+=line('M.56 5.32 L.91 4.90 M1.4 2.9 L2.26 2.69 2.53 1.76 M3.75 .68 4.85 .65 5.58 .29 M6.73 .65 L7.47 .58 8.17 1.19','#c2da78',.12,extra='opacity=".82"')
    return a,D
def tank(f):
    D=grad('armor',[('0%','#bafc86'),('22%','#81d755'),('52%','#4bab42'),('100%','#286d38')])+grad('upper',[('0%','#c2f996'),('40%','#8bd75a'),('100%','#478940')])+grad('track',[('0%','#a9b9bc'),('48%','#67747b'),('100%','#314550')])+grad('wheel',[('0%','#d5dec9'),('40%','#91ad88'),('100%','#506c56')])+grad('barrel',[('0%','#eff6e8'),('32%','#bfd2b6'),('71%','#7b9b83'),('100%','#4e6e70')])
    # right-facing thick barrel with muzzle brake
    a=poly('15.15,1.25 24.45,1.25 24.45,2.25 15.15,2.25','url(#barrel)',O,.16)
    a+=rect(17.43,1.10,3.61,1.29,'url(#barrel)',O,.11,.07)
    a+=line('M17.59 1.31 H20.87 M21.17 1.43 H24.22','#dae7d5',.085)
    a+=poly('24.14,1.01 25.86,1.01 25.86,2.47 24.14,2.47','#64766d',O,.16)
    a+=rect(25.34,1.15,.36,1.17,'#223139',O,.075,.05)
    for x in [24.37,24.77]:a+=rect(x,1.36,.23,.67,'#243941',O,.07,.02)
    track='M.17 7.39 L.98 6.20 2.15 5.94 H23.94 L25.38 6.31 25.83 7.33 25.72 8.67 24.63 9.85 H1.93 L.59 9.27 .13 8.55Z'
    a+=path(track,'url(#track)',O,.17)
    a+=path('M1.2 7.14 L2.10 6.73 H24.18 L24.99 7.30 24.96 8.35 24.23 9.25 H1.96 L.88 8.60 .86 7.61Z','#1b3039','#88958e',.10)
    # alternating moving tread blocks
    for j in range(24):
        x=.62+j*1.03+f*.343
        if x>25.1:continue
        shoe=f'M{x:.3f} 6.22 l.73 .01 .13 .41 -.85 .07 Z'
        a+=path(shoe,'#626d6c','#1d3137',.07)
        shoe=f'M{x:.3f} 9.42 l.79 -.03 -.09 .38 -.77 .03Z'
        a+=path(shoe,'#687371','#27383f',.075)
        a+=line(f'M{x+.12:.3f} 9.49 h.28','#9aa599',.055)
    for x,r in [(2.13,.87),(5.41,1.04),(8.97,1.04),(12.53,1.04),(16.1,1.04),(19.66,1.04),(23.1,.87)]:
        a+=circ(x,8.12,r,'url(#wheel)',O,.14)
        a+=circ(x,8.12,r*.68,'#526759','#a9b7a7',.085)
        a+=circ(x,8.12,r*.34,'#839387',O,.095)
        for j in range(3):
            t=j*math.tau/3+f*math.tau/9
            a+=circ(x+r*.49*math.cos(t),8.12+r*.49*math.sin(t),.078,'#243e3c','none')
        a+=line(f'M{x-r*.75:.2f} 7.93 Q{x-r*.56:.2f} 7.35 {x-r*.13:.2f} 7.28','#d8d9c6',.085)
    hull='M1.05 6.57 L2.13 4.72 4.32 3.75 21.76 3.75 23.71 4.19 25.12 5.25 25.05 6.51 23.88 7.14 H2.17Z'
    a+=path(hull,'url(#armor)',O,.18)
    a+=poly('2.12,4.72 4.31,3.75 21.75,3.75 23.70,4.19 25.11,5.25 3.20,5.12','url(#upper)',O,.11)
    a+=poly('1.04,6.57 2.81,6.21 23.96,6.23 25.06,6.51 23.89,7.14 2.17,7.14','#327b3b',O,.08)
    # camouflaged armor panels, hard cuts confined to angled hull
    c=''
    for pts,col in [('2.1,4.40 4.8,3.73 6.7,4.18 5.8,5.35 3.4,5.65 3.0,6.5 1.2,6.3','#4a9b39'),('8.5,3.76 11.6,3.76 13.8,4.78 14.1,5.86 12.0,6.23 10.2,5.37 8.6,5.11','#a0ed64'),('15.1,4.02 19.4,3.75 20.7,5.18 19.04,5.42 18.4,6.26 15.9,6.64 16.5,5.41','#388a39'),('21.0,4.05 22.6,4.12 24.67,5.19 23.61,5.59 22.4,5.04','#c0f388')]:
        c+=poly(pts,col,'none',extra='opacity=".82"')
    a+=clipped('hullcam',hull,c)
    a+=line('M4.41 3.93 H21.73 L23.49 4.35 24.63 5.25 M2.27 4.8 L3.33 5.19 H24.53','#dcffa8',.11)
    # armor applique panels
    for x in [7.12,11.0,14.88,18.76]:
        a+=poly(f'{x},5.23 {x+3.45},5.23 {x+3.26},6.04 {x+.12},6.04','#64b74d','#2d583f',.09)
        a+=line(f'M{x+.13} 5.33 H{x+3.31}','#b6f181',.08)
        a+=bolt(x+.18,5.84,.095);a+=bolt(x+3.15,5.84,.095)
    a+=vents(3.83,5.33,4,.45,.62,.05)
    a+=path('M22.39 5.34 L23.97 5.44 24.51 6.01 22.54 5.96Z','#425945',O,.10)
    a+=rect(23.5,5.50,.72,.34,'#d9ce84',O,.075,.07)
    a+=line('M23.61 5.56 h.45','#fff8ce',.07)
    turret='M7.78 3.53 L8.76 1.46 10.64 .36 13.69 .15 15.62 .77 16.74 1.75 17.09 2.95 16.18 3.65 9.31 3.66Z'
    a+=path(turret,'url(#armor)',O,.18)
    a+=poly('8.75,1.46 10.64,.36 13.69,.15 15.62,.77 16.35,1.36 13.48,1.14 10.66,1.61','url(#upper)',O,.10)
    a+=poly('8.05,3.47 9.3,2.91 15.35,2.88 16.94,2.95 16.18,3.65 9.31,3.66','#367e3b','none')
    a+=poly('9.1,1.84 11.34,1.57 12.16,1.94 11.0,2.82 8.55,2.67','#388b38','none')
    a+=poly('13.1,1.43 15.2,1.4 16.25,2.03 15.7,2.71 13.63,2.59','#9ad866','none')
    a+=poly('9.03,1.82 15.18,1.56 16.26,2.10 15.14,2.76 9.45,2.93 8.80,2.64','none','#263f36',.10)
    a+=line('M9.14 1.98 L15.02 1.72 15.89 2.09','#c5fe91',.085)
    a+=rect(15.78,1.08,1.64,1.66,'#66aa4b',O,.15,.13)
    a+=rect(16.58,1.28,.67,1.26,'#4b8444',O,.08,.1)
    a+=rect(10.82,.12,1.75,.43,'#82bb57',O,.1,.065)
    a+=rect(12.65,.02,.92,.30,'#81b664',O,.08,.05)
    a+=rect(10.33,.82,1.19,.41,'#182f39',O,.1,.05)
    a+=line('M10.48 .9 H11.42','#b4d8cc',.08)
    for x,y in [(9.61,1.53),(10.15,2.71),(12.98,2.68),(14.76,2.39),(16.15,1.38),(16.15,2.43)]:a+=bolt(x,y,.104)
    return a,D
def explosion(f):
    # Unsymmetrical roiling flash, orange lobes, expanding irregular smoke and embers.
    rng=random.Random(33)
    D=radial('heat',[('0%','#ffffed'),('25%','#fff29b'),('54%','#ffbe32'),('85%','#fa6f1b'),('100%','#b93b25')])+radial('coal',[('0%','#b6a28e'),('26%','#8a766d'),('75%','#514959'),('100%','#292e40')])+radial('outer',[('0%','#ff9e28'),('47%','#e05b23'),('87%','#b63b24'),('100%','#682d32')])+radial('glow',[('0%','#fff8bc'),('100%','#ff8b19')])
    size=[.34,.65,.91,1.0,1.03,1.03][f];cx=8;cy=8.0- max(0,f-2)*.20
    a=''
    def contour(points,fill,st,sw,opacity=1):
        return poly(' '.join(f'{x:.3f},{y:.3f}' for x,y in points),fill,st,sw,extra=f'opacity="{opacity}"')
    # integrated debris and flash rays, irregular lengths
    if f<=3:
        pp=[]
        rs=[7.4,3.3,5.1,3.6,6.7,4.2,7.55,4.1,5.2,3.8,6.6,4.5,7.45,4.0,5.3,3.65,7.0,3.5,6.3,3.9,7.2,4.1,6.3,4.25,7.25,3.75,5.0,4.1,6.8,4.20]
        for j,r in enumerate(rs):
            t=j*math.tau/len(rs)+.045
            pp.append((cx+size*r*math.cos(t),cy+size*r*math.sin(t)))
        a+=contour(pp,'#d34726','#6e302e',.11,.97 if f<3 else .65)
    # puff shapes are original jagged curves, no regular circle motif
    lumps=[(-2.80,-1.70,2.55),(-1.09,-3.25,2.65),(1.75,-3.83,2.15),(3.31,-1.02,2.66),(3.53,1.65,1.94),(1.29,3.45,2.48),(-1.07,2.9,2.75),(-3.82,1.10,2.18),(-.38,.05,3.5)]
    order=[2,3,4,5,6,7,0,1,8]
    for k in order:
        lx,ly,rr=lumps[k]; x=cx+lx*size;y=cy+ly*size;r=rr*size
        pts=[]
        for j in range(18):
            t=j*math.tau/18;rad=r*rng.uniform(.81,1.12)
            pts.append((x+rad*math.cos(t),y+rad*math.sin(t)))
        c='url(#outer)' if f<3 else '#875041' if f==3 else 'url(#coal)'
        op=1 if f<3 else .98 if f==3 else .83 if f==4 else .41
        # smooth quadratic rounded uneven outline, angular enough to look hand-painted
        d=f'M{(pts[-1][0]+pts[0][0])/2:.3f} {(pts[-1][1]+pts[0][1])/2:.3f} '
        for j,(xx,yy) in enumerate(pts):
            nx,ny=pts[(j+1)%len(pts)]
            d+=f'Q{xx:.3f} {yy:.3f} {(xx+nx)/2:.3f} {(yy+ny)/2:.3f} '
        a+=path(d+'Z',c,'#7d362c' if f<3 else '#3a3540',.13,extra=f'opacity="{op}"')
        if f<4:
            # flames and caps with fractured angular light faces
            q=[(x-r*.72,y-r*.21),(x-r*.48,y-r*.72),(x+r*.1,y-r*.81),(x+r*.52,y-r*.31),(x+r*.20,y-r*.07),(x-r*.03,y+r*.41),(x-r*.38,y+r*.17)]
            a+=contour(q,'#ffbd35' if f<3 else '#b98c5c','none',0,.91 if f<3 else .55)
        else:
            q=[(x-r*.69,y-r*.24),(x-r*.42,y-r*.68),(x+r*.03,y-r*.75),(x+r*.43,y-r*.38),(x+r*.12,y-r*.12),(x-r*.16,y+r*.1)]
            a+=contour(q,'#92877e','none',0,.35 if f==4 else .16)
    if f<4:
        rr=[2.5,3.4,3.72,2.42][f]
        pts=[]
        for j in range(28):
            t=j*math.tau/28; r=rr*rng.uniform(.58,1.12)
            pts.append((cx-.35+r*math.cos(t),cy-.50+r*math.sin(t)))
        a+=contour(pts,'url(#heat)','#ef7b20',.10,1 if f<3 else .73)
        a+=path(f'M{cx-rr*.78:.2f} {cy-.32:.2f} l{rr*.32:.2f} {-rr*.39:.2f} {-rr*.02:.2f} {-rr*.32:.2f} {rr*.64:.2f} {rr*.22:.2f} {rr*.26:.2f} {-rr*.33:.2f} {rr*.5:.2f} {rr*.49:.2f} {-rr*.35:.2f} {rr*.43:.2f} {rr*.05:.2f} {rr*.39:.2f} {-rr*.48:.2f} {rr*.25:.2f} {-rr*.24:.2f} {rr*.34:.2f} {-rr*.45:.2f} {-rr*.35:.2f} {-rr*.36:.2f} -.07Z','#fffbd4','none',extra=f'opacity="{1 if f<3 else .50}"')
    # individually animated sharp flying sparks / debris within the 16x16 frame
    for i in range(15):
        t=rng.random()*math.tau; r=rng.uniform(5.3,7.55)*size
        xx=cx+r*math.cos(t);yy=cy+r*math.sin(t)
        xx=max(.2,min(15.8,xx));yy=max(.2,min(15.8,yy))
        l=rng.uniform(.26,.76)*size
        dx=l*math.cos(t);dy=l*math.sin(t)
        x0=max(.08,min(15.92,xx-dx));y0=max(.08,min(15.92,yy-dy))
        if i%5==0 and f>0:a+=poly(f'{xx:.2f},{yy:.2f} {x0:.2f},{y0:.2f} {max(.1,min(15.9,xx+.17)):.2f},{max(.1,min(15.9,yy-.19)):.2f}','#da753c','#63352f',.075,extra=f'opacity="{.83 if f<4 else .52}"')
        else:a+=line(f'M{x0:.3f} {y0:.3f} L{xx:.3f} {yy:.3f}','#ffe285' if f<3 else '#e88a3e',rng.uniform(.06,.17),extra=f'opacity="{1 if f<3 else .85 if f==3 else .50 if f==4 else .28}"')
    return a,D
def ground():
    D=grad('soil',[('0%','#2c813b'),('24%','#146e28'),('61%','#17532f'),('100%','#1a4730')],x2='0%')+grad('grass',[('0%','#6cce5b'),('35%','#3cc83c'),('90%','#257d38'),('100%','#1a5c38')],x2='0%')
    a=rect(0,0,64,13,'url(#soil)','none')
    rng=random.Random(79)
    # slightly chaotic but periodic soil cross-section, with discontinuity avoided on wrap
    for y,col,ww in [(2.7,'#39864a',.22),(5.9,'#225d3c',.35),(9.4,'#0e482e',.42),(11.7,'#2a613e',.3)]:
        a+=line(f'M0 {y} Q8 {y-.55} 16 {y} T32 {y} T48 {y} T64 {y}',col,ww,extra='opacity=".65"')
    for i in range(136):
        x=rng.uniform(0,64);y=rng.uniform(1.1,13);w=rng.uniform(.16,.69);h=rng.uniform(.09,.36)
        c=rng.choice(['#30804a','#27633c','#164f36','#1d5936','#376c45'])
        for dx in [-64,0,64]:
            a+=poly(f'{x+dx-w:.3f},{y:.3f} {x+dx-.18*w:.3f},{y-h:.3f} {x+dx+w:.3f},{y-h*.3:.3f} {x+dx+w*.53:.3f},{y+h*.66:.3f}',c,'none',extra='opacity=".72"')
    a+=path('M0 0 H64 V1.33 Q56 1.7 48 1.33 T32 1.33 T16 1.33 T0 1.33Z','url(#grass)','none')
    a+=line('M0 .17 H64','#7adb62',.13)
    # low rough surface chips, occasional sparse spiky grass; no patterns crossing tile seam
    for i in range(43):
        x=rng.uniform(1,63);y=rng.uniform(.3,1.24);l=rng.uniform(.10,.67)
        a+=line(f'M{x:.3f} {y:.3f} h{l:.3f}',rng.choice(['#6db954','#297b39','#86d368','#1f6c39']),.075)
    for x in [2.1,5.5,10.9,14.8,20.1,24.45,28.1,34.8,39.1,43.1,48.85,54.2,60.75]:
        q=rng.uniform(.8,1.65)
        for j in range(7):
            dx=rng.uniform(-.85,.85);hh=rng.uniform(.18,1)*q;l=rng.uniform(.25,.80);col=rng.choice(['#3cc83c','#5db94b','#337f39','#82d15e'])
            a+=poly(f'{x+dx-.08:.3f},.16 {x+dx+l*.7:.3f},{-hh:.3f} {x+dx+.12:.3f},.20',col,'#195a37',.045)
        a+=line(f'M{x-.53:.2f} .23 h.93','#8ad86a',.11)
    return a,D
def tank_chassis(f):
    D=grad('armor',[('0%','#bafc86'),('22%','#81d755'),('52%','#4bab42'),('100%','#286d38')])+grad('upper',[('0%','#c2f996'),('40%','#8bd75a'),('100%','#478940')])+grad('track',[('0%','#a9b9bc'),('48%','#67747b'),('100%','#314550')])+grad('wheel',[('0%','#d5dec9'),('40%','#91ad88'),('100%','#506c56')])+grad('barrel',[('0%','#eff6e8'),('32%','#bfd2b6'),('71%','#7b9b83'),('100%','#4e6e70')])
    a=''
    track='M.17 7.39 L.98 6.20 2.15 5.94 H23.94 L25.38 6.31 25.83 7.33 25.72 8.67 24.63 9.85 H1.93 L.59 9.27 .13 8.55Z'
    a+=path(track,'url(#track)',O,.17)
    a+=path('M1.2 7.14 L2.10 6.73 H24.18 L24.99 7.30 24.96 8.35 24.23 9.25 H1.96 L.88 8.60 .86 7.61Z','#1b3039','#88958e',.10)
    # alternating moving tread blocks
    for j in range(24):
        x=.62+j*1.03+f*.343
        if x>25.1:continue
        shoe=f'M{x:.3f} 6.22 l.73 .01 .13 .41 -.85 .07 Z'
        a+=path(shoe,'#626d6c','#1d3137',.07)
        shoe=f'M{x:.3f} 9.42 l.79 -.03 -.09 .38 -.77 .03Z'
        a+=path(shoe,'#687371','#27383f',.075)
        a+=line(f'M{x+.12:.3f} 9.49 h.28','#9aa599',.055)
    for x,r in [(2.13,.87),(5.41,1.04),(8.97,1.04),(12.53,1.04),(16.1,1.04),(19.66,1.04),(23.1,.87)]:
        a+=circ(x,8.12,r,'url(#wheel)',O,.14)
        a+=circ(x,8.12,r*.68,'#526759','#a9b7a7',.085)
        a+=circ(x,8.12,r*.34,'#839387',O,.095)
        for j in range(3):
            t=j*math.tau/3+f*math.tau/9
            a+=circ(x+r*.49*math.cos(t),8.12+r*.49*math.sin(t),.078,'#243e3c','none')
        a+=line(f'M{x-r*.75:.2f} 7.93 Q{x-r*.56:.2f} 7.35 {x-r*.13:.2f} 7.28','#d8d9c6',.085)
    hull='M1.05 6.57 L2.13 4.72 4.32 3.75 21.76 3.75 23.71 4.19 25.12 5.25 25.05 6.51 23.88 7.14 H2.17Z'
    a+=path(hull,'url(#armor)',O,.18)
    a+=poly('2.12,4.72 4.31,3.75 21.75,3.75 23.70,4.19 25.11,5.25 3.20,5.12','url(#upper)',O,.11)
    a+=poly('1.04,6.57 2.81,6.21 23.96,6.23 25.06,6.51 23.89,7.14 2.17,7.14','#327b3b',O,.08)
    # camouflaged armor panels, hard cuts confined to angled hull
    c=''
    for pts,col in [('2.1,4.40 4.8,3.73 6.7,4.18 5.8,5.35 3.4,5.65 3.0,6.5 1.2,6.3','#4a9b39'),('8.5,3.76 11.6,3.76 13.8,4.78 14.1,5.86 12.0,6.23 10.2,5.37 8.6,5.11','#a0ed64'),('15.1,4.02 19.4,3.75 20.7,5.18 19.04,5.42 18.4,6.26 15.9,6.64 16.5,5.41','#388a39'),('21.0,4.05 22.6,4.12 24.67,5.19 23.61,5.59 22.4,5.04','#c0f388')]:
        c+=poly(pts,col,'none',extra='opacity=".82"')
    a+=clipped('hullcam',hull,c)
    a+=line('M4.41 3.93 H21.73 L23.49 4.35 24.63 5.25 M2.27 4.8 L3.33 5.19 H24.53','#dcffa8',.11)
    # armor applique panels
    for x in [7.12,11.0,14.88,18.76]:
        a+=poly(f'{x},5.23 {x+3.45},5.23 {x+3.26},6.04 {x+.12},6.04','#64b74d','#2d583f',.09)
        a+=line(f'M{x+.13} 5.33 H{x+3.31}','#b6f181',.08)
        a+=bolt(x+.18,5.84,.095);a+=bolt(x+3.15,5.84,.095)
    a+=vents(3.83,5.33,4,.45,.62,.05)
    a+=path('M22.39 5.34 L23.97 5.44 24.51 6.01 22.54 5.96Z','#425945',O,.10)
    a+=rect(23.5,5.50,.72,.34,'#d9ce84',O,.075,.07)
    a+=line('M23.61 5.56 h.45','#fff8ce',.07)
    turret='M7.78 3.53 L8.76 1.46 10.64 .36 13.69 .15 15.62 .77 16.74 1.75 17.09 2.95 16.18 3.65 9.31 3.66Z'
    a+=path(turret,'url(#armor)',O,.18)
    a+=poly('8.75,1.46 10.64,.36 13.69,.15 15.62,.77 16.35,1.36 13.48,1.14 10.66,1.61','url(#upper)',O,.10)
    a+=poly('8.05,3.47 9.3,2.91 15.35,2.88 16.94,2.95 16.18,3.65 9.31,3.66','#367e3b','none')
    a+=poly('9.1,1.84 11.34,1.57 12.16,1.94 11.0,2.82 8.55,2.67','#388b38','none')
    a+=poly('13.1,1.43 15.2,1.4 16.25,2.03 15.7,2.71 13.63,2.59','#9ad866','none')
    a+=poly('9.03,1.82 15.18,1.56 16.26,2.10 15.14,2.76 9.45,2.93 8.80,2.64','none','#263f36',.10)
    a+=line('M9.14 1.98 L15.02 1.72 15.89 2.09','#c5fe91',.085)
    a+=rect(10.82,.12,1.75,.43,'#82bb57',O,.1,.065)
    a+=rect(12.65,.02,.92,.30,'#81b664',O,.08,.05)
    a+=rect(10.33,.82,1.19,.41,'#182f39',O,.1,.05)
    a+=line('M10.48 .9 H11.42','#b4d8cc',.08)
    for x,y in [(9.61,1.53),(10.15,2.71),(12.98,2.68),(14.76,2.39),(16.15,1.38),(16.15,2.43)]:a+=bolt(x,y,.104)
    return a,D

def linear_user(id,coords,stops):
    x0,y0,x1,y1=coords
    return f'<linearGradient id="{id}" gradientUnits="userSpaceOnUse" x1="{x0}" y1="{y0}" x2="{x1}" y2="{y1}">'+''.join(f'<stop offset="{a}" stop-color="{b}"/>' for a,b in stops)+'</linearGradient>'
def glow(id,c):
    return f'<radialGradient id="{id}"><stop offset="0%" stop-color="{c}" stop-opacity=".75"/><stop offset="45%" stop-color="{c}" stop-opacity=".33"/><stop offset="100%" stop-color="{c}" stop-opacity="0"/></radialGradient>'
def fire_defs():
    return grad('fire',[('0%','#fff9c4'),('35%','#ffcf3b'),('63%','#ff7e1c'),('100%','#d4451a')],x2='100%',y2='0%')
def rotpoly(cx,cy,ang,pts,color,st=O,sw=.12,extra=''):
    c,s=math.cos(ang),math.sin(ang)
    return poly(' '.join(f'{cx+c*x-s*y:.4f},{cy+s*x+c*y:.4f}' for x,y in pts),color,st,sw,extra)
def rotline(cx,cy,ang,pts,color,sw=.10):
    c,s=math.cos(ang),math.sin(ang)
    p=[(cx+c*x-s*y,cy+s*x+c*y) for x,y in pts]
    return line('M'+' L'.join(f'{x:.4f} {y:.4f}' for x,y in p),color,sw)
def ship_exhaust(f):
    tip=[-1.05,-1.78,-.52][f]
    D=linear_user('plume',(4,1.3,-1.8,1.3),[('0%','#ffffe3'),('37%','#ffce35'),('64%','#ff8322'),('100%','#e44323')])
    a=path(f'M4 .72 L2.58 .55 1.23 .77 {tip:.2f} 1.31 1.35 1.91 2.75 2.12 4 1.89Z','url(#plume)','#bc3b18',.13)
    a+=poly(f'4,.95 2.71,.86 {tip+.83:.2f},1.31 2.67,1.72 4,1.67','#ffde56','none')
    a+=poly('4,1.11 2.31,1.13 1.75,1.31 2.38,1.48 4,1.49','#fffddd','none')
    return a,D

def ship_bay_doors(f):
    if f==0:return '',''
    depth=[0,1.25,2.48,3.53][f]; x=[0,.22,.57,.96][f]
    a=rect(.58,.02,6.84,.9,'#263648',O,.11,.13)
    if f>=2:a+=path('M2.45 .22 Q4 -.02 5.55 .22 L5.87 .58 5.20 .97 2.80 .97 2.13 .58Z','#8799ab',O,.09)
    for root,sgn in [(1,1),(7,-1)]:
        a+=poly(f'{root-.45:.2f},.1 {root+.45:.2f},.1 {root+sgn*x+.47:.2f},{depth:.2f} {root+sgn*x-.47:.2f},{depth:.2f}','#a8c2d2',O,.15)
        a+=line(f'M{root-.30:.2f} .22 L{root+sgn*x-.30:.2f} {depth-.16:.2f}','#29cfe9',.18)
    return a,''

def shield(f):
    phase=f%4; weak=f>=4; opacity=.52 if weak else .93
    D=grad('shield',[('0%','#d4ffff'),('24%','#58ffff'),('70%','#18bde5'),('100%','#2369dd')])
    a=ellipse(14,8,13.18,7.22,'none','#1384ac',1.32,extra=f'opacity="{.14 if weak else .27}"')
    a+=ellipse(14,8,13.14,7.19,'none','url(#shield)',.24 if weak else .37,extra=f'opacity="{opacity}"')
    a+=ellipse(14,8,12.66,6.78,'none','#a2f9ff',.095,extra=f'opacity="{.25 if weak else .60}"')
    for k in range(6):
        t=(k*math.tau/6+phase*.22)
        if weak and k%2:continue
        d=.16 if weak else .24
        a+=path(f'M{14+13.18*math.cos(t-d):.2f} {8+7.22*math.sin(t-d):.2f} A13.18 7.22 0 0 1 {14+13.18*math.cos(t+d):.2f} {8+7.22*math.sin(t+d):.2f}','none','#dcffff',.22 if weak else .35,extra=f'opacity="{opacity}"')
    return a,D

def spare_ship_icon():
    a=poly('.16,1.5 .45,.16 1.48,.16 2.35,1.55 4.19,1.45 4.82,.97 5.77,.97 6.42,1.76 7.84,2.20 7.84,2.86 6.24,3.35 4.20,3.35 3.83,3.84 2.61,3.84 2.35,3.37 .16,2.82','#dceaf1',O,.14)
    a+=rect(.2,1.55,2.63,.67,'#4ddaf2',O,.085,.05)
    a+=poly('4.63,1.72 5.0,1.14 5.69,1.14 6.10,1.86 5.73,2.02 4.68,2.0','#24d5ee',O,.09)
    a+=poly('6.29,2.24 7.79,2.30 7.79,2.64 6.43,2.76','#20b9da','none')
    return a,''

def gun_round():
    D=linear_user('round',(-.8,.5,6.79,.5),[('0%','#e48013'),('32%','#ffc744'),('90%','#ffffd4'),('100%','#ffffff')])+glow('g','#ffd552')
    a=ellipse(3,.5,3.81,1.16,'url(#g)','none',extra='opacity=".66"')
    a+=path('M-.54 .5 L.7 .04 5.51 .02 6.53 .5 5.51 .98 .7 .96Z','url(#round)','#a97420',.085)
    a+=path('M1.15 .34 L5.7 .33 6.27 .5 5.7 .64 1.15 .65Z','#fffdd4','none')
    return a,D

def bomb(f):
    theta=f*math.pi/14;cx=cy=2
    D=linear_user('body',(-1.5,-1.5,5.4,5.4),[('0%','#f9faf6'),('30%','#d6e7ed'),('64%','#849bab'),('100%','#53697d')])
    a=rotpoly(cx,cy,theta,[(-2.94,-1.55),(-1.42,-.77),(-1.30,.76),(-2.94,1.55),(-3.28,1.45),(-2.65,0),(-3.28,-1.45)],'#dd9e38',O,.16)
    a+=rotpoly(cx,cy,theta,[(-2.36,-.44),(-1.40,-1.14),(1.42,-1.14),(2.80,-.74),(3.18,0),(2.80,.74),(1.42,1.14),(-1.40,1.14),(-2.36,.44)],'url(#body)',O,.15)
    a+=rotpoly(cx,cy,theta,[(1.48,-1.0),(2.81,-.67),(3.05,0),(2.81,.67),(1.48,1.0)],'#f3aa27',O,.09)
    for u in [-1.45,1.12]:
        a+=rotpoly(cx,cy,theta,[(u,-1.05),(u+.29,-1.05),(u+.29,1.05),(u,1.05)],'#627d8d','none')
    # highlight chosen from world-space light direction, not a rotated highlight.
    nx,ny=-math.sin(theta),math.cos(theta); side=-1 if nx*(-.65)+ny*(-.76)<0 else 1
    a+=rotline(cx,cy,theta,[(-1.25,.79*side),(.75,.79*side)],'#f2ffff',.16)
    return a,D

def falling_package():
    D=grad('crate',[('0%','#eab965'),('44%','#b77a35'),('100%','#795025')])
    a=path('M.14 .12 H4.86 V2.87 H.14Z','url(#crate)',O,.14)
    a+=rect(.18,.18,4.64,.37,'#e4b877',O,.075)
    a+=rect(.18,2.40,4.64,.40,'#88602f',O,.075)
    for x in [1.0,3.42]:
        a+=rect(x,.14,.49,2.72,'#ffe45f','#96662a',.09)
        a+=line(f'M{x+.09} .24 v2.48','#fff2a1',.095)
    a+=line('M.33 .81 H4.67 M.33 2.06 H4.67','#805425',.075)
    return a,D

def supply_plane(f):
    D=grad('purple',[('0%','#faf0ff'),('25%','#de9bff'),('56%','#b669e8'),('100%','#7042af')])+grad('wing',[('0%','#d3a3ff'),('48%','#a57ddc'),('100%','#674eaf')])+grad('glass',[('0%','#d2ffff'),('45%','#57dff2'),('100%','#26789c')])
    a=poly('18.65,2.55 20.17,.12 21.55,.12 22.75,2.77','url(#wing)',O,.17)
    a+=poly('20.23,.37 21.47,.32 21.92,1.12 19.79,1.12','#be85f7',O,.09)
    a+=path('M.14 2.65 Q.52 1.91 2.11 1.53 L4.05 1.08 9.10 .70 15.38 .78 18.88 1.41 20.91 2.02 23.87 2.57 23.87 3.03 21.48 3.61 18.40 4.19 6.74 4.33 3.02 4.03 .17 3.25Z','url(#purple)',O,.18)
    a+=poly('.28,3.08 4.15,3.57 18.41,3.62 22.83,3.06 23.87,2.90 23.87,3.03 21.48,3.61 18.40,4.19 6.74,4.33 3.02,4.03','#7750bd','none')
    a+=path('M.55 2.52 L1.31 1.99 3.61 1.27 4.55 1.29 4.12 2.23 2.34 2.70 1.06 2.82Z','url(#glass)',O,.12)
    a+=line('M1.23 2.30 L2.65 1.80 3.80 1.48','#d6ffff',.12)
    a+=line('M2.13 1.79 L2.40 2.65 M3.18 1.50 L3.34 2.41','#27537d',.13)
    a+=poly('5.08,2.63 9.22,2.30 15.54,2.48 18.31,3.09 15.24,3.55 8.83,3.43 4.68,3.13','url(#wing)',O,.14)
    a+=line('M5.31 2.77 L9.19 2.45 15.52 2.65 17.37 3.02','#f7daff',.14)
    for x in [5.4,7.5,9.6,11.7,13.8,15.9]:
        a+=rect(x,1.27,1.0,.61,'url(#glass)',O,.11,.13)
        a+=line(f'M{x+.15} 1.41 h.60','#dcffff',.09)
    # Supply emblem: cyan-white cross on violet plate.
    a+=rect(19.18,2.46,1.48,1.08,'#744bb1',O,.09,.08)
    a+=rect(19.72,2.55,.39,.91,'#ecffff','none',rx=.025)
    a+=rect(19.44,2.80,.95,.39,'#ecffff','none',rx=.025)
    for x in [6.18,14.22]:
        a+=path(f'M{x} 3.0 L{x+1.70} 2.96 {x+2.20} 3.47 {x+1.86} 4.56 {x+.59} 4.82 {x-.05} 4.40Z','url(#wing)',O,.16)
        a+=line(f'M{x+.31} 3.22 L{x+1.47} 3.20','#dbbfff',.11)
        a+=ellipse(x-.13,3.85,.22,.44,'#3f4b73',O,.09)
        if f==0:a+=line(f'M{x-.29} 2.12 L{x-.29} 5.56','#bfd5f1',.20,extra='opacity=".85"')
        else:a+=ellipse(x-.28,3.85,.23,1.63,'#c4d9f3','none',extra='opacity=".42"')
        a+=ellipse(x-.17,3.85,.24,.26,'#d4e5f7',O,.10)
    return a,D

def balloon(f):
    D=grad('red',[('0%','#ff9f75'),('40%','#ed593d'),('100%','#b82429')])+grad('yellow',[('0%','#fffcb3'),('45%','#ffdc43'),('100%','#e39022')])+grad('basket',[('0%','#e3b076'),('100%','#8d552c')])
    a=path('M4.5 .13 Q.31 .26 .15 3.79 Q.16 6.06 2.34 8.35 L3.36 8.79 H5.64 L6.66 8.35 Q8.82 6.06 8.85 3.79 Q8.67 .26 4.5 .13Z','url(#red)',O,.17)
    a+=path('M4.5 .17 Q2.41 .45 2.24 3.86 Q2.14 6.11 3.66 8.73 H5.32 Q6.86 6.11 6.76 3.86 Q6.61 .45 4.5 .17Z','url(#yellow)','#ab6630',.11)
    a+=line('M2.45 .93 Q1.53 2.15 1.49 3.99 Q1.55 5.64 2.33 6.72','#ffc6a0',.18)
    a+=line('M4.53 .34 Q3.50 1.41 3.43 3.61','#fff9c1',.19)
    a+=rect(3.1,8.40,2.8,.43,'#6b4240',O,.11,.08)
    a+=line('M3.22 8.81 L3.42 10.38 M5.78 8.81 L5.58 10.38','#ddd0b6',.15)
    if f==1:a+=path('M4.08 9.8 L3.79 9.29 4.5 8.33 4.94 9.16 4.83 9.8Z','#ff9f24','#bb4f1a',.09)+path('M4.33 9.73 L4.30 9.29 4.55 8.75 4.68 9.73Z','#fff6b1','none')
    a+=path('M2.94 10.21 H6.06 L5.80 11.87 H3.20Z','url(#basket)',O,.16)
    a+=rect(3.00,10.32,3.0,.35,'#eac584',O,.08)
    a+=line('M3.30 11.15 H5.72','#9b6c37',.11)
    return a,D

def crate_parachute():
    D=grad('white',[('0%','#ffffff'),('53%','#f2f4fa'),('100%','#aebed0')])+grad('red',[('0%','#ff956d'),('51%','#ff5b52'),('100%','#b33136')])
    a=path('M.13 3.29 Q.47 .32 5.50 .14 Q10.52 .32 10.87 3.29 L10.87 4.1 Q9.56 3.60 8.43 4.14 Q7.21 3.62 5.52 4.13 Q3.72 3.62 2.48 4.13 Q1.37 3.60 .13 4.1Z','url(#white)',O,.17)
    for k in [-1,1]:
        a+=path(f'M5.5 .15 Q{5.5+k*2.59:.2f} .37 {5.5+k*3.1:.2f} 3.96 L{5.5+k*1.20:.2f} 3.98 Q{5.5+k*.80:.2f} .65 5.5 .15Z','url(#red)','#bd4140',.08)
    a+=line('M.6 3.04 Q3.0 1.02 5.5 .44','#ffffff',.12)
    a+=line('M.20 4.04 L3.06 8.27 M2.46 4.05 L4.12 8.22 M5.50 4.10 L5.50 8.17 M8.46 4.05 L6.92 8.23 M10.80 4.04 L7.94 8.27','#d8e5eb',.14)
    b,d=falling_package(); a+=group(b,'transform="translate(3 8)"')
    return a,D+d

def enemy_bullet():
    D=glow('halo','#f529d5')
    a=ellipse(2,.5,2.76,1.10,'url(#halo)','none')
    a+=path('M-.50 .5 L.45 .06 3.49 .06 4.52 .5 3.49 .94 .45 .94Z','#ff31b9','#a61b91',.1)
    a+=path('M.15 .5 L.90 .31 3.52 .31 4.04 .50 3.52 .69 .90 .69Z','#ffc4f0','none')
    return a,D

def flak(f):
    D=glow('fire','#ff5e50')
    a=ellipse(1,1,1.83,1.83,'url(#fire)','none')
    pts=[]
    for j in range(16):
        t=j*math.tau/16+(f*.23); r=([1.55,1.83][f] if j%2==0 else .63)
        pts.append(f'{1+r*math.cos(t):.3f},{1+r*math.sin(t):.3f}')
    a+=poly(' '.join(pts),'#ff4b42','#9d2e33',.10)
    a+=circ(1,1,.73,'#ffac74','none')+circ(1,1,.46,'#fffdf7','none')
    return a,D

def guided_missile(f):
    theta=f*math.tau/16;cx=cy=1.5
    D=linear_user('metal',(-1,-1,4.4,4.4),[('0%','#ffffff'),('35%','#d6e2e8'),('70%','#839bad'),('100%','#415c76')])
    a=rotpoly(cx,cy,theta,[(-2.55,-1.13),(-1.35,-.52),(-1.35,.52),(-2.55,1.13),(-2.73,.98),(-2.28,0),(-2.73,-.98)],'#718ca3',O,.13)
    a+=rotpoly(cx,cy,theta,[(-2.33,-.38),(-1.72,-.68),(1.32,-.68),(2.68,0),(1.32,.68),(-1.72,.68),(-2.33,.38)],'url(#metal)',O,.13)
    a+=rotpoly(cx,cy,theta,[(1.25,-.63),(2.51,0),(1.25,.63)],'#ff4c4a','#9e3640',.08)
    a+=rotpoly(cx,cy,theta,[(-1.57,-.62),(-1.24,-.62),(-1.24,.62),(-1.57,.62)],'#4c677e','none')
    nx,ny=-math.sin(theta),math.cos(theta); side=-1 if nx*(-.65)+ny*(-.76)<0 else 1
    a+=rotline(cx,cy,theta,[(-1.17,.43*side),(.94,.43*side)],'#f2ffff',.12)
    return a,D

def guided_missile_flame(f):
    theta=(f%16)*math.tau/16; variant=f//16;tip=-6.2 if variant==0 else -5.54
    a=rotpoly(1.5,1.5,theta,[(-2.18,-.40),(-3.03,-.65),(-4.3,-.40),(tip,0),(-4.00,.46),(-3.12,.61),(-2.18,.40)],'#ff6b25','#ae381e',.10)
    a+=rotpoly(1.5,1.5,theta,[(-2.18,-.34),(-3.08,-.41),(tip+.70,0),(-3.08,.40),(-2.18,.34)],'#ffc43c','none')
    a+=rotpoly(1.5,1.5,theta,[(-2.18,-.20),(-3.53,0),(-2.18,.20)],'#fffde1','none')
    return a,''

def rocket_body(w,h,big=False,damage=0):
    mid=w/2; bodyw=3.48 if big else 2.45;left=mid-bodyw/2;right=mid+bodyw/2
    D=grad('rocket',[('0%','#ffffff'),('30%','#dceaf1'),('62%','#9eb6c7'),('100%','#59738d')],x2='100%',y2='0%')+grad('cone',[('0%','#ffad8c'),('45%','#f34d43'),('100%','#a52e3b')],x2='100%',y2='12%')+grad('fin',[('0%','#dae7ec'),('100%','#7893a8')])
    y=h-6.4 if big else h-5.7
    a=poly(f'{left:.2f},{y:.2f} .16,{h-2.20:.2f} .16,{h-.17:.2f} {left:.2f},{h-.17:.2f}','url(#fin)',O,.16)
    a+=poly(f'{right:.2f},{y:.2f} {w-.16:.2f},{h-2.20:.2f} {w-.16:.2f},{h-.17:.2f} {right:.2f},{h-.17:.2f}','url(#fin)',O,.16)
    a+=path(f'M{mid:.2f} .13 Q{right+.06:.2f} 1.32 {right:.2f} 4.40 V{h-1.20:.2f} L{right-.27:.2f} {h-.24:.2f} H{left+.27:.2f} L{left:.2f} {h-1.20:.2f} V4.40 Q{left-.06:.2f} 1.32 {mid:.2f} .13Z','url(#rocket)',O,.17)
    a+=path(f'M{mid:.2f} .13 Q{right+.06:.2f} 1.32 {right:.2f} 4.40 H{left:.2f} Q{left-.06:.2f} 1.32 {mid:.2f} .13Z','url(#cone)',O,.12)
    a+=line(f'M{mid-.15:.2f} .56 Q{left+.25:.2f} 1.80 {left+.25:.2f} 4.0','#ffd2b2',.17)
    for yy in range(8,int(h-5),7):
        a+=rect(left+.06,yy,bodyw-.12,1.12,'#fbd64e' if big else '#59a4f2',O,.085)
    a+=line(f'M{left+.31:.2f} 4.68 V{h-1.55:.2f}','#f7ffff',.17)
    a+=rect(left+.11,h-1.28,bodyw-.22,1.11,'#536879',O,.13,.09)
    a+=rect(left+.40,h-.85,bodyw-.80,.55,'#26394c',O,.08,.045)
    if damage:
        a+=path(f'M{left+.20:.2f} {h*.42:.2f} L{mid-.15:.2f} {h*.35:.2f} {right-.10:.2f} {h*.41:.2f} {mid+.34:.2f} {h*.48:.2f} {left+.25:.2f} {h*.48:.2f}Z','#544d51','#713939',.13)
        a+=line(f'M{mid:.2f} {h*.39:.2f} l-.41 1.17 .82 .61 -.27 1.18','#e18b49',.16)
        a+=path(f'M{right-.15:.2f} {h*.61:.2f} L{mid:.2f} {h*.56:.2f} {left+.42:.2f} {h*.63:.2f} {mid+.14:.2f} {h*.68:.2f}Z','#5e5557','none')
    return a,D
def icbm():return rocket_body(7,24)
def big_icbm(f):return rocket_body(11,36,True,f)
def icbm_flame(f):
    tip=[11.2,10.2,11.7][f]
    D=linear_user('flame',(3.5,0,3.5,12),[('0%','#ffffdf'),('26%','#ffde42'),('57%','#ff9829'),('100%','#dc4825')])
    a=path(f'M1.49 .03 L5.51 .03 6.57 2.06 5.75 4.04 6.60 5.39 4.90 6.73 3.5 {tip:.2f} 2.08 7.15 .60 5.45 1.17 3.99 .42 2.03Z','url(#flame)','#a53f24',.16)
    a+=path(f'M2.23 .07 H4.77 L5.05 3.39 3.5 {tip-2.25:.2f} 1.95 3.39Z','#ffd444','none')
    a+=path('M2.86 .04 H4.14 L4.20 2.42 3.5 5.80 2.80 2.42Z','#fffde0','none')
    return a,D

def cactus():
    D=grad('cactus',[('0%','#c0f973'),('36%','#62c74a'),('75%','#379445'),('100%','#1c6341')],x2='100%',y2='35%')
    a=path('M2.56 8.89 V5.97 H1.50 Q.13 5.97 .13 4.69 V3.13 Q.13 2.62 .73 2.62 Q1.39 2.62 1.39 3.20 V4.57 H2.56 V1.14 Q2.56 .14 3.5 .14 Q4.47 .14 4.47 1.14 V3.93 H5.62 V1.88 Q5.62 1.25 6.23 1.25 Q6.87 1.25 6.87 1.88 V4.07 Q6.87 5.23 5.67 5.23 H4.47 V8.89Z','url(#cactus)',O,.17)
    a+=line('M3.0 1.22 V8.55 M.52 3.27 V4.9 Q.52 5.48 1.04 5.48 H2.56 M5.98 1.96 V4.18 Q5.98 4.76 5.45 4.76','#d5fb8f',.15)
    for x,y in [(2.86,2.4),(4.11,3.2),(3.01,6.2),(4.07,7.12),(.96,4.2),(6.45,2.78)]:a+=line(f'M{x:.2f} {y:.2f} l-.22 -.15','#d9f79e',.11)
    return a,D

def tower():
    D=grad('steel',[('0%','#f1f6ff'),('100%','#8392aa')])+grad('red',[('0%','#ff9b81'),('100%','#c73d40')])
    a=rect(.11,32.83,6.78,1.05,'#76879b',O,.17,.08)
    a+=rect(2.88,.10,1.24,.85,'#b5c7d3',O,.10,.08)+circ(3.5,.51,.32,'#ff5e50','#a82c3a',.08)
    a+=rect(3.26,1.0,.48,1.75,'#cadae5',O,.09)
    # alternating colored, tapered truss sections
    for j in range(5):
        ya=2.5+j*6.05;yb=min(33.1,ya+6.05)
        wa=1.25+j*.39;wb=1.25+(j+1)*.39;c='url(#red)' if j%2==0 else 'url(#steel)'
        for sg in [-1,1]:
            xa=3.5+sg*wa;xb=3.5+sg*wb
            a+=poly(f'{xa-.19:.3f},{ya:.2f} {xa+.19:.3f},{ya:.2f} {xb+.22:.3f},{yb:.2f} {xb-.22:.3f},{yb:.2f}',c,O,.11)
        a+=poly(f'{3.5-wa-.10:.2f},{ya:.2f} {3.5+wa+.10:.2f},{ya:.2f} {3.5+wa+.10:.2f},{ya+.38:.2f} {3.5-wa-.10:.2f},{ya+.38:.2f}',c,O,.09)
        a+=line(f'M{3.5-wa:.2f} {ya+.40:.2f} L{3.5+wb:.2f} {yb-.15:.2f} M{3.5+wa:.2f} {ya+.4:.2f} L{3.5-wb:.2f} {yb-.15:.2f}','#2e475c',.44)
        a+=line(f'M{3.5-wa:.2f} {ya+.40:.2f} L{3.5+wb:.2f} {yb-.15:.2f} M{3.5+wa:.2f} {ya+.4:.2f} L{3.5-wb:.2f} {yb-.15:.2f}', '#e46760' if j%2==0 else '#b8c9da',.24)
    # low platform meets left/right extent
    a+=rect(.15,32.74,6.70,.45,'#b9c9d6',O,.11)
    return a,D

def radar(f):
    D=grad('metal',[('0%','#f1f9ff'),('45%','#adc5da'),('100%','#647d98')])+grad('dish',[('0%','#b5e7f5'),('48%','#7fa4c6'),('100%','#4b688c')])
    a=path('M.16 10.86 V9.78 L1.12 9.20 H11.88 L12.84 9.78 V10.86Z','#71889f',O,.17)
    a+=path('M4.28 9.20 L4.78 6.48 H8.22 L8.72 9.20Z','url(#metal)',O,.14)
    a+=rect(3.92,8.55,5.16,.63,'#586f89',O,.1,.07)
    # Four angular profiles sweeping back and forth; dish broad, never changes anchor
    # Elevation and rotation expressed as side silhouette.
    angle=[30,13,-30,-12][f]*math.pi/180
    cx,cy=6.5,(5.13 if f in (0,2) else 4.77)
    # dish spans box; top edge remains within one unit (mast feed in upper range)
    a+=rotpoly(cx,cy,angle,[(-5.22,-2.76),(-4.0,-1.68),(-2.2,-.98),(0,-.74),(2.2,-.98),(4.0,-1.68),(5.22,-2.76),(4.79,-.37),(3.41,1.28),(1.57,2.12),(-1.57,2.12),(-3.41,1.28),(-4.79,-.37)],'url(#dish)',O,.16)
    a+=rotline(cx,cy,angle,[(-5.17,-2.71),(-3.88,-1.58),(-2.0,-.98),(0,-.74),(2.0,-.98),(3.88,-1.58),(5.17,-2.71)],'#e2fcff',.18)
    for x in [-3.2,0,3.2]:
        a+=rotline(cx,cy,angle,[(x,-1.38 if x else -.80),(x*.57,1.71)],'#466985',.12)
    a+=rotline(cx,cy,angle,[(0,.65),(0,-3.55)],'#e8f3ef',.23)
    x=cx+math.sin(angle)*3.58;y=cy-math.cos(angle)*3.58
    a+=circ(x,y,.31,'#ff6f59','#993946',.085)
    # Thin bright horizontal base cap gives exact silhouette width.
    a+=rect(.15,10.01,12.70,.26,'#c3d4e1',O,.06)
    return a,D

def launch_pad():
    D=grad('pad',[('0%','#d9e1e7'),('100%','#65788e')])
    a=path('M.14 .14 H18.86 V1.86 H.14Z','url(#pad)',O,.15)
    a+=rect(.19,.42,18.62,.28,'#edf6f5','none')
    for x in range(1,18,2):a+=poly(f'{x},.9 {x+.57},.9 {x+.12},1.72 {x-.45},1.72','#ffcd49','none')
    return a,D

def hq(f):
    D=grad('concrete',[('0%','#eaf0f4'),('40%','#b6c7d6'),('100%','#7288a2')])+grad('roof',[('0%','#e8f1f6'),('100%','#899db4')])+grad('window',[('0%','#fffcc4'),('55%','#ffe054'),('100%','#c6922a')])
    a=rect(.13,11.03,29.74,.85,'#788ba3',O,.17)
    a+=path('M2.01 10.99 V4.93 H5.25 L7.71 2.89 H22.29 L24.75 4.93 H27.99 V10.99Z','url(#concrete)',O,.17)
    a+=path('M1.16 4.94 L6.94 2.54 H23.06 L28.84 4.94 V5.46 H1.16Z','url(#roof)',O,.16)
    a+=rect(2.13,5.5,25.74,.39,'#637e99','none')
    a+=line('M2.13 6.02 H27.80 M2.13 8.63 H27.80','#dceaf0',.15)
    for y,xs in [(3.56,[9.0,12.4,15.8,19.2]),(6.37,[3.4,6.0,8.6,11.2,13.8,16.4,19.0,21.6,24.2]),(9.05,[3.4,6.0,8.6,19.0,21.6,24.2])]:
        for x in xs:
            col='#445261' if (f==1 and x>=20 and y>5) or (f==2 and (x>=18 or x<7)) else 'url(#window)'
            a+=rect(x,y,1.61,1.40,col,O,.11,.08)
            if col.startswith('url'):a+=line(f'M{x+.20:.2f} {y+.21:.2f} h1.15','#fffce4',.12)
    a+=path('M11.02 11.02 V8.85 H18.98 V11.02Z','#3c526c',O,.16)
    a+=rect(11.60,9.27,3.05,1.59,'#667e95',O,.10)+rect(15.35,9.27,3.05,1.59,'#667e95',O,.10)
    a+=line('M15 9.04 V11.0','#1e354b',.16)
    a+=rect(14.66,.10,.47,2.66,'#bdcdd8',O,.09)
    a+=path('M15.13 .12 L18.58 .72 18.31 1.15 18.84 1.68 15.13 1.37Z','#f45349','#8c3540',.10)
    if f:
        a+=path('M23.1 5.44 L24.6 5.45 24.0 6.6 25.9 7.48 24.4 8.55 22.95 7.81 21.7 8.19 22.17 6.53Z','#59616b','#4e5662',.15)
        a+=line('M24.06 6.06 L23.66 6.86 24.67 7.39 23.69 8.13','#d68d55',.16)
    if f==2:
        a+=path('M5.1 5.5 L7.2 5.6 8.2 6.52 7.44 8.12 5.90 8.08 4.48 9.41 3.31 8.96 3.62 7.30Z','#62606b','#333c4d',.15)
        a+=path('M20.45 2.76 L22.66 2.79 23.30 3.58 24.15 4.63 22.06 4.37 21.02 3.53Z','#676875',O,.13)
        a+=line('M6.22 6.0 L5.58 7.08 6.25 7.55 5.45 8.68','#b7885a',.15)
    return a,D

def missile_tank(f):
    b,d=tank_chassis(f)
    a=group(b,'transform="translate(0 3)"')
    D=d+grad('rail',[('0%','#e3f1f3'),('56%','#a9c0cd'),('100%','#536f86')])+grad('rocketred',[('0%','#ffb093'),('100%','#d93f41')])
    a+=poly('10.00,6.26 11.90,4.07 13.68,3.94 15.55,6.34 14.25,7.11 10.63,7.06','#73b853',O,.18)
    a+=circ(12.45,5.86,1.06,'#4d8b47',O,.13)+circ(12.45,5.86,.48,'#a4c988',O,.11)
    # raised missile rail with red-tipped projectile, right-facing
    a+=poly('10.30,5.52 23.41,.61 24.10,1.72 10.94,6.81','url(#rail)',O,.18)
    a+=line('M10.66 5.55 L23.50 .86','#ecfbfb',.14)
    a+=poly('12.50,4.46 13.10,3.69 19.77,1.19 22.01,.14 23.47,.42 24.19,.93 23.82,1.47 21.52,2.54 13.44,5.52Z','url(#rail)',O,.15)
    a+=poly('21.60,.44 22.03,.14 23.47,.42 24.19,.93 23.82,1.47 22.16,2.17','url(#rocketred)',O,.09)
    a+=poly('13.34,4.21 13.80,4.03 14.19,5.10 13.72,5.29','#617e94','none')
    return a,D

def small_tank(f):
    D=grad('hull',[('0%','#eac07e'),('42%','#bf8b4b'),('100%','#86582f')])+grad('barrel',[('0%','#e4ecee'),('100%','#7891a6')])+grad('track',[('0%','#a9b6bc'),('100%','#4a5c68')])
    a=poly('.15,1.37 5.43,1.37 5.43,2.28 .15,2.28','url(#barrel)',O,.15)
    a+=rect(.15,1.25,.77,1.15,'#596d80',O,.10,.07)
    a+=path('M.17 5.28 L.74 4.38 H13.16 L13.84 5.24 13.75 6.10 13.10 6.86 H.90 L.20 6.15Z','url(#track)',O,.17)
    a+=path('M.70 5.16 L1.22 4.83 H12.70 L13.27 5.20 V6.10 L12.74 6.44 H1.18 L.70 6.07Z','#263745',O,.08)
    for j in range(12):
        x=.67+j*1.06+f*.53
        if x>13.15:continue
        a+=line(f'M{x:.2f} 6.57 l.65 -.02','#b8c5c5',.16)
    for x in [2.1,5.35,8.60,11.85]:
        a+=circ(x,5.68,.77,'#9babaa',O,.12)+circ(x,5.68,.43,'#556c72',O,.10)
        for d in [0,math.pi]:
            t=d+f*math.pi/2;a+=circ(x+.25*math.cos(t),5.68+.25*math.sin(t),.07,'#cdd6d0','none')
    a+=poly('.48,4.56 1.83,2.91 3.49,2.61 11.78,2.61 13.56,3.69 13.69,4.62 12.74,5.01 1.43,5.01','url(#hull)',O,.16)
    a+=poly('1.86,2.94 3.50,2.66 11.78,2.66 13.41,3.70 3.15,3.66','#e5ae67',O,.08)
    a+=poly('4.19,2.64 4.82,.64 6.24,.16 8.78,.16 10.21,1.23 10.44,2.64','url(#hull)',O,.16)
    a+=rect(6.28,.19,1.04,.34,'#b77f4a',O,.08)
    a+=rect(4.51,1.21,.68,.91,'#af844f',O,.11,.08)
    a+=line('M5.03 .76 L6.23 .35 H8.67 L9.58 1.13','#fce1a8',.12)
    a+=rect(1.01,3.62,.72,.35,'#ffda6f',O,.08,.06)
    for x in [4.3,7.12,9.95]:a+=rect(x,3.9,2.43,.62,'#b58a54','#825b32',.085,.03)
    return a,D

def ground_fire(f):
    stage=f//4; t=(f%4)*math.pi/2
    D=linear_user('fire',(7,10,7,-4),[('0%','#fff9a6'),('30%','#ffcb37'),('60%','#ff7d22'),('100%','#df3d20')])
    a=''
    if stage<2:
        for i,x in enumerate([.4,2.1,4.5,6.8,9.0,11.3,13.4]):
            h=([8.6,11.1,10.0,13.0,9.2,11.3,7.9][i])*(1 if stage==0 else .56)
            h*=.90+.10*math.sin(t+i*1.61)
            w=[1.3,1.7,1.9,2.25,1.7,1.5,1.2][i]
            y=9.91; tip=x+.53*math.sin(t+i*1.3); top=max(-3.75,y-h)
            a+=path(f'M{x-w:.2f} {y:.2f} Q{x-w*1.2:.2f} {y-h*.34:.2f} {x-w*.42:.2f} {y-h*.55:.2f} Q{x+w*.23:.2f} {y-h*.76:.2f} {tip:.2f} {top:.2f} Q{x+w*1.14:.2f} {y-h*.43:.2f} {x+w*.85:.2f} {y-h*.29:.2f} L{x+w:.2f} {y:.2f}Z','url(#fire)','#a94025',.13)
            a+=path(f'M{x-w*.52:.2f} {y-.13:.2f} Q{x-w*.54:.2f} {y-h*.27:.2f} {x+.03:.2f} {y-h*.60:.2f} Q{x+w*.67:.2f} {y-h*.27:.2f} {x+w*.57:.2f} {y-.13:.2f}Z','#ffdc46','none')
            if stage==0:a+=path(f'M{x-w*.23:.2f} {y-.18:.2f} Q{x-w*.32:.2f} {y-h*.2:.2f} {x+.10:.2f} {y-h*.40:.2f} Q{x+w*.31:.2f} {y-h*.17:.2f} {x+w*.24:.2f} {y-.18:.2f}Z','#fff7a8','none')
        for i,x in enumerate([2.4,5.1,8.7,12.1]):
            y=9-(4.8 if stage==0 else 2.7)-(i+f%4)%4*1.35
            a+=ellipse(x+.25*math.sin(t+i),y,.14,.25,'#ffdf64','none')
    else:
        for i,x in enumerate([.4,2.1,4.3,6.7,9.2,11.5,13.5]):
            h=.72+.41*(1+math.sin(t+i*1.35))
            a+=poly(f'{x-.73},9.9 {x-.48},9.09 {x+.15},9.9 {x+.38},9.9','#bd3f26','none')
            a+=path(f'M{x-.43:.2f} 9.85 L{x-.28:.2f} {9.85-h:.2f} {x+.17:.2f} {9.85-h*.55:.2f} {x+.63:.2f} 9.85Z','#ff9b2d','none')
            a+=ellipse(x,9.48,.39,.20,'#fde16a','none',extra=f'opacity="{.48+.32*(1+math.sin(t+i))/2:.3f}"')
            if i%2==0:a+=circ(x+.2,8.10-.4*(f%4),.12,'#ed893e','none',extra='opacity=".66"')
    return a,D

def explosion_large(f):
    # Preserve the approved small explosion's visual design, extended to eight stages.
    # Redraw enlarged geometry at high resolution (not a raster resize).
    mapping=[0,1,2,2,3,4,5,5]
    b,d=explosion(mapping[f])
    scale=[1.35,1.65,1.74,1.97,1.96,2.0,2.0,2.0][f];offset=16-8*scale
    op= .37 if f==7 else .84 if f==6 else 1
    a=group(b,f'transform="translate({offset:.3f} {offset:.3f}) scale({scale:.3f})" opacity="{op}"')
    return a,d

def particle_spark(f):
    s=[1.00,.76,.58,.36][f];op=[1,.87,.62,.37][f];cx=cy=.5
    a=poly(f'{cx-s:.2f},{cy:.2f} {cx-.15*s:.2f},{cy-.19*s:.2f} {cx:.2f},{cy-s:.2f} {cx+.18*s:.2f},{cy-.17*s:.2f} {cx+s:.2f},{cy:.2f} {cx+.17*s:.2f},{cy+.17*s:.2f} {cx:.2f},{cy+s:.2f} {cx-.16*s:.2f},{cy+.17*s:.2f}','#c0c0c0','none',extra=f'opacity="{op}"')
    a+=circ(.5,.5,.26*s,'#ffffff','none',extra=f'opacity="{op}"')
    return a,''

def particle_chunk(f):
    s=[1.0,.82,.67,.50][f];op=[1,.87,.63,.36][f]
    b=poly('.17,.72 .65,.15 1.66,.33 1.85,1.41 .97,1.85 .20,1.58','#9a9a9a','#575757',.10)
    b+=poly('.26,.68 .68,.25 1.51,.42 1.15,.86 .63,1.01','#eeeeee','none')
    return group(b,f'transform="translate({1-s:.2f} {1-s:.2f}) scale({s:.2f})" opacity="{op}"'),''

def particle_smoke(f):
    D=radial('smoke',[('0%','#f6f6f6'),('44%','#c9c9c9'),('100%','#747474')])
    s=[.61,.76,.88,1.0][f];op=[.93,.72,.52,.28][f]
    b=path('M.12 2.10 Q-.54 1.56 .15 .88 Q.14 .12 .99 .05 Q1.29 -.45 1.93 -.03 Q2.70 -.20 2.93 .61 Q3.54 .97 3.12 1.67 Q3.58 2.29 2.83 2.76 Q2.64 3.46 1.8 3.07 Q1.22 3.50 .72 2.91 Q-.01 2.91 .12 2.10Z','url(#smoke)','#888888',.10)
    b+=path('M.45 1.25 Q.38 .65 1.11 .53 Q1.40 .18 1.96 .39 Q2.47 .30 2.66 .80 Q2.02 .75 1.80 1.35 Q1.1 .91 .45 1.25Z','#eeeeee','none',extra='opacity=".55"')
    return group(b,f'transform="translate({1.5*(1-s):.2f} {1.5*(1-s):.2f}) scale({s:.2f})" opacity="{op}"'),D

def terrain_variant(m):
    surface,bottom={2:((170,110,50),(100,60,25)),3:((120,120,255),(50,50,150)),4:((230,200,120),(170,130,60)),5:((220,80,80),(120,40,40))}[m]
    def tone(c,mul):return '#'+''.join(f'{min(255,max(0,round(k*mul))):02x}' for k in c)
    D=grad('soil',[('0%',tone(bottom,1.19)),('24%',tone(bottom,1)),('65%',tone(bottom,.87)),('100%',tone(bottom,.72))],x2='0%')+grad('surface',[('0%',tone(surface,1.12)),('33%',tone(surface,1)),('100%',tone(surface,.73))],x2='0%')
    a=rect(0,0,64,13,'url(#soil)','none')
    for y,col,ww in [(2.7,tone(bottom,1.26),.22),(5.9,tone(bottom,.82),.35),(9.4,tone(bottom,.78),.42),(11.7,tone(bottom,1.12),.3)]:
        a+=line(f'M0 {y} Q8 {y-.55} 16 {y} T32 {y} T48 {y} T64 {y}',col,ww,extra='opacity=".65"')
    rr=random.Random(79+m)
    for j in range(128):
        x=rr.uniform(0,64);y=rr.uniform(1.15,13);w=rr.uniform(.14,.64);h=rr.uniform(.08,.31);col=tone(bottom,rr.choice([.78,1.18,1.27,.89]))
        for dx in [-64,0,64]:
            a+=poly(f'{x+dx-w:.3f},{y:.3f} {x+dx-.15*w:.3f},{y-h:.3f} {x+dx+w:.3f},{y-h*.22:.3f} {x+dx+w*.40:.3f},{y+h*.61:.3f}',col,'none',extra='opacity=".70"')
    a+=path('M0 0 H64 V1.33 Q56 1.7 48 1.33 T32 1.33 T16 1.33 T0 1.33Z','url(#surface)','none')
    a+=line('M0 .17 H64',tone(surface,1.19),.13)
    for i in range(42):
        x=rr.uniform(1,63);y=rr.uniform(.3,1.24);l=rr.uniform(.10,.68)
        a+=line(f'M{x:.3f} {y:.3f} h{l:.3f}',tone(surface,rr.choice([.85,1.15,1.25])),.075)
    for x in [2.1,5.5,10.9,14.8,20.1,24.45,28.1,34.8,39.1,43.1,48.85,54.2,60.75]:
        q=rr.uniform(.55,1.56)
        if m==3:
            for j in range(5):
                dx=rr.uniform(-.76,.76);h=rr.uniform(.25,1)*q
                a+=poly(f'{x+dx-.08:.3f},.16 {x+dx+.47:.3f},{-h:.3f} {x+dx+.14:.3f},.20',tone(surface,rr.choice([.85,1.12,1.25])),tone(bottom,.8),.045)
        elif m==5:
            a+=poly(f'{x-.80:.2f},.15 {x-.58:.2f},{-q*.51:.2f} {x-.13:.2f},{-q*.51:.2f} {x+.04:.2f},{-q:.2f} {x+.65:.2f},{-q*.36:.2f} {x+.80:.2f},.14',tone(surface,.88),tone(bottom,.68),.09)
            a+=line(f'M{x-.54:.2f} {-q*.44:.2f} H{x-.15:.2f}',tone(surface,1.24),.11)
        else:
            a+=poly(f'{x-.80:.2f},.13 {x-.49:.2f},{-q*.62:.2f} {x+.14:.2f},{-q*.84:.2f} {x+.59:.2f},{-q*.46:.2f} {x+.81:.2f},.14',tone(surface,.86),tone(bottom,.72),.08)
            a+=line(f'M{x-.46:.2f} {-q*.55:.2f} L{x+.10:.2f} {-q*.75:.2f}',tone(surface,1.22),.11)
    return a,D

def star_far():
    D=glow('star','#a5bdfb')
    return ellipse(.5,.5,.72,.72,'url(#star)','none',extra='opacity=".62"')+circ(.5,.5,.22,'#a7b9da','none'),D
def star_mid():
    D=glow('star','#c9e2ff')
    return ellipse(.5,.5,.99,.99,'url(#star)','none')+circ(.5,.5,.37,'#f4f9ff','none'),D
def star_near(f):
    D=glow('star','#badbff'); r=[.77,1.39,1.81][f]
    a=ellipse(.5,.5,r,r,'url(#star)','none',extra='opacity=".72"')
    if f:
        a+=poly(f'{.5-r:.3f},.5 .34,.32 .5,{.5-r:.3f} .66,.32 {.5+r:.3f},.5 .66,.68 .5,{.5+r:.3f} .34,.68','#cdeeff','none',extra='opacity=".74"')
    a+=circ(.5,.5,.43 if not f else .54,'#fffff3','none')
    return a,D

def fuel_gauge():
    D=grad('bracket',[('0%','#dbe8ee'),('45%','#9eafb9'),('100%','#536d83')])
    a=path('M.15 .15 H51.85 V4.85 H.15Z','url(#bracket)',O,.17)
    a+=rect(.85,.84,50.30,3.32,'#23364a',O,.11,.12)
    a+=rect(1,1,50,3,'#111e35','none')
    a+=line('M.33 .32 H51.63','#f1faff',.15)
    for j in range(1,10):
        x=1+j*5
        a+=line(f'M{x} .33 V1.03 M{x} 3.97 V4.66','#263a50',.18)
        a+=line(f'M{x+.14:.2f} 4.18 V4.57','#c9dce6',.10)
    return a,D

def fuel_fill():
    D=grad('bar',[('0%','#ffffff'),('33%','#ededed'),('70%','#bcbcbc'),('100%','#929292')],x2='0%')
    a=rect(0,0,50,3,'url(#bar)','none')
    a+=rect(0,.07,50,.27,'#fdfdfd','none')
    # segment marks remain visible when drawn over the trough; tint by engine
    for j in range(1,10):a+=rect(j*5-.08,2.08,.18,.92,'#555555','none')
    return a,D
def bomb_line_marker():
    return poly('.10,.12 1.88,1.50 .10,2.88','#ffd54c','#a56728',.15)+line('M.24 .40 L1.60 1.50','#fff5ba',.13),''

# Original square, highly legible arcade alphabet drawn as continuous chamfered outlines.
GLYPHS={
' ':['00000']*7,
'!':['00100','00100','00100','00100','00100','00000','00100'],
"'":['00100','00100','01000','00000','00000','00000','00000'],
'(':['00010','00100','01000','01000','01000','00100','00010'],
')':['01000','00100','00010','00010','00010','00100','01000'],
',':['00000','00000','00000','00000','00100','00100','01000'],
'-':['00000','00000','00000','01110','00000','00000','00000'],
'.':['00000','00000','00000','00000','00000','00000','00100'],
'/':['00001','00001','00010','00100','01000','10000','10000'],
'0':['01110','11011','11011','11011','11011','11011','01110'],
'1':['00100','01100','00100','00100','00100','00100','01110'],
'2':['11110','00011','00011','01110','11000','11000','11111'],
'3':['11110','00011','00011','01110','00011','00011','11110'],
'4':['11011','11011','11011','11111','00011','00011','00011'],
'5':['11111','11000','11000','11110','00011','00011','11110'],
'6':['01111','11000','11000','11110','11011','11011','01110'],
'7':['11111','00011','00011','00110','01100','01100','01100'],
'8':['01110','11011','11011','01110','11011','11011','01110'],
'9':['01110','11011','11011','01111','00011','00011','11110'],
':':['00000','00100','00100','00000','00100','00100','00000'],
'<':['00010','00100','01000','10000','01000','00100','00010'],
'=':['00000','00000','11111','00000','11111','00000','00000'],
'>':['01000','00100','00010','00001','00010','00100','01000'],
'?':['01110','11011','00011','00110','00100','00000','00100'],
'A':['01110','11011','11011','11111','11011','11011','11011'],
'B':['11110','11011','11011','11110','11011','11011','11110'],
'C':['01111','11000','11000','11000','11000','11000','01111'],
'D':['11110','11011','11011','11011','11011','11011','11110'],
'E':['11111','11000','11000','11110','11000','11000','11111'],
'F':['11111','11000','11000','11110','11000','11000','11000'],
'G':['01111','11000','11000','11011','11011','11011','01111'],
'H':['11011','11011','11011','11111','11011','11011','11011'],
'I':['11111','00100','00100','00100','00100','00100','11111'],
'J':['00011','00011','00011','00011','11011','11011','01110'],
'K':['11011','11010','11100','11100','11110','11011','11011'],
'L':['11000','11000','11000','11000','11000','11000','11111'],
'M':['10001','11011','11111','10101','10001','10001','10001'],
'N':['10001','11001','11101','10101','10111','10011','10001'],
'O':['01110','11011','11011','11011','11011','11011','01110'],
'P':['11110','11011','11011','11110','11000','11000','11000'],
'Q':['01110','11011','11011','11011','11011','11110','01101'],
'R':['11110','11011','11011','11110','11100','11010','11011'],
'S':['01111','11000','11000','01110','00011','00011','11110'],
'T':['11111','00100','00100','00100','00100','00100','00100'],
'U':['11011','11011','11011','11011','11011','11011','01110'],
'V':['10001','10001','11011','11011','01010','01110','00100'],
'W':['10001','10001','10001','10101','10101','11111','01010'],
'X':['11011','11011','01010','00100','01010','11011','11011'],
'Y':['11011','11011','11011','01110','00100','00100','00100'],
'Z':['11111','00011','00110','01100','11000','11000','11111']
}
def glyph_outline(c,chamfer=.15):
    # Purpose-drawn diagonals, with connected stroke geometry at display sizes.
    custom={
      'K':'M0 0 H1.62 V2.72 L3.35 0 H5 L2.92 3.30 L5 7 H3.25 L1.62 4.25 V7 H0Z',
      'R':'M0 0 H3.66 L5 1.10 V2.92 L3.87 3.94 L5 7 H3.14 L1.85 4.16 H1.62 V7 H0Z M1.62 1.34 V2.93 H3.10 L3.36 2.65 V1.63 L3.08 1.34Z',
      'Y':'M0 0 H1.65 L2.50 2.57 L3.35 0 H5 L3.32 4.10 V7 H1.68 V4.10Z',
      'T':'M0 0 H5 V1.38 H3.32 V7 H1.68 V1.38 H0Z',
      'I':'M0 0 H5 V1.28 H3.25 V5.72 H5 V7 H0 V5.72 H1.75 V1.28 H0Z',
      'X':'M0 0 H1.62 L2.5 2.28 L3.38 0 H5 L3.23 3.42 L5 7 H3.33 L2.5 4.62 L1.67 7 H0 L1.77 3.42Z',
      'N':'M0 0 H1.40 L3.55 4.06 V0 H5 V7 H3.60 L1.46 2.94 V7 H0Z',
      'M':'M0 0 H1.34 L2.50 2.78 L3.66 0 H5 V7 H3.65 V2.74 L2.50 5.22 L1.35 2.74 V7 H0Z',
      'V':'M0 0 H1.54 L2.50 4.9 L3.46 0 H5 L3.35 7 H1.65Z',
      'W':'M0 0 H1.34 L1.68 4.44 L2.11 2.12 H2.89 L3.32 4.44 L3.66 0 H5 L4.37 7 H3.11 L2.50 4.68 L1.89 7 H.63Z',
      '/':'M3.76 0 H5 L1.24 7 H0Z',
      '<':'M4.0 0.5 L4.74 1.4 L1.40 3.5 L4.74 5.6 L4.0 6.5 L.20 4.10 V2.90Z',
      '>':'M1.0 .5 L.26 1.4 L3.60 3.5 L.26 5.6 L1.0 6.5 L4.8 4.1 V2.9Z',
      '0':'M1 0 H4 L5 1 V6 L4 7 H1 L0 6 V1Z M1.65 1.35 V4.35 L3.35 2.65 V1.35Z M1.65 5.65 H3.35 V3.95Z',
      '(':'M3.48 0 H4.50 L2.40 2.15 V4.85 L4.50 7 H3.48 L1.25 4.99 V2.01Z',
      ')':'M1.52 0 H.50 L2.60 2.15 V4.85 L.50 7 H1.52 L3.75 4.99 V2.01Z'
    }
    if c in custom:return custom[c]
    # Remove shared cell edges, then trace the outer boundary and holes.
    filled={(x,y) for y,row in enumerate(GLYPHS[c]) for x,k in enumerate(row) if k=='1'}
    edges=set()
    for x,y in filled:
        v=[(x,y),(x+1,y),(x+1,y+1),(x,y+1)]
        for p,q in zip(v,v[1:]+v[:1]):
            if (q,p) in edges:edges.remove((q,p))
            else:edges.add((p,q))
    loops=[];dirs=[(1,0),(0,1),(-1,0),(0,-1)]
    while edges:
        a,b=min(edges);edges.remove((a,b));points=[a,b];cur=b;prev=a
        while cur!=a:
            options=[q for p,q in edges if p==cur]
            if not options:raise RuntimeError((c,points))
            di=dirs.index((cur[0]-prev[0],cur[1]-prev[1]))
            # Prefer right turn, then straight, then left, resolving diagonal-touch corners.
            def priority(q):
                dj=dirs.index((q[0]-cur[0],q[1]-cur[1]));return [1,0,3,2].index((dj-di)%4)
            nxt=min(options,key=priority);edges.remove((cur,nxt));points.append(nxt);prev,cur=cur,nxt
        points=points[:-1]
        clean=[]
        for j,p in enumerate(points):
            q=points[j-1];r=points[(j+1)%len(points)]
            if (p[0]-q[0])*(r[1]-p[1])!=(p[1]-q[1])*(r[0]-p[0]):clean.append(p)
        loops.append(clean)
    out=''
    for pts in loops:
        ends=[]
        for j,p in enumerate(pts):
            q=pts[j-1];r=pts[(j+1)%len(pts)]
            def near(z):
                dx,dy=z[0]-p[0],z[1]-p[1];mag=math.hypot(dx,dy);return p[0]+dx/mag*chamfer,p[1]+dy/mag*chamfer
            ends.append((near(q),near(r)))
        out+='M'+' L'.join(f'{x:.3f} {y:.3f}' for pair in ends for x,y in pair)+'Z '
    return out
def font(f):
    c=AS['font']['chars'][f]
    if c==' ':return '',''
    d=glyph_outline(c,.12)
    return path(d,'#ffffff','none',extra='fill-rule="evenodd"'),''
def logo_face():
    D=linear_user('gold',(0,0,0,21),[('0%','#fff8a8'),('20%','#fff270'),('48%','#ffdf4e'),('68%','#ffcb2e'),('100%','#e9a81e')])
    a=''
    for j,c in enumerate('SKY STRIKE'):
        if c==' ':continue
        b=path(glyph_outline(c,.15),'url(#gold)','#9c5a17',.13,extra='fill-rule="evenodd"')
        # bevel glint runs around each face without shrinking visual character
        b+=path(glyph_outline(c,.15),'none','#ffed8b',.035,extra='opacity=".85" fill-rule="evenodd"')
        # gradient uses coordinates in unscaled glyph-local units
        a+=group(b,f'transform="translate({j*18} 0) scale(3)"')
    D=linear_user('gold',(0,0,0,7),[('0%','#fff8a8'),('20%','#fff270'),('48%','#ffdf4e'),('68%','#ffcb2e'),('100%','#e9a81e')])
    return a,D
def logo_shadow():
    D=linear_user('orange',(0,0,0,7),[('0%','#ff9130'),('100%','#c64a19')])
    a=''
    for j,c in enumerate('SKY STRIKE'):
        if c!=' ':a+=group(path(glyph_outline(c,.15),'url(#orange)','#84371d',.18,extra='fill-rule="evenodd"'),f'transform="translate({j*18} 0) scale(3)"')
    return a,D

explosion_small=explosion
def ground_m1():return ground()
def ground_m2():return terrain_variant(2)
def ground_m3():return terrain_variant(3)
def ground_m4():return terrain_variant(4)
def ground_m5():return terrain_variant(5)
