// Remove build-machine prefixes from seven SDK __FILE__ strings, never from code.
// Same length, same NULs and basenames. Only recognize the two packaged libraries.
const fs=require('node:fs');
const filename=process.argv[2], b=fs.readFileSync(filename);
if(b.subarray(0,4).toString()!=='3DSX')throw Error('Not a 3DSX');
const ro=b.readUInt16LE(4)+3*b.readUInt16LE(6)+b.readUInt32LE(16);
const end=ro+b.readUInt32LE(20);
if(end>b.length)throw Error('Bad read-only section');
const pattern=/\/home\/[a-zA-Z0-9._-]+\/projects\/devkitpro\/pacman-packages\/(?:3ds\/mbedtls|devkitarm\/newlib)\/src\/(?=[A-Za-z0-9._\/-]+\.c\x00)/g;
let count=0;
for(const m of b.subarray(ro,end).toString('latin1').matchAll(pattern)){
 const start=ro+m.index;
 if(b[start-1]!==0)throw Error('Unexpected non-string prefix');
 b.write('SDK/'.padEnd(m[0].length,'/'),start,'ascii');
 count++;
}
console.log('Normalized SDK file prefixes',count);
if(count)fs.writeFileSync(filename,b);
