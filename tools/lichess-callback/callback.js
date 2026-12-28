'use strict';
function response(params){
    const state=params.get('state'), code=params.get('code');
    if(params.has('error')||params.getAll('code').length!==1||params.getAll('state').length!==1||
       !/^[a-zA-Z0-9_-]{32}$/.test(state)||!/^[a-zA-Z0-9._~-]{12,192}$/.test(code)||/^(lip_|lio_)/.test(code))return null;
    return 'C3L1:'+state+':'+code;
}
function render(){
    const msg=document.getElementById('status'),canvas=document.getElementById('qr'),help=document.getElementById('instruction');
    const payload=response(new URLSearchParams(location.search));
    history.replaceState(null,'',location.pathname);
    if(!payload||location.protocol!=='https:'||window.top!==window.self){
        msg.textContent='Sign-in cancelled';return;
    }
    const Q=qrcodegen.QrCode, matrix=Q.encodeText(payload,Q.Ecc.MEDIUM);
    const ctx=canvas.getContext('2d'),size=matrix.size+8;
    canvas.width=canvas.height=size*10;
    ctx.fillStyle='white';ctx.fillRect(0,0,size*10,size*10);
    ctx.fillStyle='black';
    for(let y=0;y<matrix.size;y++)for(let x=0;x<matrix.size;x++)
        if(matrix.getModule(x,y))ctx.fillRect((x+4)*10,(y+4)*10,10,10);
    msg.textContent='Scan with your 3DS';
    help.textContent='Choose Scan return code. Center the code in the outer 3DS camera.';
    canvas.hidden=false;
    const clear=()=>{canvas.hidden=true;canvas.width=1;msg.textContent='QR code closed';help.textContent='Refresh on your 3DS to try again.';};
    window.addEventListener('pagehide',clear,{once:true});setTimeout(clear,90000);
}
if(typeof window!=='undefined')render();
else module.exports=response;