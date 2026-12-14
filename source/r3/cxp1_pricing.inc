/* CXP1: bounded FTC price curves plus destination-role scaling.
   All nine captured native base-price call sites pass the destination role
   in an extra argument ignored by the unmodified native callee. Its final
   rounding call reads that argument only when the adjacent scope tag matches.
   Native code still evaluates bonuses, rounds, caps, selects and signs.
   No coach, contract, team or budget record is directly written here. */
#define CXP1_BASE_RVA 0x0832f850u
#define CXP1_SCOPE_TAG 0x3150584349524443ULL
static const int cxp1_level_x[]={0,5,10,15,20,30,45,50,60,80,100};
static const int cxp1_level_y[]={0,15,40,75,100,115,125,130,135,145,150};
static const int cxp1_grade_y[]={600,540,480,420,360,300,240,180,120,60,40,25,15};
static volatile LONG cxp1_price_events,cxp1_move_events;
static int cxp1_level_points(int level) {
    if(level<=0)return 0;
    for(int i=1;i<11;i++)if(level<=cxp1_level_x[i])
        return cxp1_level_y[i-1]+(level-cxp1_level_x[i-1])*(cxp1_level_y[i]-cxp1_level_y[i-1])/(cxp1_level_x[i]-cxp1_level_x[i-1]);
    return 150;
}
static int cxp1_curve(void *curve,int x) {
    return ((int(*)(void*,int,int))(game_base+0x07e148e0u))(curve,x,0);
}
static int cxp1_paired(void *module) {
    void *level=NULL,*grade=NULL,*move=NULL;
    if(!module || !car35_local_read((U)module+0x1c8,&level,8) || !level ||
       !car35_local_read((U)module+0x1c0,&grade,8) || !grade ||
       !car35_local_read((U)module+0x1d0,&move,8) || !move)return 0;
    return cxp1_curve(level,30)==115 && cxp1_curve(level,100)==150 &&
           cxp1_curve(grade,0)==600 && cxp1_curve(grade,12)==15 && cxp1_curve(move,6)==10;
}
__declspec(dllexport) int cxp1_base_hook(void *module,void **old_team,void **coach,unsigned char skip,int destination) {
    typedef int(*Base)(void*,void**,void**,unsigned char,int,uint64_t);
    return ((Base)(game_base+CXP1_BASE_RVA))(module,old_team,coach,skip,destination,CXP1_SCOPE_TAG);
}
/* Each adapter copies the verified role into its own fifth-argument slot.
   Entry RSP is eight bytes below the caller's pre-call RSP. */
#define CXP1_ADAPTER(name,load_role) \
__attribute__((naked,used)) static void name(void) { \
    __asm__ volatile("sub $0x38, %rsp\n\t" load_role "mov %eax, 0x20(%rsp)\n\t" \
                     "call cxp1_base_hook\n\tadd $0x38, %rsp\n\tret\n\t"); \
}
CXP1_ADAPTER(cxp1_base_8326aaa,"mov 0x67(%rbp), %eax\n\t")
CXP1_ADAPTER(cxp1_base_8329f31,"mov %ebx, %eax\n\t")
CXP1_ADAPTER(cxp1_base_8342fd3,"mov 0xa0(%rsp), %eax\n\t")
CXP1_ADAPTER(cxp1_base_8345b96,"mov 0xb0(%rbp), %eax\n\t")
CXP1_ADAPTER(cxp1_base_8359c8c,"mov %ebp, %eax\n\t")
CXP1_ADAPTER(cxp1_base_8768259,"mov 0x77(%rbp), %eax\n\t")
CXP1_ADAPTER(cxp1_base_8843c28,"mov 0x98(%rsp), %eax\n\t")
CXP1_ADAPTER(cxp1_base_892d298,"mov 0x7f(%rbp), %eax\n\t")
CXP1_ADAPTER(cxp1_base_893a38d,"mov -0x28(%rbp), %eax\n\t")
#undef CXP1_ADAPTER

__attribute__((naked,used)) static void cxp1_round_adapter(void) {
    __asm__ volatile("mov %r14, %r8\n\tmov %rbp, %r9\n\tjmp cxp1_round_hook\n\t");
}
__declspec(dllexport) void cxp1_round_hook(void *rounding,int *points,void *module,void *frame) {
    void *coach=NULL;int level=-1,grade=-1,role=-1,stored_role=-1,lp=-1,gp=-1,before=-1;
    uint64_t tag=0;int scoped=car35_local_read((U)frame+0x8f,&tag,8) && tag==CXP1_SCOPE_TAG;
    int valid=car35_local_read((U)frame-0x29,&coach,8) && coach &&
        car35_record_field(coach,14,2,&level) && level>=0 && level<=100 &&
        car35_record_field(coach,112,0,&grade) && grade>=0 && grade<=12 &&
        car35_record_field(coach,16,0,&stored_role) && stored_role>=0 && stored_role<=2 &&
        car35_local_read((U)frame-0x11,&lp,4) && car35_local_read((U)frame-0xd,&gp,4) &&
        car35_local_read((U)points,&before,4);
    role=stored_role;
    if(scoped && !car35_local_read((U)frame+0x87,&role,4))valid=0;
    valid=valid && role>=0 && role<=2 && lp==cxp1_level_points(level) && gp==cxp1_grade_y[grade] &&
          before>=lp+gp && before-lp-gp<=1000 && cxp1_paired(module);
    int returned=before,applied=mode==1 && !faulted && valid;
    if(applied) {
        int factor=role==0?100:37,bonus=before-lp-gp;
        /* Round the percentage to nearest integer; native nearest-five
           rounding then exactly matches the proposal for nonnegative values. */
        returned=((lp+gp)*factor+50)/100+bonus;
        *points=returned;
    }
    ((void(*)(void*,int*))(game_base+0x07e1e7a0u))(rounding,points);
    LONG event=InterlockedIncrement(&cxp1_price_events);
    log_line("CXP1_PRICE event=%ld coach_row=%lu destination=%d stored_role=%d scoped=%d level=%d grade=%d level_points=%d prestige_points=%d bonus=%d native_sum=%d scaled_sum=%d rounded=%d applied=%d mode=%ld",
        event,(unsigned long)car35_row(coach),role,stored_role,scoped,level,grade,lp,gp,
        valid?before-lp-gp:-1,before,returned,*points,applied,mode);
}
__attribute__((naked,used)) static void cxp1_move_adapter(void) {
    __asm__ volatile("sub $0x38, %rsp\n\tmov %r13d, 0x20(%rsp)\n\t"
      "mov %r12d, 0x28(%rsp)\n\tmov %rsi, %r9\n\t"
      "call cxp1_move_hook\n\tadd $0x38, %rsp\n\tret\n\t");
}
__declspec(dllexport) int cxp1_move_hook(void *curve,int distance,int flag,void *module,int status,int difference) {
    int native=((int(*)(void*,int,int))(game_base+0x07e148e0u))(curve,distance,flag);
    int waived=mode==1 && !faulted && status==2 && difference<0 && distance>=0 && distance<=10 && cxp1_paired(module);
    int result=waived?0:native;
    LONG event=InterlockedIncrement(&cxp1_move_events);
    log_line("CXP1_MOVE event=%ld status=%d school_difference=%d distance=%d native_pct=%d returned_pct=%d fired_downward_waiver=%d mode=%ld",
      event,status,difference,distance,native,result,waived,mode);
    return result;
}
