#pragma once
/* OEM Selection AF uses the top left of a square in 720x480 coordinates.
   Use the square as an editor only; position the detector around it. */
struct zone_rect { int x,y,w,h,turn; };
static inline int zone_bound(int x,int hi){return x<0?0:x>hi?hi:x;}
/* A tag is step+1. Only the five native indices ever reach OEM tables. */
static unsigned zone_tag;
static inline int zone_step(int size){
    unsigned i=__atomic_load_n(&zone_tag,__ATOMIC_ACQUIRE)-1;
    return i<13 && (i+1)/3==(unsigned)size?(int)i:size*3;
}
static inline struct zone_rect zone_rect_for(int x,int y,int size,int dir){
    static const int side[]={32,48,64,96,128};
    static const int scale[]={32,40,48,56,66,76,86,90,96,100,104,110,114};
    if((unsigned)size>4)size=2;
    if((unsigned)dir>3)dir=0;
    int k=scale[zone_step(size)],w=3*k,h=2*k;
    int cx=(2*zone_bound(x,720)+side[size])*11/30;
    int cy=(2*zone_bound(y,480)+side[size])*11/30;
    return (struct zone_rect){zone_bound(cx-w/2,528-w)&~1,zone_bound(cy-h/2,352-h)&~1,w,h,dir};
}
static inline int zone_contains(struct zone_rect r,int x,int y,int w,int h){
    return !r.w||(x+w/2>=r.x&&x+w/2<r.x+r.w&&y+h/2>=r.y&&y+h/2<r.y+r.h);
}
extern _Thread_local struct zone_rect zone_roi;

static inline int zone_face_min(void){
    return zone_roi.w && zone_roi.w<=120?14:zone_roi.w && zone_roi.w<=168?16:18;
}

/* Both grids use continuous edges. Pixel centres have an offset of 0.5. */
static inline struct zone_rect zone_canvas(struct zone_rect z){
    int w=z.turn&1?z.h:z.w,h=z.turn&1?z.w:z.h;
    return (struct zone_rect){(528-w)/2&~1,(352-h)/2&~1,w,h,0};
}
static inline void zone_inverse(struct zone_rect z,float *x,float *y){
    struct zone_rect c=zone_canvas(z);
    float u=*x-c.x,v=*y-c.y;
    *x=z.x+(z.turn==1?v:z.turn==2?z.w-u:z.w-v);
    *y=z.y+(z.turn==1?z.h-u:z.turn==2?z.h-v:u);
}
const unsigned char *zone_image(const unsigned char *);
