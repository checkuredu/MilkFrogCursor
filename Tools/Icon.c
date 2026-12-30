// Compact, PNG-based .icns container, with explicit small and Retina variants.
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
static void word(FILE *f,int n) {
    unsigned int v=htonl(n);
    if(fwrite(&v,4,1,f)!=1) exit(1);
}
int main(void) {
    const char *keys[]={"icp4","ic11","icp5","ic12","ic07","ic08","ic09"};
    const char *names[]={"16x16","16x16@2x","32x32","32x32@2x","128x128","256x256","512x512"};
    FILE *out=fopen("Assets/Frog.icns","wb");
    if(!out) return 1;
    fwrite("icns",1,4,out);
    word(out,0);
    for(int i=0;i<7;i++){
        char file[128];
        snprintf(file,sizeof(file),"App.iconset/icon_%s.png",names[i]);
        FILE *in=fopen(file,"rb");
        if(!in) return 2;
        fseek(in,0,SEEK_END);
        long count=ftell(in);
        rewind(in);
        fwrite(keys[i],1,4,out);
        word(out,8+count);
        for(int j=0;j<count;j++)fputc(fgetc(in),out);
        fclose(in);
    }
    int size=(int)ftell(out);
    fseek(out,4,SEEK_SET);
    word(out,size);
    return fclose(out);
}
