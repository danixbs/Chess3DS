// Chess3DS two-tone chessmen. Editable shapes in a 64 by 64 coordinate system.
// SPDX-License-Identifier: GPL-3.0-or-later
'use strict';
function drawPiece(code) {
    const dark = code[0] === 'b';
    const ink = '#121316', body = dark ? '#303238' : '#fffdf5';
    const shade = dark ? '#1b1c21' : '#d8d4c8';
    const light = dark ? '#63666c' : '#ffffff';
    const detail = dark ? '#e5e5e1' : ink;
    const path = (d,fill=body,stroke=ink,w=3.45) =>
        `<path d="${d}" fill="${fill}" stroke="${stroke}" stroke-width="${w}"/>`;
    const fill = (d,c) => path(d,c,'none');
    const line = (d,w=2.7,c=detail) => path(d,'none',c,w);
    const dot = (x,y,r,f=body,w=2.9) => `<circle cx="${x}" cy="${y}" r="${r}" fill="${f}" stroke="${ink}" stroke-width="${w}"/>`;
    const base = (half=19,y=48) => {
        const a=32-half, b=32+half;
        return path(`M${a} 57 V54 Q${a} ${y+2} ${a+5} ${y} H${b-5} Q${b} ${y+2} ${b} 54 V57 Z`) +
            fill(`M${a+2} 55.3 V54 H${b-10} Q${b-5} 54 ${b-6} ${y+2} Q${b-2} ${y+4} ${b-2} 55.3Z`,shade) +
            (dark ? line(`M${a+5} ${y+2} H${b-5}`,2.1) : '');
    };
    let p;
    switch (code[1]) {
    case 'P':
        p = path('M17 49 C17 43 25 42 25 34 H39 C39 42 47 43 47 49 Z') +
            fill('M27 36 H37 C37 41 42 42 44 46 H36 Q37 41 27 36',shade) +
            '<g transform="translate(0 3)">' +
            dot(32,21,10.3,body,3.35) +
            fill('M24 24 Q35 29 38 15 A8.55 8.55 0 0 1 24 24',shade) +
            fill('M24 22 Q24 13 34 13 Q27 16 24 22',light) +
            path('M23 33 Q19 31 23 28 H41 Q45 31 41 33Z',body,ink,2.8) +
            (dark ? line('M24 30 H40',2.1) : '') + '</g>' + base(18,48);
        break;
    case 'N':
        p = path('M16 49 Q17 42 26 36 Q33 31 33 26 Q29 30 23 29 L16 36 Q13 38 10 35 L8 32 Q7 30 10 27 L20 16 Q21 12 26 11 L26 5 L34 10 C52 12 55 35 49 49Z') +
            fill('M36 13 C49 16 54 37 47 47 H24 C40 38 45 26 36 13',shade) +
            fill('M15 27 L22 18 Q24 14 29 14 L28 17 Q22 20 15 27',light) +
            line('M35 14 Q48 23 44 43',2.7) +
            line('M32 27 Q34 26 35 23 M13 30 L14 29',2.5) +
            fill('M22 22 Q22 17 28 17 Q28 22 22 22',detail) + base(20,48);
        break;
    case 'B':
        p = dot(32,9,4.2) +
            path('M22 39 C12 29 21 19 32 12 C43 19 52 29 42 39 Q39 42 46 49 H18 Q25 42 22 39 Z') +
            fill('M34 16 C45 26 40 34 27 37 H41 C47 29 41 22 34 16',shade) +
            line('M40 20 L31 30',3.65) +
            line('M22 38 Q32 35 42 38 M23 42 Q32 40 41 42',2.25) + base(20,48);
        break;
    case 'R':
        p = path('M13 8 H21 V15 H27 V8 H37 V15 H43 V8 H51 V22 L44 27 L45 44 L49 49 H15 L19 44 L20 27 L13 22Z') +
            fill('M35 26 H42 L43 44 H36Z M15 18 H49 V21 H15Z',shade) +
            line('M15 21 H49 M21 27 H43 M20 44 H44',2.6) + base(20,49);
        break;
    case 'Q':
        p = path('M17 39 L9 19 L21 30 L19 12 L28 28 L32 8 L36 28 L45 12 L43 30 L55 19 L47 39 Q42 42 47 49 H17 Q22 42 17 39 Z',body,ink,3.1) +
            fill('M19 36 Q33 36 49 28 L46 37 Q32 33 19 37',shade) +
            line('M18 38 Q32 33 46 38 M20 43 Q32 39 44 43',2.55) +
            dot(9,18,3.65) + dot(19,12,3.8) + dot(32,8,4) + dot(45,12,3.8) + dot(55,18,3.65) + base(20,48);
        break;
    case 'K':
        p = line('M32 5 V21 M25 11 H39',5.9,ink) +
            (dark ? line('M32 5 V18 M25 11 H39',2.05) : '') +
            path('M18 40 C-1 24 17 9 28 22 Q32 15 36 22 C47 9 65 24 46 40 Q43 43 47 49 H17 Q21 43 18 40Z') +
            fill('M15 33 Q32 41 49 22 Q54 30 45 38 Q32 35 19 38Z',shade) +
            line('M27 21 Q32 26 32 34 Q32 26 37 21',2.95) +
            line('M18 40 Q32 34 46 40 M20 44 Q32 40 44 44',2.45) + base(20,49);
        break;
    default: throw Error('Unknown piece ' + code);
    }
    return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" stroke-linecap="round" stroke-linejoin="round">${p}</svg>`;
}
module.exports = drawPiece;
