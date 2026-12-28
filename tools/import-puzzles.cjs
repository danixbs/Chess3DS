// Node 24+. Run from any directory: node tools/import-puzzles.cjs --count 100000
'use strict';
const fs = require('node:fs');
const path = require('node:path');
const {spawn, spawnSync} = require('node:child_process');
const {pipeline} = require('node:stream/promises');
const zlib = require('node:zlib');
const {parseArgs} = require('node:util');

const root = path.resolve(__dirname, '..');
const work = path.join(root, 'build', 'tactics');
const archive = path.join(work, 'lichess_db_puzzle.csv.zst');
const url = 'https://database.lichess.org/lichess_db_puzzle.csv.zst';
const options = parseArgs({options: {
    count: {type: 'string', default: '100000'},
    input: {type: 'string', default: archive},
    output: {type: 'string', default: path.join(work, 'romfs', 'puzzles.bin')},
    compiler: {type: 'string', default: process.env.CXX || 'g++'},
    download: {type: 'boolean'}
}}).values;
const count = Number(options.count);
if (!Number.isInteger(count) || count < 1 || count > 500000) throw Error('Count must be 1..500000');
fs.mkdirSync(work, {recursive:true});
function run(cmd,args){
    const res = spawnSync(cmd,args,{stdio:'inherit'});
    if (res.error || res.status !== 0) throw res.error || Error(cmd+' failed: '+res.status);
}
async function main(){
    const input=path.resolve(options.input), output=path.resolve(options.output);
    if (options.download || !fs.existsSync(input)) {
        if(input!==archive) throw Error('Provide an existing CSV or .zst with --input');
        run('curl',['--fail','--silent','--show-error','--location','--retry','2','--output',archive+'.part',url]);
        fs.renameSync(archive+'.part',archive);
    }
    const exe=path.join(work,process.platform==='win32'?'importer.exe':'importer');
    run(options.compiler,['-std=c++17','-O3','-Wall','-Wextra',...(process.platform==='win32'?['-static']:[]),
        path.join(__dirname,'import_puzzles.cpp'),'-o',exe]);
    fs.mkdirSync(path.dirname(output),{recursive:true});
    const tmp=output+'.'+process.pid+'.tmp';
    const child=spawn(exe,[tmp,String(count)],{stdio:['pipe','inherit','inherit']});
    const exit=new Promise((ok,fail)=>{
        child.on('error',fail);
        child.on('close',code=>code===0?ok():fail(Error('Puzzle import stopped: '+code)));
    });
    try {
        const inputFile=fs.createReadStream(input);
        await Promise.all([exit,input.endsWith('.zst')?
            pipeline(inputFile,zlib.createZstdDecompress(),child.stdin):pipeline(inputFile,child.stdin)]);
        if(fs.statSync(tmp).size!==4096+100*count)throw Error('Incorrect bank length');
        fs.renameSync(tmp,output);
        console.log(output);
    } catch (e) {
        child.kill();
        fs.rmSync(tmp,{force:true});
        throw e;
    }
}
main().catch(e=>{console.error(e.message);process.exitCode=1});
