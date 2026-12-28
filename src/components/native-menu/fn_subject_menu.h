/* NX500 Fn menu contracts for the camera application shipped in 1.70.
 * Included by native_menu.c so both entrances share the same committed mode.
 */
enum {
    fn_face_key = 0x1fb,
    fn_face_hotkey = 0x24,
    fn_list_type = 0,
    fn_subject_token = 0x6f410000,
    fn_stock_entries = 4,
    fn_max_entries = fn_stock_entries + focus_mode_count - 1
};

static const char *const fn_icons[focus_mode_count] = {
    [focus_stock] = "list icon/face detection/icon_fd_normal.png",
    [focus_yunet_face] = "list icon/face detection/nxl_fd_face.png",
    [focus_yunet_left_eye] = "list icon/face detection/nxl_fd_left_eye.png",
    [focus_yunet_right_eye] = "list icon/face detection/nxl_fd_right_eye.png",
    [focus_yunet_bird] = "list icon/face detection/nxl_fd_bird.png",
    [focus_bird_head] = "list icon/face detection/nxl_fd_bird_head.png",
    [focus_animal] = "list icon/face detection/nxl_fd_animal.png",
    [focus_animal_head] = "list icon/face detection/nxl_fd_animal_head.png"
};
static const char fn_help[] = "主体识别对焦";

struct fn_row {
    const char *icon;
    word value;
    const char *title;
    word enabled;
    word submenu;
    word widget;
    const char *help;
};

struct fn_list {
    word widget;
    struct fn_row *rows;
    word count;
    word source_count;
    word enabled_count;
    word key;
    word current;
    word initial;
    const char *title;
};

struct fn_button_row {
    const char *icon;
    word value;
    const char *title;
    word rest[66];
};

struct fn_button_list {
    word id;
    struct fn_button_row *rows;
    word count;
    word current;
    word object;
    word extra;
};

_Static_assert(sizeof(struct fn_row) == 0x1c, "hotkey row");
_Static_assert(sizeof(struct fn_list) == 0x24, "hotkey list");
_Static_assert(sizeof(struct fn_button_row) == 0x114, "smart panel row");
_Static_assert(sizeof(struct fn_button_list) == 0x18, "smart panel list");

static int zone_wanted;
static int fn_locked(void){return area_on || zone_wanted>16;}
static struct fn_list *const fn_stock_list = (void *)0x494cf4;
static struct fn_row *const fn_stock_rows = (void *)0x5bb098;
static struct fn_button_list *const fn_primary = (void *)0x492eec;
static struct fn_button_row *const fn_primary_rows = (void *)0x5a1828;
static int (*const fn_read_value)(word) = (void *)0x1ff988;
static struct fn_row fn_rows[fn_max_entries];
static int fn_hooks_ready;

/* The replacements execute on the GUI thread. Replay the displaced ARM
 * prologues in the library's own executable section before continuing OEM code.
 */
__attribute__((naked, noinline)) static struct fn_list *fn_oem_rows(int key)
{
    __asm__ volatile("push {r4-r11,lr}\n"
                     "sub sp,sp,#0x124\n"
                     "movw ip,#0x5aa4\n"
                     "movt ip,#0x34\n"
                     "bx ip");
}

__attribute__((naked, noinline)) static void fn_oem_button(void *button)
{
    __asm__ volatile("push {r4-r8,lr}\n"
                     "sub sp,sp,#8\n"
                     "movw ip,#0x05bc\n"
                     "movt ip,#0x35\n"
                     "bx ip");
}

__attribute__((naked, noinline)) static void fn_oem_set(word action, word source, word key, word value)
{
    __asm__ volatile("push {r4-r8,r10,lr}\n"
                     "sub sp,sp,#0x114\n"
                     "movw ip,#0x3510\n"
                     "movt ip,#0x30\n"
                     "bx ip");
}

#include "region.h"
#include "mf.h"
static int fn_current_mode(void)
{
    struct extension *layout = published;
    return layout ? __atomic_load_n(&layout->mode,__ATOMIC_ACQUIRE) : focus_stock;
}

static struct fn_list *fn_build_rows(int key)
{
    if(fn_hooks_ready && key==0)return zone_list();
    if (!fn_hooks_ready || key != fn_face_hotkey)
        return fn_oem_rows(key);

