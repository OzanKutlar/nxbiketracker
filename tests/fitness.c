#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fitness.h"
#include "sd_io.h"

static Fitness fit;
static FitJournal restored;
static SdFileCtx file;

static void journal(void) {
    FitJournal *b=&fit.book;
    StorageIo io=sd_io_make(&file,"fitness.bin");
    assert(fit_load(b,&io) && !b->count);
    int leap=activity_date_to_days((ActivityDate){2024,2,29});
    fit_day(b,leap,true)->kg10=740;
    fit_day(b,leap-7,true)->kg10=890;
    fit_day(b,leap-2,true)->kg10=760;
    assert(fit_average(b,leap)==750 && fit_weight(b,leap+14)==740);
    fit_day(b,leap,true)->kg10=742;
    assert(fit_average(b,leap)==751 && b->count==3);
    FitDay *d=fit_day(b,leap,true);
    strcpy(d->note,"A quiet ride");
    d->mood=4;
    b->flags=HIDE_KG;
    b->goal=720;
    assert(fit_save(b,&io));
    assert(fit_load(&restored,&io));
    assert(restored.count==3 && restored.goal==720 && restored.flags==HIDE_KG);
    assert(!strcmp(fit_find(&restored,leap)->note,d->note));
    FILE *out=fopen("test_data/fitness.bin","r+b");
    assert(out);
    fputc(b->checksum^1,out);
    fclose(out);
    assert(!fit_load(&restored,&io) && !restored.count);
    assert(!fit_day(b,-1,true) && !fit_day(b,47482,true));
}

static void archive(void) {
    FitJournal *b=&fit.book;
    WorkoutState w;
    workout_init(&w,12);
    w.settings.warmup_half_min=w.settings.cooldown_half_min=0;
    w.settings.main_min=1;
    w.settings.events_enabled=false;
    const uint64_t base=1704103200;
    for(unsigned i=0;i<80;i++) {
        assert(workout_start(&w,0));
        workout_tick(&w,60000,base+86400*i);
        assert(fit_sync(b,&w.history) && fit_sync(b,&w.history));
    }
    int day=activity_date_to_days(activity_date_from_epoch(base));
    assert(w.history.count==50 && b->count==80);
    assert(fit_stats(b,NULL,day,80).seconds==4800);
    ActivityLog log;
    activity_log_init(&log);
    uint32_t id;
    assert(activity_add_entry(&log,activity_date_from_days(day),0,10,230,NULL,&id)==ACTIVITY_OK);
    assert(fit_stats(b,&log,day,7).sessions==8 && fit_total(b,&log,day).seconds==660);
    assert(activity_delete_entry(&log,id) && fit_stats(b,&log,day,7).seconds==420);
    fit.today=day+80;
    fit_start(&fit,&w);
    assert(fit.session.ghost==60 && fit.session.best==60 && fit.session.best_week==420);
    fit_day(b,day,false)->kg10=777;
    assert(fit_sync(b,&(RideHistory){0}));
    assert(!fit_stats(b,&log,day,80).seconds && fit_weight(b,day)==777);
}

static void coach(void) {
    WorkoutState w;
    workout_init(&w,12);
    w.settings.main_min=20;
    w.settings.warmup_half_min=0;
    w.settings.cooldown_half_min=2;
    w.settings.events_enabled=false;
    w.settings.profile.enabled=true;
    assert(workout_start(&w,0));
    fit_start(&fit,&w);
    fit.session.best=599;
    workout_tick(&w,600000,1700000000);
    assert(fit_notify(&fit,&w,600000));
    assert(fit.session.record && strstr(fit.banner,"10 min") && !fit_notify(&fit,&w,600001));
    workout_tick(&w,900000,1700000300);
    assert(fit_notify(&fit,&w,900000) && fit.session.half && fit.session.prompt_until==940);
    assert(!fit_extend(&w,&fit.session,10));
    workout_tick(&w,1190000,1700000590);
    assert(fit_offer(&w,&fit.session));
    assert(pulse_record(&w.pulse,&w.settings.profile,129,w.total_active_ms));
    fit_reading(&fit.session,&w);
    workout_tick(&w,1210000,1700000610);
    assert(workout_current_phase(&w)->type==PHASE_COOLDOWN);
    assert(pulse_record(&w.pulse,&w.settings.profile,118,w.total_active_ms));
    fit_reading(&fit.session,&w);
    assert(fit.session.before==129 && fit.session.after==118 && fit.session.pulses==2);
    assert(!fit_extend(&w,&fit.session,5));
}

static void recovery(void) {
    StorageIo io=sd_io_make(&file,"resume.bin");
    WorkoutState w;
    workout_init(&w,4);
    w.settings.main_min=5;
    w.settings.events_enabled=false;
    w.settings.warmup_half_min=0;
    w.settings.cooldown_half_min=2;
    assert(workout_start(&w,1000));
    fit_start(&fit,&w);
    workout_tick(&w,292000,1700000000);
    assert(fit_extend(&w,&fit.session,5) && w.total_planned_ms==660000);
    assert(!fit_extend(&w,&fit.session,10));
    workout_tick(&w,320000,1700000028);
    fit.session.effort[0]=(FitPoint){135,4};
    fit.session.checks=1;
    assert(fit_checkpoint(&w,&fit.session,1700000028,&io));
    FitCheckpoint p;
    WorkoutState other;
    workout_init(&other,88);
    other.settings=w.settings;
    assert(fit_read_checkpoint(&p,&other,&io));
    FitSession s;
    assert(fit_resume(&other,&s,&p,9000000));
    assert(s.extended==5 && s.effort[0].value==4);
    assert(other.phase_index==1 && other.phase_count==3 && other.phase_remaining_ms==281000);
    workout_tick(&other,9300000,1700009000);
    assert(other.is_paused && other.total_active_ms==319000 && !other.history.count);
    workout_toggle_pause(&other,9300000);
    workout_tick(&other,9641000,1700009341);
    assert(other.history.count==1 && other.history.items[0].active_sec==660);
    assert(!fit_read_checkpoint(&p,&other,&io));
    p.remaining=0;
    assert(!fit_resume(&w,&s,&p,42));
    assert(fit_forget(&io) && !fit_read_checkpoint(&p,&w,&io));
    workout_open_event(&w,321000);
    workout_quest_timer_set_secs(&w,60,true);
    workout_quest_timer_toggle(&w,321000);
    workout_tick(&w,326000,1700000034);
    assert(fit_checkpoint(&w,&fit.session,1700000034,&io));
    assert(fit_read_checkpoint(&p,&w,&io));
    assert(fit_resume(&w,&s,&p,10000000));
    assert(w.is_event_active && w.is_paused && !w.quest_timer.is_running);
    assert(w.quest_timer.remaining_ms==55000);
}

int main(int argc,char **argv) {
    assert(argc==2);
    if(!strcmp(argv[1],"journal")) journal();
    else if(!strcmp(argv[1],"archive")) archive();
    else if(!strcmp(argv[1],"coach")) coach();
    else if(!strcmp(argv[1],"recovery")) recovery();
    else return 1;
    return 0;
}
