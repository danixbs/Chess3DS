// Encode the native 3DS framebuffer dumps produced by tests/capture.cpp.
const fs=require('node:fs'), z=require('node:zlib');
const src=process.argv[2]||process.env.APPDATA+'/Azahar/sdmc/3ds/Chess3DS/qa-ui090/';
const out=process.argv[3]||'docs/screenshots/090/';
fs.mkdirSync(out,{recursive:true});
function uint(n){const b=Buffer.alloc(4);b.writeUInt32BE(n);return b;}
function chunk(type,bytes){
    const data=Buffer.concat([Buffer.from(type),bytes]);
    return Buffer.concat([uint(bytes.length),data,uint(z.crc32(data))]);
}
for(const file of fs.readdirSync(src).filter(f=>f.endsWith('.bgr'))){
    const raw=fs.readFileSync(src+'/'+file);
    if(raw.length!==720*240*3)throw Error('Missing framebuffer '+file);
    const rows=Buffer.alloc((720*3+1)*240);
    for(let y=0;y<240;y++)for(let x=0;x<720;x++){
        const p=(x*240+239-y)*3,q=y*(3*720+1)+1+x*3;
        rows[q]=raw[p+2];rows[q+1]=raw[p+1];rows[q+2]=raw[p];
    }
    fs.writeFileSync(out+file.replace('.bgr','.png'),Buffer.concat([
        Buffer.from('89504e470d0a1a0a','hex'),
        chunk('IHDR',Buffer.concat([uint(720),uint(240),Buffer.from([8,2,0,0,0])])),
        chunk('IDAT',z.deflateSync(rows)),chunk('IEND',Buffer.alloc(0))]));
}