    /* The native builder always filters the four OEM rows from its source
     * table into its own four-row scratch array. Do that with OEM storage.
     */
    if (fn_stock_list->rows == fn_rows)
        fn_stock_list->rows = fn_stock_rows;
    struct fn_list *list = fn_oem_rows(key);
    if (list != fn_stock_list || list->key != fn_face_key ||
        list->rows != fn_stock_rows || list->count > fn_stock_entries)
        return list;

    if(fn_locked()){
        fn_rows[0]=(struct fn_row){fn_icons[area_choice],1,zone_names[area_choice],0,0,0,area_label};
        list->rows=fn_rows;list->count=1;list->enabled_count=0;
        list->initial=list->current=0;
        return list;
    }
    word normal = list->count;
    for (word i = 0; i < list->count; ++i)
        if (fn_stock_rows[i].value == 1 && fn_stock_rows[i].enabled)
            normal = i;
    if (normal == list->count)
        return list;

    const int mode = fn_current_mode();
    word selected = list->current;
    word count = 0;
    for (word i = 0; i < list->count; ++i) {
        if (i != normal) {
            if (i == list->current)
                selected = count;
            fn_rows[count++] = fn_stock_rows[i];
            continue;
        }
        for (word k = 0; k < focus_mode_count; ++k) {
            const int choice = choice_mode[k];
            if (i == list->current && choice == mode)
                selected = count;
            const char *icon = choice == focus_stock ? fn_stock_rows[i].icon : fn_icons[choice];
            fn_rows[count++] = (struct fn_row){
                icon, fn_subject_token + (word)choice, eye_action[choice], 1, 0, 0, fn_help
            };
        }
    }
    list->rows = fn_rows;
    list->current = selected;
    /* initial holds the display index, not the OEM property value. */
    list->initial = selected;
    list->enabled_count += focus_mode_count - 1;
    list->count = count;
    return list;
}

static void fn_paint_button(void *button)
{
    word *fields = button;
    if(fn_hooks_ready&&fields&&fields[1]==1&&fields[2]==af_key&&fields[5]){
        struct fn_button_list *l=(void*)fields[5];
        if(l->rows&&l->count<=3)for(word i=0;i<l->count;i++){
            struct fn_button_row *r=&l->rows[i];
            if(!r->value){
                r->icon=area_on?fn_icons[area_choice]:(const char*)0x3dcc88;
                r->title=area_on?zone_names[area_choice]:(const char*)0x402c8c;
            }
        }
    }
    if (fn_hooks_ready && fields && fields[1] == 1 && fields[2] == fn_face_key) {
        struct fn_button_list *list = (void *)fields[5];
        if (list == fn_primary && list->rows == fn_primary_rows &&
            list->count <= fn_stock_entries) {
            const int mode = fn_current_mode();
            for (word i = 0; i < list->count; ++i) {
                struct fn_button_row *row = &list->rows[i];
                if (row->value == 1) {
                    row->icon = fn_icons[area_on?area_choice:mode];
                    row->title = area_on?zone_names[area_choice]:eye_action[mode];
                    break;
                }
            }
        }
    }
    fn_oem_button(button);
}

/* Timer runs on Ecore's GUI thread. Resolve the current view on every update,
 * and never retain a widget pointer across a transition back to live view.
 */
/* GUI-only observer. Use the same draw path as set_target(0), and only
   refresh on entry, pose change or a moved AF target, never while capturing. */
static void *zone_timer;
static int last_zone_dir=-1;
static struct row zone_controls[1];
static int zone_attempt,zone_delay,zone_ticks,zone_sync;
static void zone_property(int key,int value){
    word info[4]={5,3,(word)key,(word)value};
    ((void(*)(word*))0x1b901c)(info);
}
static void zone_attributes(int key,int value){
    ((void(*)(int,int))0x282678)(key,value);
}
static int saved_af,saved_fd,saved_pos[10],roi_pos[5],saved_valid,roi_valid;
static void copy_settings(int *values,int n,int write){
    for(int i=0;i<n;i++){
        int k=i<5?0xe5+i:0x1e5+i-5;
        if(write)((void(*)(int,int))0x1ffaec)(k,values[i]);
        else values[i]=fn_read_value(k);
    }
}
static void restore_settings(int keep){
    zone_meter_end();
    if(!saved_valid)return;
    if(keep){copy_settings(roi_pos,5,0);roi_valid=1;}
    copy_settings(saved_pos,10,1);
    saved_valid=0;
}
/* A miss restores FD priority on shutter release. Do not carry this
   override into an ordinary AF mode: UI_Reset_AF_Frame_State would
   select style 2 and the preview would delete the standard AF boxes. */
