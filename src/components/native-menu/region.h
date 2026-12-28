#include "../zone.h"
enum {af_key=0xe4, af_tag=0x6f420000};
static const char area_label[]="区域识别";
static const char *const zone_names[]={"","区域识别 · 左眼","区域识别 · 新人脸","区域识别 · 鸟类","区域识别 · 鸟头","区域识别 · 动物","区域识别 · 动物头","区域识别 · 右眼"};
static struct fn_list *const af_list=(void*)0x4947e4;
static struct fn_row *const af_original=(void*)0x5b96c8;
static struct fn_row af_rows[7];
static int opening;
static struct row area_main[10];
static void zone_main_init(void){
    struct row *src=(void*)0x48dfe0;
    if(src[0].domain!=af_key||src[2].count!=2)return;
    for(int i=0;i<3;i++)area_main[i]=src[i];
    for(int i=1;i<8;i++){
        int m=choice_mode[i];
        area_main[i+2]=(struct row){(word)zone_names[m],(word)fn_icons[m],af_key,i+2,0,{0,(word)fn_icons[m],(word)fn_icons[m],0}};
    }
    /* Update both the template and any live camera tab copied before Fn. */
    struct row *base=(void*)0x4873c8;
    if(base->domain==af_key&&base->children==(word)src){
        base->children=(word)area_main;base->count=10;
    }
    for(struct row *tab=(void*)0x47cf78;tab<(struct row*)0x47dc20;tab++){
        if(tab->children<0x5396b8||tab->children>=0x53b3b0||tab->count>32||
           tab->children+tab->count*36>0x53b3b0)continue;
        struct row *rows=(void*)tab->children;
        for(word i=0;i<tab->count;i++)if(rows[i].domain==af_key&&rows[i].children==(word)src){
            rows[i].children=(word)area_main;rows[i].count=10;
        }
    }
}
static struct fn_list *zone_list(void){
    if(af_list->rows==af_rows)af_list->rows=af_original;
    struct fn_list *l=fn_oem_rows(0);
    if(l!=af_list||l->key!=af_key||l->rows!=af_original||!l->count||l->count>3)return l;
    word n=l->count;
    int ok=0;
    for(word i=0;i<n;i++){
        af_rows[i]=af_original[i];
        if(!af_rows[i].value&&af_rows[i].enabled)ok=1;
    }
    if(!ok)return l;
    if(opening){
        l->title=area_label;
        for(int i=1;i<8;i++){
            int m=choice_mode[i];
            af_rows[i-1]=(struct fn_row){fn_icons[m],af_tag+m,eye_action[m],1,0,0,area_label};
            if(m==area_choice)l->initial=l->current=i-1;
        }
        l->count=l->enabled_count=7;
    }else{
        l->title=(void*)0x402a40;
        af_rows[n]=(struct fn_row){fn_icons[area_choice],af_tag,zone_names[area_choice],1,1,0,area_label};
        if(area_on)l->initial=l->current=n;
        l->count++;l->enabled_count++;
    }
    l->rows=af_rows;
    return l;
}
static int area_selected(void){
    return *(struct fn_list *volatile*)0x5a296c==af_list && af_list->rows==af_rows &&
        af_list->current<af_list->count && af_rows[af_list->current].value==af_tag;
}
static int zone_open(void){
    if(!area_selected())return 0;
    ((void(*)(void))0x3447bc)();
    opening=1;
    ((void(*)(int))0x3494cc)(0);
    opening=0;
    return 1;
}
#define NAKED __attribute__((naked,noinline))
NAKED static int original_ok(void *a,void *b){
    __asm__ volatile("push {r4-r7,lr}\nsub sp,sp,#0x114\nmovw ip,#0x4db0\nmovt ip,#0x2a\nbx ip");
}
NAKED static int original_up(void *a,void *b){
    __asm__ volatile("push {r3-r5,lr}\nmovw ip,#0x48f4\nmovt ip,#0x34\nblx ip\nmovw ip,#0x4a88\nmovt ip,#0x2a\nbx ip");
}
NAKED static int original_touch(void *a,void *b){
    __asm__ volatile("push {r3-r7,lr}\nmov r6,r0\nmovw ip,#0x4258\nmovt ip,#0x2a\nbx ip");
}
static int zone_ok(void *a,void *b){return zone_open()?1:original_ok(a,b);}
static int zone_up(void *a,void *b){return zone_open()?1:original_up(a,b);}
static int zone_touch(void *a,void *b){
    if(*(struct fn_list *volatile*)0x5a296c==af_list && af_list->rows==af_rows && af_list->widget){
        int i=((int(*)(void))0x344bc8)();
        if((word)i<af_list->count&&af_rows[i].value==af_tag){
            af_list->current=i;return zone_open();
        }
        if((word)i<af_list->count && af_rows[i].enabled){
            af_list->current=i;
            fn_oem_set(9,0,1,0);
            return 0;
        }
    }
    return original_touch(a,b);
}
NAKED static void original_resize(void *state,int dir){
    __asm__ volatile("push {r4-r10,lr}\nsub sp,sp,#0x110\nmovw ip,#0x7bb8\nmovt ip,#0x2d\nbx ip");
}
static void region_resize(void *state,int dir){
    int base=*(volatile int*)0x4c76a8;
    struct extension *l=published;
    if(!area_on || (unsigned)base>4 || (dir!=0x3f0 && dir!=0x3f1) || !l || !l->set_eye){
        original_resize(state,dir);return;
    }
    int step=zone_step(base),next=step+(dir==0x3f0?1:-1);
    if((unsigned)next>12)return;
    if(l->set_eye(-180-next)!=1)return;
    __atomic_store_n(&zone_tag,next+1,__ATOMIC_RELEASE);
    if((next+1)/3!=base)original_resize(state,dir);
    else ((void(*)(void*))0x2d6b18)(state);
}
/* The selection square is an editor handle, independent of the metering zone. */
typedef int (*convert_fn)(int);
static struct zone_rect overlay(int edit){
    const int *v=(const int*)0x4c7698;
    int x=edit?v[0]:fn_read_value(0xe5),y=edit?v[1]:fn_read_value(0xe6);
    int s=edit?v[4]:fn_read_value(0xe9);
    if(!edit&&fn_read_value(0x835)==0)x=720-x-fn_read_value(0xe7);
    int turn=((int(*)(int))0x1d1184)(0)-1;
    struct zone_rect r=zone_rect_for(x,y,s,turn);
    r.x=((convert_fn)0x300e90)((r.x*15+5)/11);
    r.y=((convert_fn)0x300f50)((r.y*15+5)/11);
    r.w=((convert_fn)0x301010)((r.w*15+5)/11);
    r.h=((convert_fn)0x3010cc)((r.h*15+5)/11);
    return r;
}
NAKED static void orig_draw(int x,int y,int w,int h,int c,int lock,int show){
    __asm__ volatile("push {r4-r8,r10,lr}\nsub sp,sp,#0x4f0\nmovw ip,#0x314\nmovt ip,#0x36\nbx ip");
}
NAKED static void orig_edit(int x,int y,int w,int h,int c,int show,int small){
    __asm__ volatile("push {r4-r8,lr}\nsub sp,sp,#0x110\nmovw ip,#0x1cd4\nmovt ip,#0x30\nbx ip");
}
static int zone_sprite,mf_visible;
static unsigned grid_result,aggregate_result;
NAKED static void stock_corners(int x,int y,int w,int h){
    __asm__ volatile("push {r4-r11,lr}\nsub sp,sp,#20\nmovw ip,#0x2854\nmovt ip,#0x35\nbx ip");
}
static void zone_corners(int x,int y,int w,int h){
    /* The border belongs to 0x277. Do not pack another four corners into
       the multi-AF results grid after each mask or CAF update. */
    if(area_on && !mf_visible && !*(volatile unsigned char*)0x5bc190)return;
    stock_corners(x,y,w,h);
}
static int metering_zone;
static unsigned used_zone_meter;
static void zone_hide(void);
static int still_preview(void);
static void zone_show(struct zone_rect);
static void zone_draw(int x,int y,int w,int h,int c,int lock,int show){
    if(area_on && show && !lock && (word)__builtin_return_address(0)==0x360618){
        zone_show(overlay(0));return;
    }
    orig_draw(x,y,w,h,c,lock,show);
}
static int region_feedback(void);
static int region_point_display(void){
    return area_on && !*(volatile unsigned char*)0x5bc190 &&
        (unsigned)fn_read_value(0xe3)<=1 && fn_read_value(0x27a)!=6;
}
static void zone_edit(int x,int y,int w,int h,int c,int show,int small){
    word pc=(word)__builtin_return_address(0);
    if(area_on && !mf_visible && (pc==0x352cac || pc==0x352d70) && show==1){
        if(!metering_zone)return;
        aggregate_result=1;
    }else if(show==1 && !small)aggregate_result=0;
    if(area_on && show && (pc==0x2d6c74 || pc==0x360ccc || pc==0x360dc8 || pc==0x360d74 || pc==0x3628a0)){
        if(pc==0x360ccc && c==1 && !metering_zone && region_feedback()==2)orig_edit(x,y,w,h,c,show,0);
        zone_show(overlay(pc==0x2d6c74));return;
    }
    /* A stock result must not replace the custom texture in slot 0x277. */
    if((area_on||mf_visible) && small && show && zone_sprite && still_preview())small=0;
    else if(small && show)zone_sprite=0;
    orig_edit(x,y,w,h,c,show,small);
}
/* The factory face property must stay live for the capture callback. Substitute
 * only the UI reads that gate AF-area availability and Selection AF editing.
 * Each stub recreates the original BL return address. No global getter hook. */
