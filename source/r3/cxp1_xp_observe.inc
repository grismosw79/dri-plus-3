/* The FTC owns XP speed and rewards. Use its verified five-value speed set
   at the native multiplication instruction; never scale the incoming award
   a second time or mutate the evaluator cache/coach record here. */
static int cxp1_record_float(void *record,unsigned index,float *out) {
    uintptr_t vt,getter,type,cache,field,data,dv,reader;uint32_t row;int16_t count;
    if(!record || !car35_local_read((U)record,&vt,8) || !car35_local_read(vt+0x38,&getter,8) || !car35_code_pointer(getter))return 0;
    type=((uintptr_t(*)(void*))getter)(record);
    if(!type || !car35_local_read(type+0xd0,&cache,8) || !cache || !car35_local_read(type+0xd8,&count,2) || count<=0 || index>=(unsigned)count)return 0;
    field=((uintptr_t(*)(void*,unsigned))(game_base+0x0805b5c0u))((void*)type,index);
    if(field==0xffffffffu || !car35_local_read((U)record+0x10,&data,8) || !data ||
       !car35_local_read((U)record+0x18,&row,4) || !car35_local_read(data,&dv,8) ||
       !car35_local_read(dv+0x110,&reader,8) || !car35_code_pointer(reader))return 0;
    *out=((float(*)(void*,uint32_t,void*))reader)((void*)data,row,(void*)field);return 1;
}
static float cxp1_xp_multiplier(void *module,int speed,int *paired) {
    static const unsigned fields[5]={8,7,6,4,5};
    static const float approved[5]={0.125f,0.25f,0.5f,0.75f,1.0f};
    float cached=1.0f,loaded[5];void *tuning=NULL;*paired=0;
    if(speed<0 || speed>4)return cached;
    if(!car35_local_read((U)module+0xa0+(unsigned)speed*4,&cached,4))return cached;
    if(mode!=1 || faulted || !car35_local_read((U)module+0x78,&tuning,8) || !tuning)return cached;
    for(unsigned i=0;i<5;i++)if(!cxp1_record_float(tuning,fields[i],&loaded[i]) || loaded[i]!=approved[i])return cached;
    *paired=1;return loaded[speed];
}
__declspec(dllexport) float cxp1_xp_scale(float raw,void *module,int speed) {
    int paired;return raw*cxp1_xp_multiplier(module,speed,&paired);
}
/* Replace one native VMULSS, preserving all other registers and flags.
   Native code has already converted the raw award into XMM6. */
#define CXP1_XP_ADAPTER(name,index) \
__attribute__((naked,used)) static void name(void) { __asm__ volatile( \
 "pushfq\n\tpush %rax\n\tpush %rcx\n\tpush %rdx\n\tpush %r8\n\tpush %r9\n\tpush %r10\n\tpush %r11\n\tsub $0x88, %rsp\n\t" \
 "movaps %xmm0, 0x20(%rsp)\n\tmovaps %xmm1, 0x30(%rsp)\n\tmovaps %xmm2, 0x40(%rsp)\n\tmovaps %xmm3, 0x50(%rsp)\n\tmovaps %xmm4, 0x60(%rsp)\n\tmovaps %xmm5, 0x70(%rsp)\n\t" \
 "movaps %xmm6, %xmm0\n\tmov %rsi, %rdx\n\tmov $" #index ", %r8d\n\tcall cxp1_xp_scale\n\tmovss %xmm0, %xmm6\n\t" \
 "movaps 0x20(%rsp), %xmm0\n\tmovaps 0x30(%rsp), %xmm1\n\tmovaps 0x40(%rsp), %xmm2\n\tmovaps 0x50(%rsp), %xmm3\n\tmovaps 0x60(%rsp), %xmm4\n\tmovaps 0x70(%rsp), %xmm5\n\t" \
 "add $0x88, %rsp\n\tpop %r11\n\tpop %r10\n\tpop %r9\n\tpop %r8\n\tpop %rdx\n\tpop %rcx\n\tpop %rax\n\tpopfq\n\tret\n\t"); }
CXP1_XP_ADAPTER(cxp1_xp_speed0,0)
CXP1_XP_ADAPTER(cxp1_xp_speed1,1)
CXP1_XP_ADAPTER(cxp1_xp_speed2,2)
CXP1_XP_ADAPTER(cxp1_xp_speed3,3)
CXP1_XP_ADAPTER(cxp1_xp_speed4,4)
#undef CXP1_XP_ADAPTER

/* All observed grant callers keep their amount and delegate exactly once. */
static volatile LONG cxp1_xp_events;
__declspec(dllexport) void cxp1_xp_grant(void *module,void **coach_ref,int amount) {
    typedef void(*Grant)(void*,void**,int);
    U caller=(U)__builtin_return_address(0)-game_base;
    void *coach=NULL,*settings=NULL,*season=NULL;
    int speed=-1,year=-1,week=-1,stage=-1,level_before=-1,xp_before=-1,role=-1;
    float multiplier=0.0f,cached_multiplier=0.0f;int paired=0,user=-1;
    int valid=car35_local_read((U)coach_ref,&coach,8) && coach &&
        car35_record_field(coach,14,2,&level_before) &&
        car35_record_field(coach,41,2,&xp_before) && car35_record_field(coach,16,0,&role);
    settings=car35_retain_reference(module,4);
    car35_record_field(settings,47,0,&speed);
    car35_release_reference(settings);
    if(speed>=0 && speed<=4) {
        car35_local_read((U)module+0xa0+(unsigned)speed*4,&cached_multiplier,4);
        multiplier=cxp1_xp_multiplier(module,speed,&paired);
    }
    car35_record_field(coach,0,1,&user);
    season=car35_retain_reference(module,7);
    car35_record_field(season,6,2,&year);car35_record_field(season,4,2,&week);car35_record_field(season,3,0,&stage);
    car35_release_reference(season);
    ((Grant)(game_base+0x083cbc30u))(module,coach_ref,amount);
    int level_after=-1,xp_after=-1;
    if(valid) {car35_record_field(coach,14,2,&level_after);car35_record_field(coach,41,2,&xp_after);}
    int mult_ok=multiplier>=0.0f && multiplier<=4.0f && speed>=0 && speed<=4;
    int expected=mult_ok && amount>=0 && amount<=10000000?(int)((float)amount*multiplier):-1;
    LONG event=InterlockedIncrement(&cxp1_xp_events);
    log_line("CXP1_XP event=%ld year=%d week=%d stage=%d coach_row=%lu role=%d user=%d caller_rva=0x%llx raw_award=%d speed=%d multiplier_milli=%d cached_multiplier_milli=%d ftc_speed_applied=%d scaled_before_cap=%d level_before=%d xp_before=%d level_after=%d xp_after=%d valid=%d grant_passthrough=1",
      event,year,week,stage,(unsigned long)car35_row(coach),role,user,(unsigned long long)caller,amount,speed,
      mult_ok?(int)(multiplier*1000.0f+0.5f):-1,cached_multiplier>=0.0f&&cached_multiplier<=4.0f?(int)(cached_multiplier*1000.0f+0.5f):-1,paired,expected,level_before,xp_before,level_after,xp_after,valid);
}
