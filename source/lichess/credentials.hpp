#include "../edition.hpp"
#pragma once
#include "transport.hpp"
#include <mbedtls/gcm.h>
#include <mbedtls/sha256.h>
#include <mbedtls/base64.h>
namespace lichess {
inline string readSmall(const string& path){
    FILE* f=fopen(path.c_str(),"rb");if(!f)return {};
    char buf[512];size_t n=fread(buf,1,sizeof(buf),f);bool ok=!ferror(f)&&n<sizeof(buf);fclose(f);
    string s;if(ok)s.assign(buf,n);clearBytes(buf,sizeof(buf));return s;
}
inline bool secretChars(const string& s){
    return !s.empty()&&s.size()<=192&&s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.~")==string::npos;
}
inline bool randomBytes(void* data,size_t n){
    if(R_FAILED(psInit()))return false;
    bool ok=R_SUCCEEDED(PS_GenerateRandomBytes(data,n));psExit();
    if(!ok)return false;
    for(size_t i=0;i<n;++i)if(static_cast<u8*>(data)[i])return true;
    return false;
}
inline string base64url(const u8* b,size_t n){
    u8 buf[96];size_t len=0;if(mbedtls_base64_encode(buf,sizeof(buf),&len,b,n))return {};
    string s((char*)buf,len);clearBytes(buf,sizeof(buf));
    while(!s.empty()&&s.back()=='=')s.pop_back();
    for(char& c:s){if(c=='+')c='-';if(c=='/')c='_';}
    return s;
}
inline string challenge(const string& verifier){
    u8 digest[32];
    return mbedtls_sha256_ret((const u8*)verifier.data(),verifier.size(),digest,0)?"":base64url(digest,32);
}
inline string encode(const string& s){
    const char* hex="0123456789ABCDEF";string out;
    for(unsigned char c:s){
        if(isalnum(c)||c=='.'||c=='_'||c=='-'||c=='~')out+=c;
        else{out+='%';out+=hex[c>>4];out+=hex[c&15];}
    }
    return out;
}
struct OAuth {
    string verifier,state,redirect;
    Ms deadline=0;
    ~OAuth(){cancel();}
    void cancel(){wipe(verifier);state.clear();redirect.clear();deadline=0;}
    bool valid(Ms now)const{return deadline&&now<deadline;}
    static bool validURL(const string& url){
        auto slash=url.find('/',8);
        return url.rfind("https://",0)==0&&slash!=string::npos&&slash>8&&url.size()<=124&&
            url.find('.',8)<slash&&url.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-./_",8)==string::npos;
    }
    string begin(string address,Ms now,bool puzzles=false){
        cancel();
        while(!address.empty()&&(address.back()=='\n'||address.back()=='\r'))address.pop_back();
        if(!validURL(address))return {};
        u8 buf[56];if(!randomBytes(buf,sizeof(buf)))return {};
        verifier=base64url(buf,32);state=base64url(buf+32,24);clearBytes(buf,sizeof(buf));
        string hash=challenge(verifier);
        if(hash.size()!=43||state.size()!=32||verifier.size()!=43){cancel();return {};}
        redirect=address;deadline=now+300000;
        return "https://lichess.org/oauth?response_type=code&client_id=chess3ds-board&scope=board%3Aplay"+string(puzzles?"%20puzzle%3Aread%20puzzle%3Awrite":"")+"&redirect_uri="+
            encode(redirect)+"&code_challenge_method=S256&code_challenge="+hash+"&state="+state;
    }
    string consume(const string& payload,Ms now){
        if(!valid(now)){cancel();return {};}
        string prefix="C3L1:"+state+":";
        if(payload.rfind(prefix,0)!=0)return {};
        string code=payload.substr(prefix.size());if(!secretChars(code)||code.size()<12)return {};
        string body="grant_type=authorization_code&client_id=chess3ds-board&redirect_uri="+encode(redirect)+
            "&code="+code+"&code_verifier="+verifier;
        cancel();wipe(code);return body;
    }
};
// GCM envelope: 12-byte nonce, 16-byte tag, ciphertext. The console hash
// deters access from a copied card. It is not guaranteed secret on emulators.
struct Vault {
    string root=C3_ROOT "/";
    static bool keyFor(u8* key,const string& transfer){
        if(!transfer.empty()){
            if(transfer.size()!=32||transfer.find_first_not_of("0123456789")!=string::npos)return false;
            return !mbedtls_sha256_ret((const u8*)transfer.data(),transfer.size(),key,0);
        }
        u64 id=0;
        if(R_FAILED(cfguInit()))return false;
        bool ok=R_SUCCEEDED(CFGU_GenHashConsoleUnique(0x3143,&id))&&id;
        cfguExit();
        if(ok)ok=!mbedtls_sha256_ret((const u8*)&id,sizeof(id),key,0);
        clearBytes(&id,sizeof(id));return ok;
    }
    static bool crypt(bool seal,string& plain,string& bytes,const string& transfer={}){
        if(seal){
            if(!secretChars(plain)||plain.size()<12)return false;
            bytes.resize(28+plain.size());if(!randomBytes(&bytes[0],12))return false;
        }else{
            if(bytes.size()<40||bytes.size()>220)return false;
            plain.resize(bytes.size()-28);
        }
        u8 key[32]{};
        if(!keyFor(key,transfer)){wipe(plain);return false;}
        mbedtls_gcm_context g;mbedtls_gcm_init(&g);
        int rc=mbedtls_gcm_setkey(&g,MBEDTLS_CIPHER_ID_AES,key,256);clearBytes(key,sizeof(key));
        auto b=(u8*)&bytes[0],p=(u8*)&plain[0];
        if(!rc)rc=seal?mbedtls_gcm_crypt_and_tag(&g,MBEDTLS_GCM_ENCRYPT,plain.size(),b,12,nullptr,0,p,b+28,16,b+12):
            mbedtls_gcm_auth_decrypt(&g,plain.size(),b,12,nullptr,0,b+12,16,b+28,p);
        mbedtls_gcm_free(&g);
        if(rc||!secretChars(plain)){wipe(plain);return false;}
        return true;
    }
    bool stored()const{
        for(auto suffix:{"lichess.vault","lichess.vault.bak"}){
            struct stat st{};
            if(stat((root+suffix).c_str(),&st)==0)return true;
        }
        return false;
    }
    string load(const string& transfer={})const{
        auto blob=readSmall(root+(transfer.empty()?"lichess.vault":"lichess.import"));
        struct stat st{};
        if(transfer.empty()&&blob.empty()&&stat((root+"lichess.vault").c_str(),&st)&&errno==ENOENT)
            blob=readSmall(root+"lichess.vault.bak");
        string plain;crypt(false,plain,blob,transfer);return plain;
    }
    bool forget(bool clearImport=true)const{
        bool ok=true;
        for(auto f:{"lichess.vault","lichess.vault.tmp","lichess.vault.bak","lichess.import"}){
            if(!clearImport&&!strcmp(f,"lichess.import"))continue;
            if(remove((root+f).c_str())!=0&&errno!=ENOENT)ok=false;
        }
        return ok;
    }
    bool save(string plain)const{
        string bytes;bool ok=crypt(true,plain,bytes);wipe(plain);if(!ok)return false;
        string path=root+"lichess.vault",temp=path+".tmp";
        FILE* f=fopen(temp.c_str(),"wb");if(!f)return false;
        ok=fwrite(bytes.data(),1,bytes.size(),f)==bytes.size();
        if(fclose(f)||!ok){remove(temp.c_str());return false;}
        const auto backup=path+".bak";
        struct stat st{};bool had=stat(path.c_str(),&st)==0;
        if(had){
            remove(backup.c_str());
            if(rename(path.c_str(),backup.c_str())){remove(temp.c_str());return false;}
        }
        if(rename(temp.c_str(),path.c_str())){
            if(had)rename(backup.c_str(),path.c_str());
            remove(temp.c_str());return false;
        }
        remove(backup.c_str());
        return true;
    }
};
}