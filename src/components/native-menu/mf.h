/* NX500, stills only. Share a single aligned command with the guarded
   setupMfWindowInfo extension. No access to the lens or AF preference. */
static volatile word *mf_slot;
static word mf_pos=68|(30<<10);
static int mf_editing,mf_retry;
static void *mf_timer;
static long fn_syscall3(long,long,long,long);
static int mf_bind(void){
    if(mf_slot)return 1;

    int fd=fn_syscall3(5,(long)"/dev/mem",0x101002,0);
    if(fd<0)return 0;
    register word a __asm__("r0")=0,b __asm__("r1")=4096,c __asm__("r2")=3;
    register word d __asm__("r3")=1,e __asm__("r4")=fd,f __asm__("r5")=0x80b84;
    register word nr __asm__("r7")=192;
    __asm__ volatile("svc 0":"+r"(a):"r"(b),"r"(c),"r"(d),"r"(e),"r"(f),"r"(nr):"memory","cc");
    word addr=a;
    fn_syscall3(6,fd,0,0);
    if(!addr||addr>=0xfffff001u)return 0;
    volatile word *p=(volatile word*)(addr+0xfc0);
    if(p[-2]!=0x4d463732||p[-1]!=0x57200000){fn_syscall3(91,addr,4096,0);return 0;}
    mf_slot=p;return 1;
}
static int mf_zoom(void){
    if(*(volatile word*)0x4b17e0!=0x4c7838 || *(volatile word*)0x4c7838!=0x3fbc78 ||
       *(volatile unsigned char*)0x5bc190 || fn_read_value(0xe3)!=3 || fn_read_value(0x27a)==6)return 0;
    /* Lens callbacks 24/25 at 0x21ae3c and 0x21ae58 toggle the actual
       enlargement flag. The selected ratio remains set even at 1x. */
    if(fn_read_value(0x284)==1)return 0;
    int mode=fn_read_value(0xf2);
    return mode==1?5:mode==2?8:0;
}
static void mf_commit(int ix,int iy){
    word pos=zone_bound(ix,132)|(zone_bound(iy,58)<<10);
    __atomic_store_n(&mf_pos,pos,__ATOMIC_RELEASE);
    if(mf_slot){*mf_slot=0x57200000u|pos;__asm__ volatile("dmb sy":::"memory");}
}
static int mf_refresh(void *unused){
    (void)unused;
    int z=mf_zoom();
    if(!z){
        if(mf_visible){zone_hide();mf_visible=0;}
        mf_editing=mf_retry=0;
        if(mf_slot && fn_read_value(0xe3)!=3 && *mf_slot)*mf_slot=0;
        return 1;
    }
    /* A cold /dev/mem or RTOS startup must never disable the overlay.
       Keep the stock centre until a verified mailbox can take input. */
    if(!mf_slot){
        if(!mf_retry){if(!mf_bind())mf_retry=9;}
        else --mf_retry;
    }
    word p=__atomic_load_n(&mf_pos,__ATOMIC_ACQUIRE);
    if(mf_slot && *mf_slot!=(0x57200000u|p))*mf_slot=0x57200000u|p;
    int dx=((int)(p&1023)-68)*32,dy=((int)(p>>10)-30)*48;
    if(!fn_read_value(0x835))dx=-dx;
    int x=360+(dx+(dx<0?-4:4))/9,y=240+(dy+(dy<0?-4:4))/9;
    int w=z==5?144:90,h=z==5?96:60;
    int style=mf_editing?2:1;
    if(style!=mf_visible){zone_sprite=0;mf_visible=style;}
    zone_show((struct zone_rect){((convert_fn)0x300e90)(x-w/2),((convert_fn)0x300f50)(y-h/2),
        ((convert_fn)0x301010)(w),((convert_fn)0x3010cc)(h),0});
    return 1;
}
NAKED static int preview_original(void *a,void *b){
    __asm__ volatile("push {r4-r6,lr}\nmov r6,r0\nmovw ip,#0xf8e8\nmovt ip,#0x2e\nbx ip");
}
static void mf_start(void){
    if(!mf_timer)mf_timer=((void*(*)(double,int(*)(void*),void*))0xace8c)(0.1,mf_refresh,0);
 }
static int preview_dispatch(void *a,void *b){
    mf_start();
    return preview_original(a,b);
}
NAKED static int mf_original_enter(void *self){
    __asm__ volatile("push {r4-r6,lr}\nsub sp,sp,#0x120\nmovw ip,#0x8278\nmovt ip,#0x2e\nbx ip");
}
static int mf_enter(void *self){
    int ret=mf_original_enter(self);
    mf_start();
    if(mf_visible)zone_sprite=0;
    return ret;
}
NAKED static void mf_original_distance(int show){
    __asm__ volatile("push {r4-r8,r10,lr}\nsub sp,sp,#0xc\nmovw ip,#0x80e8\nmovt ip,#0x35\nbx ip");
}
static void mf_distance(int show){
    mf_original_distance(show);
    mf_start();
    if(show && !mf_visible && mf_zoom())mf_refresh(0);
}
NAKED static void keys_original(const int *event){
    __asm__ volatile("push {r4-r6,lr}\nsub sp,sp,#0x110\nmovw ip,#0x3cd8\nmovt ip,#0x24\nbx ip");
}
static void mf_keys(const int *event){
    int k=event[1];
    if((unsigned)k<=4 && mf_slot && mf_zoom() && !fn_read_value(0x2c0)){
        if(k==4){
            if(event[2]==1)mf_editing=!mf_editing;
            return;
        }
        if(mf_editing){
            if(event[2]==1 || event[2]==2){
                word p=__atomic_load_n(&mf_pos,__ATOMIC_ACQUIRE);
                int dx=k==2?6:k==3?-6:0;
                mf_commit((int)(p&1023)+(fn_read_value(0x835)?dx:-dx),(int)(p>>10)+(k==0?-4:k==1?4:0));
            }
            return;
        }
    }
    keys_original(event);
}
__attribute__((used,noinline)) static int mf_tap(const short *point){
    if(!mf_zoom()||fn_read_value(0x2c0)||!mf_bind())return 0;
    int x=((convert_fn)0x301fd4)(point[1]),y=((convert_fn)0x302068)(point[0]);
    if((unsigned)x>720 || (unsigned)y>480)return 0;
    if(!fn_read_value(0x835))x=720-x;
    mf_commit((x*9-1064+16)/32,(y*9-720+24)/48);
    mf_editing=0;mf_refresh(0);
    return 1;
}
NAKED static void mf_touch(void){
    __asm__ volatile("mov r0,r5\nbl mf_tap\ncmp r0,#0\nmovwne ip,#0xee58\nmovtne ip,#0x2e\nbxne ip\n"
        "mov r0,#0xf1\nmovw lr,#0xeaa0\nmovt lr,#0x2e\nmovw ip,#0xf988\nmovt ip,#0x1f\nbx ip");
}
