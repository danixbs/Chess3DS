// Generate the native sprite sheet from the Chess3DS piece drawings.
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const {execFileSync} = require('node:child_process');
const {Resvg} = require('../build/atlas-tools/node_modules/@resvg/resvg-js');
const {PNG} = require('../build/atlas-tools/node_modules/pngjs');
const root = path.join(__dirname, '..');
const drawPiece = require('./draw-piece.cjs');
const out = path.join(root, 'build', 'pieces');
fs.mkdirSync(out, {recursive:true});
const atlas = new PNG({width:256, height:256});
atlas.data.fill(0);
const codes = ['w','b'].flatMap(side => [...'PNBRQK'].map(piece => side + piece));
for (const [i, code] of codes.entries()) {
    const svg = drawPiece(code);
    fs.writeFileSync(path.join(out, code + '.svg'),svg);
    const image = new Resvg(svg, {fitTo:{mode:'width', value:64},font:{loadSystemFonts:false}}).render();
    const rgba = PNG.sync.read(image.asPng()).data;
    if (image.width !== 64 || image.height !== 64) throw Error(code + ': expected square art');
    let opaque = 0;
    for (let y=0; y<64; y++) {
        for (let x=0; x<64; x++) {
            const alpha = rgba[4*(64*y+x)+3];
            if (alpha && (x===0 || x===63 || y===0 || y===63)) throw Error(code + ': no gutter');
            if (alpha===255) opaque++;
        }
        const dest = 4*((64*Math.floor(i/4)+y)*256 + 64*(i%4));
        atlas.data.set(rgba.subarray(y*256,(y+1)*256),dest);
    }
    if (opaque < 400) throw Error(code + ': missing piece');
}
const png = path.join(out, 'atlas.png'), tex = path.join(out, 'atlas.t3x');
fs.writeFileSync(png, PNG.sync.write(atlas));
const kit = [process.env.DEVKITPRO, 'C:/devkitPro', '/opt/devkitpro'].find(p => p && fs.existsSync(path.join(p,'tools','bin')));
if (!kit) throw Error('Set DEVKITPRO to the local devkitPro installation');
const tool = path.join(kit, 'tools','bin', process.platform==='win32'?'tex3ds.exe':'tex3ds');
execFileSync(tool, ['-f','rgba8888','-o',tex,png], {stdio:'inherit'});
const bytes = fs.readFileSync(tex);
const header = '#pragma once\nstatic const unsigned char atlasData[] = {\n' + bytes.join(',') + '\n};\n';
fs.writeFileSync(path.join(root, 'source', 'atlas.hpp'), header);
console.log('Packed', codes.join(' '), bytes.length, 'bytes');
