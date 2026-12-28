// Read-only audit. Never print a suspected value.
'use strict';
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib');
const sha=b=>require('node:crypto').createHash('sha256').update(b).digest('hex');
const app=process.argv[2]||'.';
const flags=[
 ['credentials',/lip_[a-zA-Z0-9]{12,}|github_pat_[\w]{25,}|gh[pousr]_[A-Za-z0-9]{28,}|-----BEGIN (?:OPENSSH |RSA |EC )?PRIVATE KEY-----(?!\x00)|Bearer [\w_.-]{18,}|AKIA[A-Z0-9]{16}|(?:password|client_secret|access_token)["']?\s*[:=]\s*["'][A-Za-z0-9._~-]{12,}/i],
 ['local path',/(?:[A-Z]:[\\/]Users[\\/]|\/home\/[a-z][\w-]+\/|\/Users\/[a-z][\w-]+\/)/i],
 ['SD file',/(?:^|\/)(?:lichess\.(?:vault|import|token)|callback\.txt|provider\.txt|live\.lock|\.env|settings\.txt|player-v2\.txt|favorites-.*\.txt|.*\.pending)$/i]
];
const prohibited=/chess\.com|chesscom|provider\.txt|choose your platform|\/pub\/player\/|game archives|public username|link profile|my chess\.com|public profiles and completed games|online\.tmp|public data\x00/i;
let fail=0,n=0;
function scan(f,b,binary=false){
 n++;
 const t=b.toString('latin1')+(binary?'\n'+b.toString('utf16le')+'\n'+b.subarray(1).toString('utf16le'):'');
 for(const [issue,re] of flags)if(re.test(issue==='SD file'?f:t)){console.error(issue, f);fail++;}
 if(!binary)return;
 const version=fs.readFileSync(path.join(__dirname,'../source/edition.hpp'),'utf8').match(/^#define C3_VERSION "([^"]+)"/m)?.[1];
 if(!version||b.subarray(0,4).toString()!=='3DSX'||b.length<1e7||!t.includes('lichess.org')||!t.includes(version))throw Error('Missing header, content or version');
 const data=fs.readFileSync(path.join(__dirname,'../source/atlas.hpp'),'utf8').match(/atlasData\[\]\s*=\s*\{([\d,\s]+)\}/);
 if(!data||!b.includes(Buffer.from(data[1].trim().split(',').map(Number))))throw Error('Wrong piece atlas in '+f);
 const filename=path.basename(f);
 const li=filename==='Chess3DS-'+version+'.3dsx';
 if(!li)throw Error('Unexpected release filename '+filename);
 const offset=b.readUInt32LE(32);
 if(b.toString('ascii',offset,offset+4)!=='SMDH')throw Error('Missing launcher metadata');
 const title='Chess3DS';
 const description=title;
 for(let lang=0;lang<16;lang++){
   const base=offset+8+512*lang;
   const short=b.toString('utf16le',base,base+128).split('\0')[0];
   const long=b.toString('utf16le',base+128,base+384).split('\0')[0];
   if(short!==title||long!==description)throw Error('Wrong launcher metadata in '+filename+' for language '+lang);
 }
 if(prohibited.test(t))throw Error('Edition separation failed for '+f);
 if(/qa-rc\d+-|Test1234|example\.invalid|board_device\.cpp|fixture account|\/qa-board|LOCAL TEST|Abort test/.test(t))throw Error('Test markers in '+f);
 console.log('Checked',f,b.length,sha(b));
}
function walk(root,fn,at=''){
 for(const item of fs.readdirSync(path.join(root,at),{withFileTypes:true})){
   const f=at+item.name;
   if(item.isSymbolicLink())throw Error('Symlink excluded');
   if(item.isDirectory())walk(root,fn,f+'/');else fn(f,fs.readFileSync(path.join(root,f)));
 }
}
if(app==='--history'){
 const d='Chess3DS-Demo/.git/objects';
 if(fs.existsSync(d))walk(d,(f,b)=>{
  if(/^[0-9a-f]{2}\/[0-9a-f]+$/.test(f)){
    // Old demo binaries can contain the SDK builders' paths. Report separately.
    const data=zlib.inflateSync(b);
    const paths=data.toString('latin1').match(/\/home\/[^/\0]+\/projects\/devkitpro\/pacman-packages\//g)||[];
    if(paths.length)console.log('Historical SDK diagnostic strings',paths.length);
    scan('object '+f,Buffer.from(data.toString('latin1').replace(/\/home\/[^/\0]+\/projects\/devkitpro\/pacman-packages\//g,'sdk/'),'latin1'));
  }
  else if(f.endsWith('.pack'))throw Error('Packed objects require additional review');
 });
}else if(app==='--binaries'){
 for(const f of process.argv.slice(3))scan(f,fs.readFileSync(f),true);
}else{
 if(!fs.existsSync(path.join(app,'LICENSE'))||!fs.existsSync(path.join(app,'romfs/puzzles.bin')))throw Error('Use the staged source directory');
 walk(app,(f,b)=>scan(f,b));
}
console.log(n,'files or objects checked,',fail,'flags');
if(fail)process.exitCode=1;