static int exit_frame_af=-1,exit_frame_ticks;
static void release_zone_priority(void){
    if(fn_read_value(fn_face_key)==0 && fn_read_value(0x2ac)==1)
        ((void(*)(int))0xe9c68)(0);
}
static int finish_zone_exit(void){
    if(exit_frame_af<0 || zone_wanted || entering_area || mf_visible)return 0;
    if(!still_preview() || fn_read_value(0x27a)!=1 || ((word(*)(void))0x129df4)()&0x30)
        return --exit_frame_ticks>0;
    if(fn_read_value(af_key)!=exit_frame_af || fn_read_value(fn_face_key)!=0 ||
       (unsigned)fn_read_value(0xe3)>1 || fn_read_value(0x23f)!=0)return 0;
    release_zone_priority();
    ((void(*)(const char*,int))0xe9e5c)("zone_preview",1);
    if(fn_read_value(0x241)==(exit_frame_af!=0))
        ((void(*)(int))0x360dd0)(0);
    return 0;
}
static int zone_redraw(void *unused){
    (void)unused;
    if(metering_zone && (fn_read_value(0x27a)==1 || fn_read_value(0xe3)>=2 ||
       fn_read_value(0x27a)==6 || *(volatile unsigned char*)0x5bc190)){
        zone_meter_end();last_zone_dir=-1;
    }
    if(!area_on){
        if(finish_zone_exit())return 1;
        exit_frame_af=-1;zone_timer=0;last_zone_dir=-1;return 0;
    }
    if(*(volatile word*)0x4b17e0!=0x4c7838 || *(volatile word*)0x4c7838!=0x3fbc78 ||
       *(volatile word*)0x4a4bcc || *(volatile unsigned char*)0x5bc190 ||
       fn_read_value(0x27a)==6 || fn_read_value(0xe3)==3 ||
       (((word(*)(void))0x129df4)()&0x30)){
        last_zone_dir=-1;return 1;
    }

    static int check_move;
    if(__atomic_exchange_n(&touch_pending,0,__ATOMIC_ACQ_REL)){
        last_zone_dir=-1;
        check_move=2;
    }
    if(check_move && !metering_zone && !zone_wanted && !--check_move && !region_feedback()){
        if(fn_read_value(fn_face_key)!=1)zone_property(fn_face_key,1);
        else zone_attributes(fn_face_key,1);
        zone_ticks=0;zone_sync=1;
    }
    sync_single();
    if(metering_zone){
        if(!quiet_afs && region_feedback()==2)zone_meter_end();
        else{
            if(!quiet_afs)zone_meter_move();
            if(!mf_visible)zone_show(overlay(0));
            last_zone_dir=-1;
            return 1;
        }
    }
    if(!metering_zone && !mf_visible)zone_clear_result();
    if(zone_sync<3 && !metering_zone && !zone_wanted && (zone_sync==2 || fn_read_value(0x27a)!=9) && ++zone_ticks>=(zone_sync==1?5:1)){
        zone_ticks=0;
        if(zone_sync==2){zone_property(fn_face_key,1);zone_attributes(fn_face_key,1);zone_sync=3;}
        else if(region_feedback())zone_sync=3;
        else{
            ++zone_sync;
            if(fn_read_value(fn_face_key)!=1)zone_property(fn_face_key,1);
            else if(zone_sync==2)zone_property(fn_face_key,0);
            else zone_attributes(fn_face_key,1);
        }
    }
    static int old_x,old_y,old_size;
    int x=fn_read_value(0xe5),y=fn_read_value(0xe6),size=fn_read_value(0xe9);
    if((unsigned)size<=4)size=zone_step(size);
    if(last_zone_dir<0||x!=old_x||y!=old_y||size!=old_size||
       !((int(*)(int))0xb4918)(0x277)){
        zone_show(overlay(0));
        last_zone_dir=0;old_x=x;old_y=y;old_size=size;
    }
    return 1;
}
static void *fn_refresh_timer;
static int af_after_exit=-1;
/* Only inspect widgets while the panel is live or completing layout. */
__attribute__((used,noinline)) static int fn_redirect(word *view,int live){
    if(!fn_locked())return 0;
    word n=view[0x24614/4],cur=view[0x24618/4];
    if(n>20 || cur>=n || !view[3+cur] || ((word*)view[3+cur])[2]!=fn_face_key)return 0;
    int dest=-1;
    for(word i=0;i<n;i++){
        word *item=(word*)view[3+i];
        if(!item || item[6] || item[2]==fn_face_key || !((int(*)(int))0x1ffb70)(item[2]))continue;
        if(dest<0)dest=i;
        if(item[2]==af_key){dest=i;break;}
    }
    if(dest<0)return 0;
    if(live)((void(*)(word*,int))0x33efbc)(view,dest);
    else view[0x24618/4]=dest;
    return 1;
}
NAKED static void fn_restore_cursor(void){
    __asm__ volatile("push {r0-r3,ip,lr}\nmov r0,r7\nmov r1,#0\nbl fn_redirect\n"
        "pop {r0-r3,ip,lr}\nmovw r3,#0x4618\nmovt r3,#2\nmovw ip,#0x3198\nmovt ip,#0x34\nbx ip");
}
static int fn_refresh_after_apply(void *unused)
{
    (void)unused;
    struct extension *layout = published;
    if (layout && __atomic_load_n(&layout->eye_busy,__ATOMIC_ACQUIRE))
        return 1;
    int req=__atomic_exchange_n(&area_pending,0,__ATOMIC_ACQ_REL);
    if(zone_wanted && req!=zone_wanted && layout){
        if(zone_delay>0){--zone_delay;return 1;}
        if(zone_attempt<10){
            zone_delay=2+zone_attempt*2; ++zone_attempt;
            queue_eye(layout,zone_wanted);
            return 1;
        }
        if(!area_on && saved_valid){
            entering_area=quiet_afs=0;
            restore_settings(0);
            zone_property(fn_face_key,saved_fd);
            zone_property(af_key,saved_af);
        }
        af_after_exit=-1;
    }
    zone_wanted=0; fn_refresh_timer=0;
    if(layout && req>=16){
        int was=area_on;
        exit_frame_af=-1;
        __atomic_store_n(&touch_pending,0,__ATOMIC_RELEASE);
        zone_ticks=zone_sync=0;
        if(req>16)area_choice=req-16;
        __atomic_store_n(&area_on,req>16,__ATOMIC_RELEASE);
        entering_area=0;sync_single();
        struct row *row=&((struct row*)layout->base)[27];
        row->title=area_on?(word)zone_names[area_choice]:(word)eye_title;
        if(area_on){
            zone_controls[0]=(struct row){(word)zone_names[area_choice],0,portrait_key,0,0,{0}};
            row->children=(word)zone_controls;row->count=1;
            last_zone_dir=-1;
            if(!zone_timer)zone_timer=((void*(*)(double,int(*)(void*),void*))0xace8c)(0.2,zone_redraw,0);
        }else{
            row->children=(word)layout->eye[selected_index[fn_current_mode()]];
            row->count=focus_mode_count;
        }
        if(!area_on){grid_result=aggregate_result=0;zone_hide();restore_settings(1);}
        if(area_on){
            if(fn_read_value(fn_face_key)!=1)zone_property(fn_face_key,1);
            else if(!was)zone_attributes(fn_face_key,1);
        }else{
            if(fn_read_value(fn_face_key)!=0)zone_property(fn_face_key,0);
            int af=af_after_exit<0?0:af_after_exit;
            af_after_exit=-1;
            zone_property(af_key,af);
            zone_attributes(af_key,af);
            if(af<2)zone_attributes(af?0x1e5:0xe5,fn_read_value(af?0x1e5:0xe5));
            if(__atomic_exchange_n(&used_zone_meter,0,__ATOMIC_ACQ_REL)){
                release_zone_priority();
                exit_frame_af=af;exit_frame_ticks=12;
            }
            ((void(*)(const char*,int))0xe9e5c)("zone_exit",1);
        }
    }
    void *(*const application)(void) = (void *)0x2a675c;
    void *(*const state)(void *) = (void *)0x303e54;
    if (state(application()) == (void *)0x4c6968) {
        word *view = (void *)0x570e54;
        void (*const repaint)(void *,int) = (void *)0x3439a8;
        void (*const title)(void *) = (void *)0x340080;
        if (view[0x24614/4] == 12 && view[3+11] &&
            ((const word *)view[3+11])[2] == fn_face_key) {
            int moved=fn_redirect(view,1);
            if(req)for(int i=0;i<11;i++)if(view[3+i]&&((word*)view[3+i])[2]==af_key)repaint(view,i);
            repaint(view,11);
            if (moved || view[0x24618/4] == 11)
                title(view);
        }
    }
    return 0;
}

