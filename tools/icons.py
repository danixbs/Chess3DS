"""Build the 3DS atlas from editable SVG primitives. Run with --init to create originals."""
from pathlib import Path
import sys, subprocess, xml.etree.ElementTree as ET
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
folder=root/'assets/icons'
folder.mkdir(parents=True,exist_ok=True)
G='#a5dc64';B='#71c8f2';D='#193330';W='#fff4d8';Y='#ffc562';T='#51cfb6';R='#ff8875';V='#c7afff'
def c(x,y,r,f):return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{f}"/>'
def b(x,y,w,h,r,f):return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{f}"/>'
def p(points,f):return f'<polygon points="{points}" fill="{f}"/>'
def l(points,f,w=2):return f'<polyline points="{points}" stroke="{f}" stroke-width="{w}" stroke-linecap="round" fill="none"/>'
def pawn(x,y,f):return c(x,y,4.6,f)+b(x-5,y+4,10,2.7,1,f)+p(f'{x-3},{y+6} {x+3},{y+6} {x+6},{y+13} {x-6},{y+13}',f)+b(x-7,y+13,14,3,1,f)
def person(x,y,f):return c(x,y,4.7,f)+b(x-7,y+6,14,9,4,f)
book=p('2,6 10,5 15,8 15,28 9,25 2,26',W)+p('17,8 22,5 30,6 30,26 23,25 17,28',B)
dial=c(16,17,13,B)+c(16,17,10,D)
icons={
'play':l('2,13 8,13',W)+l('4,18 10,18',G)+l('1,23 6,23',W)+pawn(20,10,G)+c(19,8,1.4,W),
'online':c(14,15,12,B)+c(14,15,9,D)+l('3,15 24,15',B)+l('14,4 10,10 10,20 14,26 18,20 18,10 14,4',B)+pawn(23,13,Y),
'computer':l('16,4 16,10',W)+c(16,4,3,Y)+b(1,14,30,8,3,B)+b(4,8,24,20,5,T)+b(7,12,18,11,4,D)+c(12,17,2,W)+c(20,17,2,W)+l('13,25 19,25',D),
'friends':person(22,10,Y)+person(10,9,B)+l('4,26 17,26',W),
'puzzles':b(4,8,21,21,3,Y)+c(14,6,4.5,Y)+c(26,18,4.4,Y)+c(6,18,4,D)+l('17,11 21,11 21,14',W),
'learn':p('7,15 25,15 25,23 16,27 7,23',V)+p('1,12 16,4 31,12 16,20',B)+l('16,12 28,15 28,23',Y)+c(28,24,2,Y),
'train':c(15,17,13,R)+c(15,17,10,W)+c(15,17,7,R)+c(15,17,4,W)+l('15,17 27,5',D,3)+p('22,10 23,4 29,1 28,6 31,8 25,11',T),
'watch':b(6,6,8,16,3,T)+b(18,6,8,16,3,T)+b(11,12,10,6,2,B)+''.join(c(x,21,7,B)+c(x,21,4,D)+c(x-1,19,1.5,W) for x in [8,24]),
'community':person(8,9,B)+person(24,9,Y)+person(16,13,T)+l('12,26 20,26',W),
'history':dial+l('16,10 16,17 22,20',W,2.6)+p('1,5 11,10 1,15',Y),
'openings':book+l('6,11 11,12',D)+l('6,15 11,16',D)+l('22,6 22,16 25,13 28,15 28,6',R,1)+b(23,6,4,7,0,R),
'analysis':b(3,18,6,10,1,T)+b(13,13,6,15,1,B)+b(23,8,6,20,1,V)+l('3,13 11,6 17,9 27,2',Y,2.5),
'profile':c(16,16,14,B)+c(16,13,6,D)+b(7,20,18,8,4,D)+c(16,12,5,W)+b(8,20,16,6,3,W),
'stats':b(3,17,7,11,1,B)+b(13,5,7,23,1,G)+b(23,11,7,17,1,Y),
'settings':''.join(l(s,V,5) for s in ['16,4 16,28','4,16 28,16','7,7 25,25','7,25 25,7'])+c(16,16,11,V)+c(16,16,7,D)+c(16,16,4,W),
'more':c(6,16,3.8,B)+c(16,16,3.8,G)+c(26,16,3.8,Y),
'clock':b(12,1,8,4,1,W)+c(16,18,12,Y)+c(16,18,9,D)+l('16,11 16,18 21,20',W,2.5),
'back':l('14,6 4,16 14,26',G,4)+l('5,16 28,16',G,4),
'connection':l('3,12 9,8 16,7 23,8 29,12',T,3)+l('8,17 12,15 16,14 20,15 24,17',T,3)+c(16,23,3.5,W),
'search':l('20,20 28,28',Y,5)+c(13,13,11,B)+c(13,13,7,D)+l('9,12 12,9',W),
'resign':l('6,4 6,28',W,3)+p('8,5 16,3 22,7 30,5 29,19 21,21 15,17 8,19',R),
'draw':b(9,3,14,3,1,W)+b(9,9,14,3,1,W)+p('1,18 10,14 23,23 18,29 8,24 4,25',B)+p('30,17 22,14 13,18 17,22 21,20 25,25 31,22',Y)}
S=4
def raster(file):
    im=Image.new('RGBA',(128,128))
    d=ImageDraw.Draw(im)
    for e in ET.parse(file).getroot():
        a=e.attrib;k=e.tag.split('}')[-1];f=a['fill']
        def n(k):return round(float(a[k])*S)
        if k=='rect':
            x,y=n('x'),n('y');d.rounded_rectangle((x,y,x+n('width')-1,y+n('height')-1),n('rx'),f)
        elif k=='circle':
            x,y,r=n('cx'),n('cy'),n('r');d.ellipse((x-r,y-r,x+r-1,y+r-1),f)
        else:
            pts=[tuple(round(float(v)*S) for v in pair.split(',')) for pair in a['points'].split()]
            if k=='polygon':d.polygon(pts,f)
            elif k=='polyline':
                w=n('stroke-width');d.line(pts,a['stroke'],w,joint='curve')
                for x,y in pts:d.ellipse((x-w//2,y-w//2,x+w//2-1,y+w//2-1),a['stroke'])
            else:raise ValueError(k)
    return im
atlas=Image.new('RGBA',(256,512));preview=Image.new('RGB',(800,476),'#242925')
draw=ImageDraw.Draw(preview);font=ImageFont.truetype('arial.ttf',16)
for i,name in enumerate(icons):
    file=folder/(name+'.svg')
    if '--init' in sys.argv:file.write_text('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32">'+icons[name]+'</svg>')
    im=raster(file)
    for j,z in enumerate([16,24,32]):
        atlas.paste(im.resize((z,z),Image.Resampling.LANCZOS),((i%6)*40+4,(4*j+i//6)*40+4))
    x=12+i%6*130;y=12+i//6*116
    draw.rounded_rectangle((x,y,x+124,y+108),10,'#343b36')
    pic=im.resize((54,54),Image.Resampling.LANCZOS);preview.paste(pic,(x+35,y+12),pic)
    draw.text((x+62,y+86),name.title(),font=font,fill='#f4f5ee',anchor='mm')
preview.save(folder/'preview.png');atlas.save(folder/'atlas.png')
tex=root/'build/icons.t3x';tex.parent.mkdir(exist_ok=True)
subprocess.run([r'C:\devkitPro\tools\bin\tex3ds.exe','-f','rgba8888','-o',tex,folder/'atlas.png'],check=True)
(root/'source/ui/icon_data.hpp').write_text('#pragma once\nstatic const unsigned char iconData[]={\n'+','.join(map(str,tex.read_bytes()))+'};\n')
