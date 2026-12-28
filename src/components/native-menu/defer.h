int transition(void);
struct pending_start {
    struct extension *owner;
    void *(*worker)(void *);
    int *busy;
    unsigned ticks;
};
static struct pending_start jobs[3];
static int start_worker(struct pending_start *job){
    int (*create)(word *,const void *,void *(*)(void *),void *)=(void *)0xacb14;
    int (*detach)(word)=(void *)0xae77c;
    word thread;
    if(create(&thread,0,job->worker,job->owner))return 0;
    detach(thread);
    return 1;
}
static int after_gamma(void *data){
    struct pending_start *job=data;
    if(transition() && ++job->ticks<20)return 1;
    if(job==jobs+2 && gamma_reserved()){
        ((struct row *)job->owner->base)[28].title=(word)"LUT · Metol 占用";
    }else if(start_worker(job))return 0;
    __atomic_store_n(job->busy,0,__ATOMIC_RELEASE);
    return 0;
}
/* Each slot is held by the corresponding busy flag until completion. */
static int dispatch_job(unsigned slot,struct extension *owner,void *(*worker)(void *),int *busy){
    struct pending_start *job=jobs+slot;
    *job=(struct pending_start){owner,worker,busy,0};
    if(transition()){
        void *(*add)(double,int (*)(void *),void *)=(void *)0xace8c;
        if(add(0.05,after_gamma,job))return 1;
    }
    if(slot==2 && gamma_reserved()){
        ((struct row *)owner->base)[28].title=(word)"LUT · Metol 占用";
        return 0;
    }
    return start_worker(job);
}