static void fn_schedule_refresh(void)
{
    void *(*const timer_add)(double,int (*)(void *),void *) = (void *)0xace8c;

    if (!fn_refresh_timer)
        fn_refresh_timer = timer_add(0.010,fn_refresh_after_apply,0);
}

static void zone_request(int req,int af){
    if(!published)return;
    af_after_exit=af;zone_wanted=req;zone_attempt=zone_delay=0;
    if(!__atomic_load_n(&area_pending,__ATOMIC_ACQUIRE)&&queue_eye(published,req)){
        zone_attempt=1;zone_delay=3;
    }
    fn_schedule_refresh();
}
static void fn_set_value(word action,word source,word key,word value){
    if(fn_hooks_ready && key==af_key){
        int m=0;
        if(value>=af_tag&&value<af_tag+8)m=value==af_tag?area_choice:(int)(value-af_tag);
        if(source==2&&value>=3&&value<=9)m=choice_mode[value-2];
        if(m||value>2){
            if(m&&action==5&&(source==2||source==3)){
                if(!area_on&&!saved_valid){
                    entering_area=1;sync_single();
                    saved_af=fn_read_value(af_key);saved_fd=fn_read_value(fn_face_key);
                    copy_settings(saved_pos,10,0);saved_valid=1;
                    if(roi_valid)copy_settings(roi_pos,5,1);
                }
                if(area_on){
                    zone_meter_end();
                    fn_oem_set(5,source,fn_face_key,1);
                }else fn_oem_set(5,source,af_key,0);
                if(!area_on){
                    if(fn_read_value(fn_face_key)!=1)zone_property(fn_face_key,1);
                    else zone_attributes(fn_face_key,1);
                }
                zone_request(16+m,0);
            }
            return;
        }
        if((area_on||zone_wanted)&&action==5&&(source==2||source==3)){
            zone_meter_end();
            zone_request(16,(int)value);
            fn_oem_set(5,source,fn_face_key,0);
            return;
        }
    }
    if(fn_hooks_ready&&key==fn_face_key&&(area_on||zone_wanted))return;
    if (!fn_hooks_ready || key != fn_face_key ||
        value - fn_subject_token >= focus_mode_count) {
        fn_oem_set(action,source,key,value);
        return;
    }

    /* The hotkey view sends action 4 on cursor movement and action 5 on
     * confirmation. Synthetic values must never reach the OEM face property.
     */
    if (action != 5 || source != 3)
        return;
    struct extension *layout = published;
    if (layout && queue_eye(layout,(int)(value-fn_subject_token))) {
        fn_oem_set(action,source,key,1);
        fn_schedule_refresh();
    } else {
        fn_oem_set(action,source,key,(word)fn_read_value(key));
    }
}

