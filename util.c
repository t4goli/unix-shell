#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include "util.h"

static char buf[1024];
static int bl=0;

static char *chk(const char *d,const char *x){
    int L=strlen(d)+strlen(x)+2;
    char *p=malloc(L);
    memcpy(p,d,strlen(d)+1);
    strcat(p,"/");
    strcat(p,x);
    if(access(p,X_OK)==0)return p;
    free(p);
    return 0;
}

char *util_fpr(const char *x){
    char *p=chk("/usr/local/bin",x);
    if(p)return p;
    p=chk("/usr/bin",x);
    if(p)return p;
    p=chk("/bin",x);
    if(p)return p;
    return 0;
}

void util_ftk(char **t,int n){
    for(int i=0;i<n;i++)free(t[i]);
    free(t);
}

int util_rl(int fd,char **ln){
    int sz=128,n=0;
    char *out=malloc(sz);
    int nl=-1;
    if(bl>0){
        for(int i=0;i<bl;i++){
            if(buf[i]=='\n'){nl=i;break;}
        }
        if(nl>=0){
            int k=nl+1;
            if(sz<=k){sz=k+1;out=realloc(out,sz);}
            memcpy(out,buf,k);
            out[k]=0;
            memmove(buf,buf+k,bl-k);
            bl-=k;
            *ln=out;
            return 1;
        }
        if(sz<=bl+1){sz=bl+2;out=realloc(out,sz);}
        memcpy(out,buf,bl);
        n=bl;
        bl=0;
    }
    while(1){
        char tmp[256];
        int r=read(fd,tmp,256);
        if(r<=0)break;
        int pos=-1;
        for(int i=0;i<r;i++){
            if(tmp[i]=='\n'){pos=i;break;}
        }
        if(pos>=0){
            int need=n+pos+1;
            if(sz<=need){sz=need+1;out=realloc(out,sz);}
            memcpy(out+n,tmp,pos+1);
            n+=pos+1;
            out[n]=0;
            int rem=r-(pos+1);
            if(rem>0){
                memcpy(buf,tmp+pos+1,rem);
                bl=rem;
            }
            *ln=out;
            return 1;
        }
        int need=n+r;
        if(sz<=need+1){sz=need+r+2;out=realloc(out,sz);}
        memcpy(out+n,tmp,r);
        n+=r;
    }
    if(n==0){free(out);return 0;}
    out[n]=0;
    *ln=out;
    return 1;
}

char *util_sdup(const char *s){
    int n=strlen(s);
    char *p=malloc(n+1);
    memcpy(p,s,n+1);
    return p;
}

int util_sicmp(const char *a,const char *b){
    while(*a&&*b){
        char x=(*a>='A'&&*a<='Z')?*a+32:*a;
        char y=(*b>='A'&&*b<='Z')?*b+32:*b;
        if(x!=y)return(unsigned char)x-(unsigned char)y;
        a++;b++;
    }
    return(unsigned char)*a-(unsigned char)*b;
}
