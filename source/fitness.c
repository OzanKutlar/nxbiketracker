#include "fitness.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

static unsigned lower(const FitJournal *b,int d) {
    unsigned l=0,r=b->count;
    while(l<r) {
        unsigned m=(l+r)/2;
        if(b->days[m].day<d) l=m+1;
        else r=m;
    }
    return l;
}

const FitDay *fit_find(const FitJournal *b,int d) {
    unsigned i=lower(b,d);
    return i<b->count && b->days[i].day==d ? &b->days[i] : NULL;
}

FitDay *fit_day(FitJournal *b,int d,bool create) {
    unsigned i=lower(b,d);
    if(i<b->count && b->days[i].day==d) return &b->days[i];
    if(!create || b->count>=FIT_DAYS || d<0 || d>47481) return NULL;
    memmove(&b->days[i+1],&b->days[i],(b->count-i)*sizeof(FitDay));
    b->count++;
    b->days[i]=(FitDay){.day=d};
    return &b->days[i];
}

FitDay fit_total(const FitJournal *b,const ActivityLog *log,int day) {
    const FitDay *base=fit_find(b,day);
    FitDay d=base ? *base : (FitDay){.day=day};
    if(log) for(unsigned i=0;i<log->count;i++) {
        const ActivityEntry *a=&log->items[i];
        if(activity_date_to_days(a->date)!=day) continue;
        d.seconds+=a->duration_min*60u;
        d.kcal10+=a->kcal_tenths;
        d.rides++;
        d.completed++;
    }
    return d;
}

FitStats fit_stats(const FitJournal *b,const ActivityLog *log,int day,int n) {
    FitStats t={0};
    for(int i=0;i<n;i++) {
        FitDay d=fit_total(b,log,day+i);
        t.seconds+=d.seconds;
        t.kcal10+=d.kcal10;
        t.sessions+=d.rides;
        if(d.seconds) t.days++;
        if(d.seconds>t.peak) { t.peak=d.seconds; t.most=day+i; }
        if(d.kg10) { t.weights++; t.sum+=d.kg10; }
    }
    return t;
}

int fit_weight(const FitJournal *b,int day) {
    unsigned i=lower(b,day+1);
    while(i) if(b->days[--i].kg10) return b->days[i].kg10;
    return 0;
}

int fit_average(const FitJournal *b,int day) {
    FitStats t=fit_stats(b,NULL,day-6,7);
    return t.weights ? (int)((t.sum+t.weights/2)/t.weights) : 0;
}

// Detect torn writes and incompatible layouts before using any variable counts.
static uint32_t digest(const void *p,size_t n) {
    const uint8_t *v=p;
    uint32_t h=2166136261u;
    for(size_t i=0;i<n;i++) h=(h^v[i])*16777619u;
    return h;
}

static size_t book_size(const FitJournal *b) {
    return offsetof(FitJournal,days)+b->count*sizeof(FitDay);
}

static bool weight_ok(unsigned n) { return !n || (n>=300 && n<=3000); }

bool fit_load(FitJournal *b,const StorageIo *io) {
    size_t n=0;
    memset(b,0,sizeof(*b));
    if(!io->read(io->ctx,(uint8_t*)b,sizeof(*b),&n)) {
        memset(b,0,sizeof(*b));
        return true;
    }
    if(n<offsetof(FitJournal,days) || b->magic!=0x4A4E4C01 || b->count>FIT_DAYS ||
       !weight_ok(b->goal) || n!=book_size(b) || b->checksum!=digest(&b->magic,n-4)) goto bad;
    for(unsigned i=0;i<WORKOUT_MAX_HISTORY;i++)
        if(b->feedback[i].checks>FIT_CHECKS || b->feedback[i].mood>5) goto bad;
    for(unsigned i=0;i<b->count;i++) {
        FitDay *d=&b->days[i];
        if(d->day<0 || d->day>47481 || (i && d->day<=d[-1].day) ||
           !weight_ok(d->kg10) || d->plan>360 || d->mood>5 || d->effort>5 ||
           d->note[sizeof(d->note)-1]) goto bad;
    }
    return true;
bad:
    memset(b,0,sizeof(*b));
    return false;
}

bool fit_save(FitJournal *b,const StorageIo *io) {
    size_t n=book_size(b);
    b->magic=0x4A4E4C01;
    b->checksum=digest(&b->magic,n-4);
    return io->write(io->ctx,(const uint8_t*)b,n);
}

// The legacy CSV retains 50 rows. Its lifetime counter is the import watermark.
bool fit_sync(FitJournal *b,const RideHistory *h) {
    unsigned total=h->lifetime.total_rides;
    if(total<h->count) total=h->count;
    if(b->imported==total) return true;
    unsigned best=0;
    for(unsigned i=0;i<b->count;i++) {
        FitDay *d=&b->days[i];
        if(total<b->imported) {
            d->seconds=d->kcal10=d->longest=d->rides=d->completed=d->record=0;
            d->effort=d->mood=0;
        }
        if(d->longest>best) best=d->longest;
    }
    if(total<b->imported) b->imported=0;
    if(total-b->imported>h->count) b->imported=total-h->count;
    while(b->imported<total) {
        const RideHistoryItem *r=&h->items[total-b->imported-1];
        FitDay *d=fit_day(b,activity_date_to_days(activity_date_from_epoch(r->timestamp_sec)),true);
        if(!d) return false;
        d->seconds+=r->active_sec;
        d->kcal10+=r->pulse.kcal_tenths;
        d->rides++;
        d->completed+=r->completed_naturally;
        if(r->active_sec>d->longest) d->longest=r->active_sec;
        if(r->active_sec>best) { d->record=1; best=r->active_sec; }
        b->imported++;
    }
    return true;
}