__attribute__((used,noinline)) static int zone_ui_read(int key){
    if(__atomic_load_n(&area_on,__ATOMIC_ACQUIRE))return 0;
    return fn_read_value(key);
}
#define ZONE_UI_STUB(name,key,lo,hi) \
NAKED static void name(void){__asm__ volatile( \
    "movw r0,#" #key "\nmovw lr,#" #lo "\nmovt lr,#" #hi "\nb zone_ui_read");}
ZONE_UI_STUB(area_enable,0x1fb,0x9fe8,0x27)
ZONE_UI_STUB(area_ok,0xe4,0x3e2c,0x24)
ZONE_UI_STUB(area_dial,0xe4,0x45f0,0x24)
/* A bulk reapply is not an editor read. Only mask it in preview. */
__attribute__((used,noinline)) static int zone_position_read(void){
    return metering_zone?fn_read_value(af_key):zone_ui_read(af_key);
}
NAKED static void area_position(void){
    __asm__ volatile("movw lr,#0x2664\nmovt lr,#0x28\nb zone_position_read");
}
#undef ZONE_UI_STUB


static word sprite_owner;
static struct zone_rect packed;
static int still_preview(void){
    return *(volatile word*)0x4b17e0==0x4c7838 && *(volatile word*)0x4c7838==0x3fbc78 &&
        !*(volatile word*)0x4a4bcc && !*(volatile unsigned char*)0x5bc190;
}
/* Only skip the two OEM clears of the shared small-selection sprite.
   All other focus items continue to use the factory drawing code. */
__attribute__((used,noinline)) static void sprite_clear(void){
    if(zone_sprite && (mf_visible || (area_on && still_preview())))return;
    zone_sprite=0;
    ((void(*)(int,int))0xb4a28)(0x277,0);
}
NAKED static void clear_selection(void){
    __asm__ volatile("movw lr,#0x1d14\nmovt lr,#0x30\nb sprite_clear");
}
NAKED static void clear_large(void){
    __asm__ volatile("movw lr,#0x1eb8\nmovt lr,#0x30\nb sprite_clear");
}
static void zone_hide(void){
    if(sprite_owner){
        sprite_owner=0;
        ((void(*)(int,int))0xb4a28)(0x277,0);
        ((void(*)(int,const char*))0xbd06c)(0x277,(const char*)0x3ea8f8);
        zone_sprite=0;
    }
}
static void zone_show(struct zone_rect r){
    if(r.w<=0||r.h<=0)return;
    word owner=((word(*)(int))0xb458c)(0x23a);
    if(!owner){
        zone_sprite=0;
        orig_edit(r.x,r.y,r.w,r.h,0,1,1);
        owner=((word(*)(int))0xb458c)(0x23a);
        if(!owner)return;
    }
    int fresh=!zone_sprite || sprite_owner!=owner;
    if(mf_visible && (fresh || !((int(*)(int))0xb4918)(0x23a))){
        ((void(*)(int,int))0xb4a28)(0x23a,1);
        ((void(*)(int))0xb4b54)(0x23a);
    }
    if(fresh)((void(*)(int,const char*))0xbd06c)(0x277,mf_visible==2?"03.common/mf_move.png":mf_visible?"03.common/mf_pos.png":"03.common/nxl_zone.png");
    if(fresh||packed.x!=r.x||packed.y!=r.y||packed.w!=r.w||packed.h!=r.h){
        ((void(*)(int,int,int,int,int))0xc42c0)(0x277,r.x,r.y,r.w,r.h);
        packed=r;sprite_owner=owner;
    }
    if(fresh||!((int(*)(int))0xb4918)(0x277))
        ((void(*)(int,int))0xb4a28)(0x277,1);
    if(mf_visible && fresh)((void(*)(int))0xb4b54)(0x277);
    zone_sprite=1;
}
/* Stock still AF/AE request. Preserve lock type, AF-S/C and all other callers. */
NAKED static int stock_lock(int type,int flags){
    __asm__ volatile("push {r3-r5,lr}\nmov r5,r0\nmovw ip,#0xbbbc\nmovt ip,#0x1e\nbx ip");
}
static unsigned touch_pending;
/* Capture task: commit the OEM selection coordinates without switching to
 * touch AF, tracking or touch shutter. Leave all OSD calls on the UI timer. */
__attribute__((used,noinline)) static int region_touch_commit(int state,int x,int y,int write){
    if(!__atomic_load_n(&area_on,__ATOMIC_ACQUIRE) || (state!=1 && state!=9) ||
       *(volatile unsigned char*)0x5bc190 || fn_read_value(0xe3)>=3 ||
       (unsigned)x>=720 || (unsigned)y>=480)return 0;
    if(write){
        ((void(*)(int,int))0x1ffaec)(0xe5,x);
        ((void(*)(int,int))0x1ffaec)(0xe6,y);
    }
    struct extension *l=published;
    if(l && l->set_eye)l->set_eye(-172);
    __atomic_store_n(&touch_pending,1,__ATOMIC_RELEASE);
    return 1;
}
NAKED static void region_touch_point(void){
    __asm__ volatile("mov r0,r7\nmov r1,r6\nmov r2,r5\nmov r3,#0\nbl region_touch_commit\n"
        "cmp r0,#0\nmovwne ip,#0x235c\nmovtne ip,#0x10\nbxne ip\n"
        "mov r0,#0xf1\nmovw lr,#0xf8fc\nmovt lr,#0xf\nmovw ip,#0xf988\nmovt ip,#0x1f\nbx ip");
}
NAKED static void region_touch_move(void){
    __asm__ volatile("mov r0,r5\nmov r1,r6\nmov r2,r7\nmov r3,#1\nbl region_touch_commit\n"
        "cmp r0,#0\nmovwne ip,#0x235c\nmovtne ip,#0x10\nbxne ip\n"
        "mov r0,r5\nmov r1,r8\nmovw ip,#0xfcdc\nmovt ip,#0xf\nbx ip");
}
static int region_feedback(void){
    struct extension *l=published;
    return l && l->set_eye ? l->set_eye(-171):0;
}

static void zone_attributes(int key,int value);
static void meter_value(int k,int v){((void(*)(int,int))0x281fac)(k,v);}
static int restore_face_priority,prior_style,prior_zone[5];
static struct zone_rect meter_roi;
static int single_meter, saved_face_mode;
NAKED static void original_cell(int i,int x,int y,int w,int h,int color,int style,int show){
    __asm__ volatile("push {r4-r7,lr}\nsub sp,sp,#12\nmovw ip,#0xe87c\nmovt ip,#0x2f\nbx ip");
}
static void region_cell(int i,int x,int y,int w,int h,int color,int style,int show){
    if(show==1 && area_on && metering_zone)grid_result=1;
    if(show==1 && metering_zone && area_on){
        struct zone_rect r=meter_roi;
        if(fn_read_value(0x835)==0)r.x=720-r.x-r.w;
        int left=((convert_fn)0x300e90)(r.x),top=((convert_fn)0x300f50)(r.y);
        int right=left+((convert_fn)0x301010)(r.w),bottom=top+((convert_fn)0x3010cc)(r.h);
        /* Preserve the reported centre. Never translate a global mask into a zone mask. */
        const int *grid=(const int*)0x4b0f10;
        int sw=((convert_fn)0x301010)(grid[0x5c/4]),sh=((convert_fn)0x3010cc)(grid[0x60/4]);
        if(sw>0 && w>sw){x+=(w-sw)/2;w=sw;}
        if(sh>0 && h>sh){y+=(h-sh)/2;h=sh;}
        /* Gate on the AF sample centre, never crop its stock glyph. */
        int cx=x+w/2,cy=y+h/2;
        if(cx<left || cx>=right || cy<top || cy>=bottom || w<=0 || h<=0)show=0;
    }
    original_cell(i,x,y,w,h,color,style,show);
}
static struct zone_rect meter_window(void){
    struct zone_rect r=zone_rect_for(fn_read_value(0xe5),fn_read_value(0xe6),fn_read_value(0xe9),0);
    /* Same rounding as overlay(), before display mirroring or OSD scaling. */
    return (struct zone_rect){(r.x*15+5)/11,(r.y*15+5)/11,(r.w*15+5)/11,(r.h*15+5)/11,0};
}
/* MultiAFState selects 2 for the small zone and 1 for the large one.
   Use 35 cells when both strides reach 30 preview pixels. Keep all four
   coordinates independent from the fixed 114x131 and 265x218 presets. */
static int meter_profile(struct zone_rect r){
    return r.w>=210 && r.h>=150 ? 1 : 2;
}
/* Use the measured start (0x247) and OEM mask. Adapt only local stride
 * and glyph inset, never the shared grid constants or the selected bits. */
__attribute__((used,noinline)) static int area_pitch(int *frame,int inset){
    if(!area_on || !metering_zone || mf_visible)return inset;
    struct zone_rect r=meter_roi;
    if(r.w<131 || r.h<87 || r.w>466 || r.h>311)return inset;
    int small=meter_profile(r)==2;
    static const unsigned sizes[][2]={
#include "../pitch.h"
    };
    unsigned key=r.w+(r.h<<10)+((1+small)<<20),v=0;
    for(int i=0;i<13;i++)if(sizes[i][0]==key){v=sizes[i][1];break;}
    if(!v)return inset;
    int dx=v&255,dy=(v>>8)&255;
    frame[0x24/4]=dx;frame[0x28/4]=dy;
    const int *grid=(const int*)0x4b0f10;
    int w=grid[0x5c/4],h=grid[0x60/4];
    if(w<=0 || h<=0)return inset;
    frame[0x1c/4]=dy/2-h/2;
    return dx/2-w/2;
}
NAKED static void area_pitch_site(void){
    __asm__ volatile("mov r0,sp\nmov r1,r10\nbl area_pitch\nmov r10,r0\n"
        "movw r0,#0x247\nmovw lr,#0x2ef0\nmovt lr,#0x35\nmovw ip,#0xf988\nmovt ip,#0x1f\nbx ip");
}
/* The stock zone builder replaces width/height with a size-table entry.
   Override only the active recognition transaction, immediately before 0x9a.
   The ordinary zone, multi-AF, touch and selection paths keep their data. */
__attribute__((used,noinline)) static void apply_meter_bounds(int *args){
    if(!metering_zone || !area_on || args[0]!=720 || args[1]!=480 || (args[6]!=1 && args[6]!=2))return;
    struct zone_rect r=meter_roi;
    if(r.x<0 || r.y<0 || r.w<=0 || r.h<=0 ||
       r.w>720-r.x || r.h>480-r.y)return;
    args[2]=r.x;args[3]=r.y;args[4]=r.w;args[5]=r.h;args[6]=meter_profile(r);
}
NAKED static void meter_bounds_site(void){
    __asm__ volatile("add r0,sp,#0x114\nbl apply_meter_bounds\nmov r0,#0x9a\nadd r1,sp,#0x114\n"
        "movw ip,#0xa62c\nmovt ip,#0x1e\nbx ip");
}
static void zone_meter_end(void){
    if(!metering_zone)return;
    metering_zone=0;
    meter_value(af_key,0);
    for(int i=0;i<5;i++)meter_value(0x1e5+i,prior_zone[i]);
    if(single_meter){
        meter_value(fn_face_key,saved_face_mode);
        zone_attributes(fn_face_key,saved_face_mode);
        single_meter=0;
    }else zone_attributes(af_key,0);
    if(restore_face_priority && fn_read_value(0x2ac)!=1 && fn_read_value(fn_face_key)==1)
        ((void(*)(int))0xe9c68)(1);
    if(fn_read_value(0x241)==1)meter_value(0x241,prior_style);
    restore_face_priority=0;
}
static void zone_meter_begin(void){
    struct zone_rect r=meter_window();
    if(!metering_zone){
        for(int i=0;i<5;i++)prior_zone[i]=fn_read_value(0x1e5+i);
        prior_style=fn_read_value(0x241);
        restore_face_priority=fn_read_value(0x2ac)==1;
        single_meter=fn_read_value(0xe3)==0;
        __atomic_store_n(&used_zone_meter,1,__ATOMIC_RELEASE);
        metering_zone=1;
        if(single_meter){
            saved_face_mode=fn_read_value(fn_face_key);
            /* No engine restart, UI event or DB write on the shutter path. */
            meter_value(fn_face_key,0);
        }
    }
    /* The OEM FD priority switch (attribute 7) is separate from
       UI_Mm_Camera_Alg_Fd. Keep AF-C running for reacquisition. */
    if(fn_read_value(0x2ac)==1){restore_face_priority=1;((void(*)(int))0xe9c68)(0);}
    meter_roi=r;
    meter_value(0x1e5,r.x);meter_value(0x1e6,r.y);
    meter_value(0x1e7,r.w);meter_value(0x1e8,r.h);meter_value(0x1e9,meter_profile(r));
    meter_value(af_key,1);
    /* Same transaction as switching to OEM zone AF: e4, f5, user-spec
       position and ratio, then camera ioctl 0x9a, before lock. */
    if(single_meter)zone_attributes(fn_face_key,0);
    else zone_attributes(af_key,1);
    meter_value(0x241,1);
}
/* GUI timer only. Drop the previous exposure's results once, never
   clear a new recognition result or the live zone sprite. */
static void zone_clear_result(void){
    if(grid_result){
        grid_result=0;
        if(((word(*)(int))0xb458c)(0x212))((void(*)(int))0xb47ac)(0x212);
    }
    if(aggregate_result){
        aggregate_result=0;
        if(region_feedback()!=2)orig_edit(0,0,0,0,0,0,0);
    }
}
static void zone_meter_move(void){
    struct zone_rect r=meter_window();
    if(r.x!=meter_roi.x || r.y!=meter_roi.y || r.w!=meter_roi.w || r.h!=meter_roi.h){zone_clear_result();zone_meter_begin();}
}
static int entering_area,quiet_afs;
static int single_area(void){
    return (__atomic_load_n(&area_on,__ATOMIC_ACQUIRE)||entering_area) &&
        !*(volatile unsigned char*)0x5bc190 && fn_read_value(0xe3)==0 && fn_read_value(0x27a)!=6;
}
NAKED static int stock_caf(int on){
    __asm__ volatile("push {r4,lr}\nsub sp,sp,#0x120\nmovw ip,#0x7248\nmovt ip,#0x1e\nbx ip");
}
static int zone_caf(int on){
    return stock_caf(on && single_area()?0:on);
}
static void sync_single(void){
    int quiet=single_area();
    if(quiet&&!quiet_afs)stock_caf(0);
    quiet_afs=quiet;
}
static int zone_lock(int type,int flags){
    int shutter=(word)__builtin_return_address(0)==0xf7db4;
    /* OEM get_lock3a_param_string: bit 0 is metering, bit 1 is focusing. */
    if(!shutter && !metering_zone && (flags&2) && single_area()){
        flags &= ~2;
        if(!flags)return 0;
    }
    if(shutter && area_on && region_point_display() &&
       ((flags&2) || ((flags&1) && fn_read_value(0xe3)==1))){
        if(region_feedback()==2)zone_meter_end();
        else zone_meter_begin();
    }
    int result=stock_lock(type,flags);
    if(!metering_zone && shutter && (flags&2) && !*(volatile unsigned char*)0x5bc190 &&
       fn_read_value(0xe3)==1 && fn_read_value(fn_face_key)==1 &&
       fn_read_value(0x27a)!=6 && region_feedback()==2)stock_caf(1);
    return result;
}
