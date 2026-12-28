static struct row night_rows[2][17],night_choices[2][2];
static const char night_path[]="/opt/usr/.nx500-night-v4";
static unsigned night_mode;
static void night_display(int ok){
    for(unsigned i=0;i<2;i++){
        struct row *r=night_rows[i]+3;
        r->children=(word)night_choices[night_mode];
        r->title=(word)(!ok?"Night-v4 · 未确认":night_mode?"Night-v4 · 开启":"Night-v4 · 关闭");
    }
}
static void night_install(struct row *first,struct row *last){
    for(unsigned i=0;i<2;i++){
        struct row *src=(struct row *)(0x53b5a8+i*0x240);
        if(src[2].domain!=0x113 || src[2].title!=0x4035bc || src[2].children!=0x481334)return;
        for(unsigned k=0;k<16;k++)night_rows[i][k+(k>2)]=src[k];
        for(unsigned k=0;k<2;k++)night_choices[i][k]=(struct row){(word)(k?"开启":"关闭"),0,config_key,k^i,0,{0}};
        night_rows[i][3]=(struct row){0,0,config_key,2,0,{0}};
    }
    unsigned saved=read_preference(night_path,2);
    night_mode=saved && night_set(1);
    night_display(night_mode==saved);
    for(struct row *r=first;r<last;r++)for(unsigned i=0;i<2;i++)
        if(r->count==16 && r->children==0x53b5a8+i*0x240){
            r->children=(word)night_rows[i];
            r->count=17;
        }
}
static int night_commit(int token){
    word visible=*(const volatile word *)0x534e80;
    for(unsigned i=0;i<2;i++)if(visible==(word)night_choices[i]){
        if((unsigned)token<=1){
            unsigned desired=i^token;
            int ok=night_set(desired);
            if(ok){
                night_mode=desired;
                ok=write_preference(desired,night_path,"/opt/usr/.nx500-night-v4.new");
            }
            night_display(ok);
        }
        return 1;
    }
    return 0;
}