static long fn_syscall3(long number, long a, long b, long c)
{
    register long r0 __asm__("r0") = a;
    register long r1 __asm__("r1") = b;
    register long r2 __asm__("r2") = c;
    register long r7 __asm__("r7") = number;
    __asm__ volatile("svc 0" : "+r"(r0) : "r"(r1),"r"(r2),"r"(r7) : "memory","cc");
    return r0;
}

struct fn_hook {
    word address;
    word original[2];
    void (*target)(void);
};

/* Never patch the shared enable getter used by the capture and boot paths.
   Scope disabled state to the two GUI lists and their confirmation handlers. */
__attribute__((used,noinline)) static int subject_enable(int key){
    if(fn_locked() && (key==portrait_key || key==fn_face_key))return 0;
    return ((int(*)(int))0x1ffb70)(key);
}
#define STATUS_SITE(name,load,compare,lo,hi) \
NAKED static void name(void){__asm__ volatile(load "bl subject_enable\n" compare \
 "movw ip,#" #lo "\nmovt ip,#" #hi "\nbx ip");}
STATUS_SITE(main_paint,"ldr r0,[r4,#8]\n","",0xf940,0x31)
STATUS_SITE(fn_paint,"ldr r0,[r4,#8]\n","",0x0690,0x35)
STATUS_SITE(main_ok,"mov r0,r5\n","",0xe64c,0x2a)
STATUS_SITE(main_tap,"","cmp r0,#0\n",0xe9d4,0x2a)
STATUS_SITE(panel_ok,"","cmp r0,#0\n",0x07a4,0x2c)
STATUS_SITE(panel_tap,"","cmp r0,#0\n",0x157c,0x2c)
STATUS_SITE(fn_gate_340530,"","cmp r0,#0\n",0x538,0x34)
STATUS_SITE(fn_gate_340594,"","cmp r0,#0\n",0x59c,0x34)
STATUS_SITE(fn_gate_3405e8,"","cmp r0,#0\n",0x5f0,0x34)
STATUS_SITE(fn_gate_340748,"","cmp r0,#0\n",0x750,0x34)
STATUS_SITE(fn_gate_340844,"","cmp r0,#0\n",0x84c,0x34)
STATUS_SITE(fn_gate_340910,"","cmp r0,#0\n",0x918,0x34)
STATUS_SITE(fn_gate_33f504,"","cmp r0,#0\n",0xf50c,0x33)
STATUS_SITE(fn_gate_3431d8,"","cmp r0,#0\n",0x31e0,0x34)
STATUS_SITE(fn_gate_343234,"","cmp r0,#0\n",0x323c,0x34)
STATUS_SITE(fn_gate_34327c,"","cmp r0,#0\n",0x3284,0x34)
STATUS_SITE(fn_gate_3434e8,"","mov r4,r0\n",0x34f0,0x34)
STATUS_SITE(fn_gate_33f630,"mov r0,r1\n","",0xf638,0x33)
#undef STATUS_SITE
/* Preserve an existing AF indication only while a fresh target is tracked.
   The OEM code below still performs FD display updates. */
__attribute__((used,noinline)) static int keep_tracking(void){
    if(metering_zone || (!area_on && fn_current_mode()==focus_stock))return 0;
    return !*(volatile unsigned char*)0x5bc190 && fn_read_value(0xe3)==1 &&
        fn_read_value(0x27a)==9 && fn_read_value(fn_face_key)==1 && region_feedback()==2;
}
NAKED static void fd_reset_gate(void){
    __asm__ volatile("bl keep_tracking\ncmp r0,#0\nmovwne ip,#0xa100\nmovtne ip,#0xe\nbxne ip\n"
        "movw r0,#0xa180\nmovt r0,#0xe\nldr r0,[r0]\nmov r1,#0xf2\nmovw ip,#0xa0fc\nmovt ip,#0xe\nbx ip");
}
static const struct fn_hook fn_hooks[] = {
    {0x343190,{0xe3043618,0xe3403002},fn_restore_cursor},
    {0x340530,{0xebfafd8e,0xe3500000},fn_gate_340530},
    {0x340594,{0xebfafd75,0xe3500000},fn_gate_340594},
    {0x3405e8,{0xebfafd60,0xe3500000},fn_gate_3405e8},
    {0x340748,{0xebfafd08,0xe3500000},fn_gate_340748},
    {0x340844,{0xebfafcc9,0xe3500000},fn_gate_340844},
    {0x340910,{0xebfafc96,0xe3500000},fn_gate_340910},
    {0x33f504,{0xebfb0199,0xe3500000},fn_gate_33f504},
    {0x3431d8,{0xebfaf264,0xe3500000},fn_gate_3431d8},
    {0x343234,{0xebfaf24d,0xe3500000},fn_gate_343234},
    {0x34327c,{0xebfaf23b,0xe3500000},fn_gate_34327c},
    {0x3434e8,{0xebfaf1a0,0xe1a04000},fn_gate_3434e8},
    {0x33f630,{0xe1a00001,0xebfb014d},fn_gate_33f630},
    {0x2d7bb0,{0xe92d47f0,0xe24dde11},(void(*)(void))region_resize},
    {0x352ee8,{0xe3000247,0xebfab2a5},area_pitch_site},
    {0x35284c,{0xe92d4ff0,0xe24dd014},(void(*)(void))zone_corners},
    {0x2fe874,{0xe92d40f0,0xe24dd00c},(void(*)(void))region_cell},
    {0x1ea624,{0xe3a0009a,0xe28d1f45},meter_bounds_site},
    {0x31f938,{0xe5940008,0xebfb808b},main_paint},
    {0x350688,{0xe5940008,0xebfabd37},fn_paint},
    {0x2ae644,{0xe1a00005,0xebfd4548},main_ok},
    {0x2ae9cc,{0xebfd4467,0xe3500000},main_tap},
    {0x2c079c,{0xebfcfcf3,0xe3500000},panel_ok},
    {0x2c1574,{0xebfcf97d,0xe3500000},panel_tap},
    {0xea0f4,{0xe59f0084,0xe3a010f2},fd_reset_gate},
    {0x2e8270,{0xe92d4070,0xe24dde12},(void(*)(void))mf_enter},
    {0x3580e0,{0xe92d45f0,0xe24dd00c},(void(*)(void))mf_distance},
    {0x2ef8e0,{0xe92d4070,0xe1a06000},(void(*)(void))preview_dispatch},
    {0x243cd0,{0xe92d4070,0xe24dde11},(void(*)(void))mf_keys},
    {0x2eea98,{0xe3a000f1,0xebfc43b9},mf_touch},
    {0xff8f4,{0xe3a000f1,0xeb040022},region_touch_point},
    {0xffcd4,{0xe1a00005,0xe1a01008},region_touch_move},
    {0x301d08,{0xe3000277,0xe3a01000},clear_selection},
    {0x301eac,{0xe3000277,0xe3a01000},clear_large},
    {0x1e7240,{0xe92d4010,0xe24dde12},(void(*)(void))zone_caf},
    {0x1ebbb4,{0xe92d4038,0xe1a05000},(void(*)(void))zone_lock},
    {0x279fe0,{0xe30001fb,0xebfe1667},area_enable},
    {0x243e24,{0xe3a000e4,0xebfeeed6},area_ok},
    {0x2445e8,{0xe3a000e4,0xebfeece5},area_dial},
    {0x28265c,{0xe3a000e4,0xebfdf4c8},area_position},
    {0x2a4da8,{0xe92d40f0,0xe24ddf45},(void (*)(void))zone_ok},
    {0x2a4a80,{0xe92d4038,0xeb027f9a},(void (*)(void))zone_up},
    {0x2a4250,{0xe92d40f8,0xe1a06000},(void (*)(void))zone_touch},
    {0x36030c,{0xe92d45f0,0xe24dde4f},(void (*)(void))zone_draw},
    {0x301ccc,{0xe92d41f0,0xe24dde11},(void (*)(void))zone_edit},
    {0x345a9c,{0xe92d4ff0,0xe24ddf49},(void (*)(void))fn_build_rows},
    {0x3505b4,{0xe92d41f0,0xe24dd008},(void (*)(void))fn_paint_button},
    {0x303508,{0xe92d45f0,0xe24ddf45},(void (*)(void))fn_set_value},
};

enum { fn_prot_rx = 5, fn_prot_rwx = 7, fn_page_size = 4096 };

static long fn_page_access(word address, int protection)
{
    return fn_syscall3(125,address & ~(word)(fn_page_size-1),fn_page_size,protection);
}

static long fn_write_entry(const struct fn_hook *hook, int install)
{
    volatile word *entry = (void *)hook->address;
    entry[1] = install ? (word)hook->target : hook->original[1];
    entry[0] = install ? 0xe51ff004 : hook->original[0];
    /* ARM EABI cacheflush on the two modified instructions. */
    return fn_syscall3(0xf0002,hook->address,hook->address+8,0);
}

static void fn_install(void)
{
    if (fn_hooks_ready || fn_stock_list->key != fn_face_key ||
        fn_stock_list->source_count != fn_stock_entries ||
        fn_stock_list->rows != fn_stock_rows || fn_primary->rows != fn_primary_rows)
        return;

    const word count = sizeof fn_hooks/sizeof fn_hooks[0];
    for (word i = 0; i < count; ++i) {
        const struct fn_hook *hook = &fn_hooks[i];
        const volatile word *entry = (void *)hook->address;
        if (entry[0] != hook->original[0] || entry[1] != hook->original[1])
            return;
    }

    word writable = 0;
    while (writable < count && !fn_page_access(fn_hooks[writable].address,fn_prot_rwx))
        ++writable;
    if (writable == count) {
        word done = 0;
        int flushed = 1;
        for (; done < count && flushed; ++done)
            flushed = fn_write_entry(&fn_hooks[done],1) == 0;
        if (flushed)
            fn_hooks_ready = 1;
        else
            while (done)
                (void)fn_write_entry(&fn_hooks[--done],0);
    }
    while (writable)
        (void)fn_page_access(fn_hooks[--writable].address,fn_prot_rx);
}