void fit_start(Fitness *f,const WorkoutState *w) {
    FitSession *s=&f->session;
    *s=(FitSession){.next_prompt=900};
    f->minimal=false;
    f->live=true;
    f->next_save=0;
    f->modal=NONE_OPEN;
    f->banner_until=0;
    for(unsigned i=0;i<w->history.count;i++) {
        const RideHistoryItem *r=&w->history.items[i];
        if(r->mode==w->settings.mode) { s->ghost=r->active_sec; break; }
    }
    int monday=f->today-activity_day_of_week(activity_date_from_days(f->today));
    int last=-1;
    unsigned sum=0;
    for(unsigned i=0;i<f->book.count;i++) {
        const FitDay *d=&f->book.days[i];
        if(d->day>f->today) break;
        if(d->longest>s->best) s->best=d->longest;
        int week=d->day-activity_day_of_week(activity_date_from_days(d->day));
        if(week==monday) s->week+=d->seconds;
        else {
            if(week!=last) { last=week; sum=0; }
            sum+=d->seconds;
            if(sum>s->best_week) s->best_week=sum;
        }
    }
}

void fit_reading(FitSession *s,const WorkoutState *w) {
    unsigned t=w->total_active_ms/1000;
    const WorkoutPhase *p=workout_current_phase(w);
    if(!p) return;
    if(p->type==PHASE_COOLDOWN) {
        s->after=w->pulse.bpm;
        s->cool_at=t;
    } else if(workout_is_main_phase(p->type)) {
        s->before=w->pulse.bpm;
        s->main_at=t;
    }
    if(s->pulses==FIT_POINTS) {
        memmove(s->pulse,s->pulse+1,(FIT_POINTS-1)*sizeof(FitPoint));
        --s->pulses;
    }
    s->pulse[s->pulses++]=(FitPoint){t,w->pulse.bpm};
}

bool fit_offer(const WorkoutState *w,const FitSession *s) {
    const WorkoutPhase *p=workout_current_phase(w);
    return w->is_running && !w->is_event_active && !s->extended && p && workout_is_main_phase(p->type) &&
        (w->phase_index+1==w->phase_count || w->phases[w->phase_index+1].type==PHASE_COOLDOWN) &&
        w->phase_remaining_ms<=30000;
}

bool fit_extend(WorkoutState *w,FitSession *s,unsigned minutes) {
    if((minutes!=5 && minutes!=10) || !fit_offer(w,s) || w->phase_count>=WORKOUT_MAX_PHASES) return false;
    unsigned i=w->phase_index+1;
    memmove(w->phases+i+1,w->phases+i,(w->phase_count-i)*sizeof(WorkoutPhase));
    w->phases[i]=(WorkoutPhase){w->settings.mode==WORKOUT_MODE_ZONE2 ? PHASE_ZONE2 : PHASE_SLOW,
                               minutes*60000u,w->total_sets};
    w->phase_count++;
    w->total_planned_ms+=minutes*60000u;
    s->extended=minutes;
    w->can_undo_skip=false;
    return true;
}

bool fit_notify(Fitness *f,const WorkoutState *w,uint64_t now) {
    FitSession *s=&f->session;
    unsigned t=w->total_active_ms/1000;
    if(!w->is_running || w->is_paused || w->is_event_active) return false;
    bool ten=t/600>s->last_ten;
    bool half=!s->half && w->total_active_ms*2>=w->total_planned_ms;
    bool record=!s->record && s->best && t>s->best;
    bool week=!s->week_record && s->best_week && s->week<=s->best_week && t+s->week>s->best_week;
    if(t>=s->next_prompt) {
        if(!(f->book.flags&NO_PROMPTS)) s->prompt_until=t+40;
        s->next_prompt=(t/900+1)*900;
    }
    if(!(ten || half || week || record)) return false;
    s->last_ten=t/600;
    s->half|=half;
    s->record|=record;
    s->week_record|=week;
    const char *line=ten ? (t>=3600 ? "An hour or more in motion!" : t>=1800 ? "Strong consistency!" : "Finding your rhythm!") : "";
    snprintf(f->banner,sizeof(f->banner),"%u min   %s%s%s%s",t/60,
             half ? "Halfway!  " : "",record ? "Longest ride!  " : "",week ? "Best week!  " : "",line);
    f->banner_until=now+4200;
    return true;
}

