/* Only a filled job in the current hiring module is a committed selection.
   Previous-season JobOpening rows and stale offers must not trigger recovery. */
#include "../release_label.h"
static int car35_same_record(void *a,void *b);
/* Remove an ineligible pending expression of interest before candidate
   selection. This job-local list contains team references only. The source
   team's verified user-character and occupied OC/DC slot identify the applicant. */
static SRWLOCK car35_user_interest_lock=SRWLOCK_INIT;
static int car35_remove_current_interest(void *job,void *entries,size_t index,void *expected) {
    /* A nested or simultaneous pass may already have consumed this interest.
       Recheck both the job and the indexed team on the final write boundary. */
    if(!TryAcquireSRWLockExclusive(&car35_user_interest_lock))return 0;
    size_t before=0,after=0;int selected=0,removed=0;
    if(car35_get(job,1,1)==0 && car35_record_reference_present(job,9,&selected) && !selected &&
       car35_contract_count(entries,&before) && index<before) {
        void *current=car35_contract_at(entries,index);
        if(car35_same_record(current,expected)) {
            car35_remove_array_entry(entries,index);
            removed=car35_contract_count(entries,&after) && before==after+1;
        }
        car35_release_reference(current);
    }
    ReleaseSRWLockExclusive(&car35_user_interest_lock);
    return removed;
}
static void car35_filter_user_interest(void *job) {
    if(mode!=1 || car35_get(job,6,0)!=0 || car35_get(job,1,1)!=0)return;
    int selected=0;
    if(!car35_record_reference_present(job,9,&selected) || selected)return;
    void *entries=car35_contract_array(job,4);size_t count=0;
    if(!car35_contract_count(entries,&count)){car35_release_reference(entries);return;}
    for(size_t n=count;n>0;n--) {
        void *home=car35_contract_at(entries,n-1);
        void *coach=car35_retain_reference(home,407);
        int role=car35_get(coach,16,0),grade=car35_get(coach,112,0);
        if(coach && car35_get(coach,0,1)==1 && (role==1 || role==2) &&
           grade>=0 && !car35_promotion_grade_allowed(0,role,role,grade) &&
           car35_get(coach,8,2)==car35_get(home,383,2)) {
            void *incumbent=car35_retain_reference(home,role==1?183:58);
            if(car35_same_record(incumbent,coach)) {
                void *opening_team=car35_retain_reference(job,10);
                if(opening_team) {
                    int removed=car35_remove_current_interest(job,entries,n-1,home);
                    log_line("CAR35_USER_APPLICATION job_row=%lu coach_row=%lu source=%d destination=%d role=%d grade=%d path=interested_user_teams eligible=0 removed=%d",
                        (unsigned long)car35_row(job),(unsigned long)car35_row(coach),car35_get(home,383,2),
                        car35_get(opening_team,383,2),role,grade,removed);
                }
                car35_release_reference(opening_team);
            }
            car35_release_reference(incumbent);
        }
        car35_release_reference(coach);car35_release_reference(home);
    }
    car35_release_reference(entries);
}
static void car35_filter_open_jobs(void *module,void *target) {
    if(mode!=1 || !module || !target)return;
    void *jobs=car35_contract_array(module,21);size_t count=0;
    if(car35_contract_count(jobs,&count))for(size_t i=0;i<count;i++) {
        void *job=car35_contract_at(jobs,i);
        if(job && car35_get(job,6,0)==0 && car35_get(job,1,1)==0) {
            void *team=car35_retain_reference(job,10);
            if(car35_same_record(team,target))car35_filter_user_interest(job);
            car35_release_reference(team);
        }
        car35_release_reference(job);
    }
    car35_release_reference(jobs);
}
static int car35_invalid_selected_user_hire(void *job,void *expected_team,void *expected_coach) {
    if(!job || car35_get(job,1,1)!=1 || car35_get(job,6,0)!=0)return 0;
    void *coach=car35_retain_reference(job,9);
    int status=car35_get(coach,12,0);
    /* PendingHire and FreeAgent cover the two sides of native release.
       Completed employed hires can retain old opening rows for a week. */
    if(!coach || car35_get(coach,0,1)!=1 || (status!=6 && status!=7) ||
       (expected_coach && !car35_same_record(coach,expected_coach))) {
        car35_release_reference(coach);return 0;
    }
    int role=car35_get(coach,16,0),previous=car35_get(coach,17,0),grade=car35_get(coach,112,0);
    int source=car35_promotion_source_role(role,previous);
    if((source!=1 && source!=2) || car35_promotion_grade_allowed(0,role,previous,grade)) {
        car35_release_reference(coach);return 0;
    }
    void *team=car35_retain_reference(job,10);
    if(!team || (expected_team && !car35_same_record(team,expected_team))){
        car35_release_reference(team);car35_release_reference(coach);return 0;
    }
    int old_team=car35_get(coach,8,2),target=car35_get(team,383,2);
    unsigned long job_row=(unsigned long)car35_row(job),coach_row=(unsigned long)car35_row(coach);
    car35_release_reference(team);car35_release_reference(coach);
    const char *grades[]={"A+","A","A-","B+","B","B-","C+","C","C-","D+","D","D-","F"};
    const char *label=grade>=0 && grade<=12?grades[grade]:"unavailable";
    log_line("CAR35_USER_HIRE_RECOVERY job_row=%lu coach_row=%lu current_team=%d destination=%d source_role=%d grade=%d status=%d reason=filled_HC_below_Cplus reload_before_acceptance",
             job_row,coach_row,old_team,target,source,grade,status);
    if(log_file!=INVALID_HANDLE_VALUE)FlushFileBuffers(log_file);
    wchar_t message[600];
    swprintf(message,600,L"Error code: CAROUSEL-004\nA saved head coach selection conflicts with the C+ promotion minimum. Your %ls has %hs prestige.\n\nThis advance is paused. Choose OK to close CFB27 without saving this advance. Reload the checkpoint from before you accepted or applied for the HC job. Keep the diagnostics ZIP and the pending-hire save.",
             source==1?L"offensive coordinator":L"defensive coordinator",label);
    int choice=MessageBoxW(0,message,DRI_PRODUCT_W L" | Coaching carousel",MB_OK|MB_ICONWARNING|MB_SETFOREGROUND|MB_TOPMOST);
    if(choice==IDOK)ExitProcess(0x44524904);
    /* Windows could not display the dialog. The separate release monitor
       also reports this fault, and the requesting code still rejects the hire. */
    log_line("FAULT,CAROUSEL-004,unable_to_display_recovery_dialog,reload_before_acceptance");
    return 1;
}
static int car35_check_selected_user_hire(void *module,void *team,void *coach) {
    if(mode!=1 || !module)return 0;
    void *jobs=car35_contract_array(module,21);
    size_t count=0;
    int stopped=0;
    if(car35_contract_count(jobs,&count)) {
        for(size_t i=0;i<count && !stopped;i++) {
            void *job=car35_contract_at(jobs,i);
            if(!team && !coach && job)car35_filter_user_interest(job);
            stopped=car35_invalid_selected_user_hire(job,team,coach);
            car35_release_reference(job);
        }
    }
    car35_release_reference(jobs);return stopped;
}