static uint32_t plan_id(const WorkoutSettings *s) {
    uint32_t fields[]={s->mode,s->main_min,s->slow_half_min,s->fast_half_min,
                       s->warmup_half_min,s->cooldown_half_min,s->profile.enabled,
                       s->profile.age,s->profile.kg,s->profile.formula,s->profile.default_bpm};
    return digest(fields,sizeof(fields));
}

bool fit_forget(const StorageIo *io) {
    uint8_t empty[4]={0};
    return io->write(io->ctx,empty,sizeof(empty));
}

bool fit_checkpoint(const WorkoutState *w,const FitSession *s,uint64_t epoch,const StorageIo *io) {
    if(!w->is_running || w->completed_event_count>WORKOUT_MAX_COMPLETED_EVENTS) return false;
    FitCheckpoint p={.magic=0x4E584301,.imported=w->history.lifetime.total_rides,.phase=w->phase_index,
        .remaining=w->phase_remaining_ms,.active=w->total_active_ms,.epoch=epoch,
        .pulse=w->pulse,.session=*s,.completed=w->completed_event_count,.signature=plan_id(&w->settings)};
    memcpy(p.events,w->completed_events,p.completed*WORKOUT_EVENT_TEXT_MAX);
    p.next_event=w->next_event_in_ms;
    if(w->is_event_active) {
        memcpy(p.active_event,w->current_event_text,sizeof(p.active_event));
        p.event_ms=w->quest_timer.remaining_ms;
        p.event_default=w->quest_timer.default_ms;
        p.detected=w->quest_timer.detected;
    }
    p.checksum=digest(&p.magic,sizeof(p)-4);
    return io->write(io->ctx,(const uint8_t*)&p,sizeof(p));
}

// Rebuild the schedule from trusted settings. Never restore pointers, device
// handles, raw sensor frames, clock baselines or a previous copy of history.
static bool restore(WorkoutState *w,const FitCheckpoint *p,uint64_t now) {
    if(p->magic!=0x4E584301 || p->checksum!=digest(&p->magic,sizeof(*p)-4) ||
       p->imported!=w->history.lifetime.total_rides || p->signature!=plan_id(&w->settings) ||
       p->completed>WORKOUT_MAX_COMPLETED_EVENTS || p->session.pulses>FIT_POINTS ||
       p->session.checks>FIT_CHECKS || p->pulse.accepted_ms>p->active ||
       p->pulse.bpm>PULSE_MAX_BPM || (p->pulse.assumed && p->pulse.bpm<PULSE_MIN_BPM) || !isfinite(p->pulse.kcal) || !isfinite(p->pulse.kcal_per_min) ||
       p->pulse.kcal<0 || p->pulse.kcal>100000 || p->pulse.kcal_per_min<0 || p->pulse.kcal_per_min>1000)
        return false;
    if(!workout_start(w,now)) return false;
    if(p->session.extended) {
        w->phase_index=w->phase_count-1;
        if(w->phases[w->phase_index].type==PHASE_COOLDOWN && w->phase_index) --w->phase_index;
        w->phase_remaining_ms=1;
        FitSession temp={0};
        if(!fit_extend(w,&temp,p->session.extended)) return false;
    }
    if(p->phase>=w->phase_count || !p->remaining || p->remaining>w->phases[p->phase].duration_ms ||
       p->active>w->total_planned_ms+WORKOUT_MAX_PHASES*WORKOUT_UNDO_SKIP_MS) return false;
    w->is_paused=true;
    w->phase_index=p->phase;
    w->phase_remaining_ms=p->remaining;
    w->total_active_ms=p->active;
    w->pulse=p->pulse;
    if(p->next_event < -86400000 || p->next_event > 86400000) return false;
    w->next_event_in_ms=p->next_event;
    if(p->active_event[0]) {
        if(p->event_default<5000 || p->event_default>600000 || p->event_ms>p->event_default) return false;
        w->is_event_active=true;
        w->event_opened_ms=now;
        memcpy(w->current_event_text,p->active_event,sizeof(w->current_event_text));
        w->current_event_text[WORKOUT_EVENT_TEXT_MAX-1]=0;
        workout_quest_timer_set_secs(w,p->event_default/1000,p->detected!=0);
        w->quest_timer.remaining_ms=p->event_ms;
    }
    w->completed_event_count=p->completed;
    memcpy(w->completed_events,p->events,p->completed*WORKOUT_EVENT_TEXT_MAX);
    for(unsigned i=0;i<p->completed;i++) w->completed_events[i][WORKOUT_EVENT_TEXT_MAX-1]=0;
    return true;
}

bool fit_read_checkpoint(FitCheckpoint *p,const WorkoutState *w,const StorageIo *io) {
    size_t n=0;
    if(!io->read(io->ctx,(uint8_t*)p,sizeof(*p),&n) || n!=sizeof(*p)) return false;
    WorkoutState copy=*w;
    return restore(&copy,p,0);
}

bool fit_resume(WorkoutState *w,FitSession *s,const FitCheckpoint *p,uint64_t now) {
    WorkoutState copy=*w;
    if(!restore(&copy,p,now)) return false;
    *w=copy;
    *s=p->session;
    return true;
}
