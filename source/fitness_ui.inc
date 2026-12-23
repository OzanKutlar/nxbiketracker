// Dashboard uses the same frame buffer, font renderer and palette as Ride.
#include <stdarg.h>
static void label(Canvas *c,int x,int y,int size,Rgb col,int width,const char *pattern,...)
    __attribute__((format(printf,7,8)));
static void label(Canvas *c,int x,int y,int size,Rgb col,int width,const char *pattern,...) {
    char text[200];
    va_list args;
    va_start(args,pattern);
    vsnprintf(text,sizeof(text),pattern,args);
    va_end(args);
    ui_font_draw(c,x,y,text,size,size>=23 ? UI_FONT_BOLD : UI_FONT_SEMIBOLD,col,255,width,false);
}
static void center(Canvas *c,int x,int y,int size,Rgb col,const char *text) {
    ui_font_draw_centered(c,x,y,text,size,UI_FONT_BOLD,col,255,false);
}
static const char *kg(char out[32],int value) {
    if(value) snprintf(out,32,"%d.%d kg",value/10,value%10);
    else strcpy(out,"--");
    return out;
}
static void fit_meter(Canvas *c,int x,int y,int width,int height,float p,Rgb ink) {
    fill_round_rect(c,x,y,width,height,height/2,COL_BTN,255);
    int n=(int)(width*clampf(p,0,1));
    if(n>0) fill_round_rect(c,x,y,n,height,height/2,ink,255);
}
static void fit_row(Canvas *c,int x,int y,int width,int height,const char *title,const char *sub,bool focus) {
    fill_round_rect(c,x,y,width,height,14,focus ? COL_ACTIVE : COL_INSET,255);
    if(focus) stroke_round_rect(c,x,y,width,height,14,2,COL_MINT,255);
    label(c,x+22,y+(sub?11:(height-23)/2),23,COL_WHITE,width-68,"%s",title);
    if(sub) label(c,x+22,y+height-29,17,focus ? COL_MINT : COL_MUTED,width-68,"%s",sub);
    draw_chevron_icon(c,x+width-27,y+height/2,12,true,focus ? COL_MINT : COL_DIM,255);
}

static void fit_tabs(Canvas *c,const UiViewModel *vm) {
    const char *tabs[]={"Today","Ride","Calendar","Progress","Profile"};
    fill_rect(c,0,0,1280,58,COL_HEADER,255);
    draw_bike(c,64,36,0.4f,COL_AQUA,COL_WHITE);
    center(c,161,18,20,COL_DIM,"L");
    center(c,1126,18,20,COL_DIM,"R");
    for(int i=0;i<FIT_TAB_COUNT;i++) {
        bool on=i==vm->fit->tab;
        int x=200+i*180;
        if(on) fill_round_rect(c,x+20,51,140,5,2,COL_AQUA,255);
        center(c,x+90,17,23,on ? COL_AQUA : COL_MUTED,tabs[i]);
    }
    draw_battery(c,1246,18,vm);
}

static void fit_footer(Canvas *c,const char *help) {
    fill_rect(c,0,660,1280,60,COL_HEADER,255);
    fill_rect(c,0,660,1280,1,COL_BORDER,155);
    label(c,45,680,19,COL_WHITE,1160,"%s",help);
}
static void fit_today(Canvas *c,const UiViewModel *vm) {
    const Fitness *f=vm->fit;
    const FitJournal *b=&f->book;
    ActivityDate d=activity_date_from_days(f->today);
    FitDay t=fit_total(b,vm->activity,f->today);
    FitDay next=fit_total(b,NULL,f->today+1);
    int mon=f->today-activity_day_of_week(d);
    FitStats wk=fit_stats(b,vm->activity,mon,7);
    int goal=vm->workout->settings.daily_time_goal_min;
    panel(c,34,83,726,551,22,COL_CARD_DARK);
    label(c,68,113,19,COL_AQUA,430,"%s  /  %u %s %u",activity_weekday_short(activity_day_of_week(d)),d.day,activity_month_name(d.month),d.year);
    label(c,66,150,43,COL_WHITE,640,t.rest ? "Rest day" : "Today in motion");
    draw_arc_aa(c,207,348,107,11,0,1,COL_BTN,255);
    draw_arc_aa(c,207,348,107,11,0,(float)t.seconds/(goal*60),COL_AQUA,255);
    draw_arc_aa(c,207,348,82,6,0,1,COL_BTN,255);
    draw_arc_aa(c,207,348,82,6,0,(float)t.kcal10/(10*vm->workout->settings.daily_kcal_goal),COL_AMBER,255);
    char text[80],weight[32];
    snprintf(text,sizeof(text),"%u",t.seconds/60);
    center(c,207,306,58,COL_WHITE,text);
    center(c,207,371,16,COL_MINT,"MINUTES");
    label(c,365,244,18,COL_AQUA,310,"ACTIVE TIME");
    label(c,365,271,31,COL_WHITE,330,"%u / %d min",t.seconds/60,goal);
    label(c,365,333,18,COL_AMBER,310,"ENERGY   /   ESTIMATE");
    label(c,365,360,29,COL_WHITE,342,"%u / %u kcal",t.kcal10/10,vm->workout->settings.daily_kcal_goal);
    label(c,365,422,19,COL_MUTED,340,"%u %s logged today",t.rides,t.rides==1 ? "session" : "sessions");
    fill_rect(c,68,489,654,1,COL_BORDER,150);
    label(c,68,517,17,COL_BLUE_LIGHT,225,"THIS WEEK");
    label(c,68,548,29,COL_WHITE,260,"%llu min",(unsigned long long)wk.seconds/60);
    for(int i=0;i<7;i++) {
        int x=345+i*54;
        FitDay a=fit_total(b,vm->activity,mon+i);
        center(c,x,519,16,mon+i==f->today ? COL_MINT : COL_DIM,activity_weekday_short(i));
        draw_arc_aa(c,x,567,16,3,0,1,COL_BTN,255);
        draw_arc_aa(c,x,567,16,3,0,(float)a.seconds/(goal*60),COL_AQUA,255);
        if(a.completed) draw_check_icon(c,x,567,13,COL_WHITE,255);
    }
    label(c,805,108,32,COL_WHITE,430,"Quick actions");
    label(c,806,151,17,COL_MUTED,438,"Use the stick to choose, then press A");
    WorkoutSettings plan=vm->workout->settings;
    if(t.plan) plan.main_min=t.plan;
    WorkoutPreview preview;
    workout_compute_preview(&plan,&preview);
    snprintf(text,sizeof(text),"%s   /   %u:%02u total",plan.mode ? "Intervals" : "Zone 2",(unsigned)(preview.total_ms/60000),(unsigned)(preview.total_ms/1000%60));
    fit_row(c,794,188,451,80,"Start ride",text,f->row==0);
    bool hide=b->flags&HIDE_KG;
    fit_row(c,794,279,451,80,hide ? "Today's journal" : t.kg10 ? "Edit weigh-in" : "Weigh in",
            hide ? "Notes and plans" : t.kg10 ? kg(weight,t.kg10) : "No entry today",f->row==1);
    snprintf(text,sizeof(text),"%u min main session",next.plan);
    fit_row(c,794,370,451,80,"Plan tomorrow",next.rest ? "Rest day" : next.plan ? text : "Set minutes or mark a rest day",f->row==2);
    fit_row(c,794,461,451,80,"Ride history","Sessions and manual entries",f->row==3);
    label(c,804,574,17,COL_MUTED,432,"%s",t.note[0] ? t.note : "Change ride settings in the Ride tab.");
    fit_footer(c,hide ? "A  Select      X  Journal      Y  Tomorrow      ZR  Start      L / R  Tabs      +  Exit" :
                        "A  Select      X  Weigh in      Y  Tomorrow      ZR  Start      L / R  Tabs      +  Exit");
}

static void fit_calendar(Canvas *c,const UiViewModel *vm) {
    const Fitness *f=vm->fit;
    const FitJournal *b=&f->book;
    ActivityDate d=activity_date_from_days(f->day);
    bool weight=!(b->flags&HIDE_KG);
    FitDay t=fit_total(b,vm->activity,f->day);
    panel(c,32,80,846,560,18,COL_CARD_DARK);
    panel(c,896,80,351,560,18,COL_CARD_DARK);
    label(c,62,104,30,COL_WHITE,380,"%s %u",activity_month_name(d.month),d.year);
    label(c,462,113,16,COL_MINT,210,"Active time");
    if(weight) label(c,604,113,16,COL_SKY,250,"Weight   /   month range");
    for(int i=0;i<7;i++) center(c,111+116*i,160,18,COL_DIM,activity_weekday_short(i));
    int n=activity_days_in_month(d.year,d.month);
    int first=f->day-d.day+1,off=activity_day_of_week(activity_date_from_days(first));
    int lo=3000,hi=0;
    for(int i=0;i<n;i++) {
        const FitDay *r=fit_find(b,first+i);
        if(!r || !r->kg10) continue;
        if(lo>r->kg10) lo=r->kg10;
        if(hi<r->kg10) hi=r->kg10;
    }
    for(int i=0;i<n;i++) {
        int x=56+(i+off)%7*116,y=192+(i+off)/7*72;
        FitDay a=fit_total(b,vm->activity,first+i);
        bool sel=a.day==f->day;
        fill_round_rect(c,x,y,108,64,10,sel ? COL_ACTIVE : COL_INSET,255);
        if(sel) stroke_round_rect(c,x,y,108,64,10,2,COL_MINT,255);
        label(c,x+10,y+8,20,a.day==f->today ? COL_AMBER : COL_WHITE,40,"%d",i+1);
        if(a.completed) draw_check_icon(c,x+60,y+18,14,COL_MINT,255);
        if(a.record) draw_spark_icon(c,x+86,y+18,15,COL_AMBER,255);
        else if(a.rest) draw_arc_aa(c,x+86,y+18,7,1,0,1,COL_TEAL,255);
        else if(a.plan) draw_clock_icon(c,x+86,y+18,15,COL_BLUE_LIGHT,255);
        if(a.seconds) fit_meter(c,x+10,y+37,88,6,(float)a.seconds/(vm->workout->settings.daily_time_goal_min*60),COL_AQUA);
        if(weight && a.kg10) fit_meter(c,x+10,y+49,88,6,(float)(a.kg10-lo+5)/(hi-lo+10),COL_SKY);
    }
    char buf[32];
    label(c,923,110,28,COL_WHITE,300,"%s, %u %s",activity_weekday_short(activity_day_of_week(d)),d.day,activity_month_short(d.month));
    label(c,923,164,30,COL_MINT,300,"%u min",t.seconds/60);
    label(c,923,205,18,COL_MUTED,300,"%u sessions    /    %u kcal",t.rides,t.kcal10/10);
    if(weight) label(c,923,252,25,COL_SKY,300,"%s",t.kg10 ? kg(buf,t.kg10) : "No weigh-in");
    if(t.rest) label(c,923,296,19,COL_TEAL,300,"Rest day");
    else if(t.plan) label(c,923,296,19,COL_MUTED,300,"Planned main ride   %u min",t.plan);
    else if(t.record) label(c,923,296,19,COL_AMBER,300,"Personal record");
    if(t.effort || t.mood) {
        char effort[12]="--",mood[12]="--";
        if(t.effort) snprintf(effort,12,"%u/5",t.effort);
        if(t.mood) snprintf(mood,12,"%u/5",t.mood);
        label(c,923,331,17,COL_MUTED,300,"Effort  %s    Mood  %s",effort,mood);
    }
    ui_font_draw_wrapped(c,923,374,293,3,24,t.note[0] ? t.note : "No note",18,UI_FONT_REGULAR,COL_MUTED,255,false);
    action(c,917,476,309,58,weight ? "Journal & weight" : "Day journal",COL_ACTIVE,21);
    action(c,917,548,309,58,"Activity entries",COL_BTN,20);
    fit_footer(c,"Stick  Select day      A  Edit day      X / Y  Month      ZR  Activity      B  Today      L / R  Tabs");
}

static void fit_profile(Canvas *c,const UiViewModel *vm) {
    const Fitness *f=vm->fit;
    const FitJournal *b=&f->book;
    label(c,69,92,33,COL_WHITE,560,"Profile & preferences");
    const char *names[]={"Heartbeat & calorie profile","Activity goals","Weight goal","Show weight","Moving scenery","Effort reminders"};
    char buf[32],info[60],hr[32];
    if(vm->workout->settings.profile.enabled) snprintf(hr,sizeof(hr),"Sensor On");
    else if(vm->workout->settings.profile.default_bpm) snprintf(hr,sizeof(hr),"Off (%u BPM)",(unsigned)vm->workout->settings.profile.default_bpm);
    else snprintf(hr,sizeof(hr),"Sensor Off");
    snprintf(info,sizeof(info),"%u min   /   %u kcal",vm->workout->settings.daily_time_goal_min,vm->workout->settings.daily_kcal_goal);
    for(int i=0;i<6;i++) {
        const char *v=i==0 ? hr : i==1 ? info : i==2 ? (b->flags&HIDE_KG ? "Hidden" : kg(buf,b->goal)) :
            b->flags&(1u<<(i-3)) ? "Off" : "On";
        fit_row(c,62,154+i*76,1156,66,names[i],NULL,f->row==i);
        label(c,915,176+i*76,20,COL_MINT,240,"%s",v);
    }
    label(c,72,619,17,COL_DIM,1120,"Weigh-ins stay separate from the calorie profile. Your journal is saved on this SD card.");
    fit_footer(c,"Up / Down  Select      A  Open or toggle      B  Today      L / R  Tabs");
}

static void trend_chart(Canvas *c,const Fitness *f) {
    const FitJournal *b=&f->book;
    if(b->flags&HIDE_KG) {
        center(c,640,326,30,COL_MUTED,"Weight is hidden in Profile");
        return;
    }
    int first=0,latest=fit_weight(b,f->today),start=f->today;
    for(unsigned i=0;i<b->count && b->days[i].day<=f->today;i++) if(b->days[i].kg10) {
        first=b->days[i].kg10;
        start=b->days[i].day;
        break;
    }
    int span[]={7,30,90,f->today-start+1};
    const char *caption[]={"7 days","30 days","90 days","All time"};
    int n=span[f->range],from=f->today-n+1;
    char val[32];
    const char *metrics[]={"START","LATEST","7-DAY MEAN","GOAL"};
    int v[]={first,latest,fit_average(b,f->today),b->goal};
    for(int i=0;i<4;i++) {
        int x=65+i*297;
        label(c,x,179,16,COL_DIM,250,"%s",metrics[i]);
        label(c,x,207,32,i==2 ? COL_MINT : COL_WHITE,260,"%s",kg(val,v[i]));
    }
    if(first && latest && b->goal && first!=b->goal)
        fit_meter(c,65,260,1140,8,(float)(latest-first)/(b->goal-first),COL_TEAL);
    label(c,66,292,19,COL_WHITE,300,"%s",caption[f->range]);
    label(c,753,293,17,COL_SKY,235,"Daily weigh-ins");
    label(c,985,293,17,COL_MINT,235,"7-day rolling mean");
    int lo=3001,hi=0;
    for(unsigned i=0;i<b->count;i++) {
        const FitDay *d=&b->days[i];
        if(!d->kg10 || d->day<from-6 || d->day>f->today) continue;
        if(lo>d->kg10) lo=d->kg10;
        if(hi<d->kg10) hi=d->kg10;
    }
    if(!fit_stats(b,NULL,from,n).weights) {
        center(c,640,451,25,COL_DIM,"No weigh-ins in this range");
        return;
    }
    lo-=3; hi+=3;
    for(int i=0;i<=4;i++) {
        int y=349+i*56;
        fill_rect(c,157,y,1040,1,COL_BORDER,182);
        label(c,65,y-9,15,COL_MUTED,87,"%s",kg(val,hi-(hi-lo)*i/4));
    }
    int px=0,py=0;
    for(int i=0;i<n;i++) {
        const FitDay *d=fit_find(b,from+i);
        int avg=fit_average(b,from+i);
        int x=157+(n>1 ? i*1040/(n-1) : 520);
        if(avg) {
            int y=349+224*(hi-avg)/(hi-lo);
            if(px) draw_line_aa(c,px,py,x,y,2,COL_AQUA,235);
            else fill_circle_aa(c,x,y,3,COL_AQUA,255);
            px=x; py=y;
        } else px=0;
        if(d && d->kg10) fill_circle_aa(c,x,349+224*(hi-d->kg10)/(hi-lo),n>90 ? 2 : 5,COL_SKY,255);
    }
    ActivityDate d=activity_date_from_days(from);
    label(c,157,592,16,COL_DIM,270,"%u %s %u",d.day,activity_month_short(d.month),d.year);
    label(c,1148,592,16,COL_DIM,80,"Today");
}

static void fit_reports(Canvas *c,const UiViewModel *vm) {
    const Fitness *f=vm->fit;
    const FitJournal *b=&f->book;
    const char *tabs[]={"Weight trend","Weekly","Monthly","Year map"};
    for(int i=0;i<4;i++) action(c,48+i*296,83,282,54,tabs[i],f->report==i ? COL_ACTIVE : COL_BTN,21);
    panel(c,35,151,1210,490,19,COL_CARD_DARK);
    bool show=!(b->flags&HIDE_KG);
    if(f->report==FIT_TREND) trend_chart(c,f);
    else if(f->report==FIT_WEEKS) {
        int monday=f->today-activity_day_of_week(activity_date_from_days(f->today));
        const char *names[]={"Active minutes","Sessions","Estimated kcal","Average weight"};
        for(int j=0;j<2;j++) {
            int x=514+j*360;
            FitStats t=fit_stats(b,vm->activity,monday-j*7,7);
            char buf[32];
            label(c,x,207,23,j ? COL_MUTED : COL_MINT,340,j ? "Last week" : "This week so far");
            for(int i=0;i<(show?4:3);i++) {
                int y=281+i*81;
                if(!j) {
                    fill_rect(c,76,y-20,1108,1,COL_BORDER,150);
                    label(c,81,y,23,COL_MUTED,400,"%s",names[i]);
                }
                if(i==3) label(c,x,y,28,COL_WHITE,300,"%s",kg(buf,t.weights ? (t.sum+t.weights/2)/t.weights : 0));
                else label(c,x,y,28,COL_WHITE,300,"%llu",(unsigned long long)(i==0 ? t.seconds/60 : i==1 ? t.sessions : t.kcal10/10));
            }
        }
        label(c,79,595,17,COL_DIM,1080,"Monday to Sunday. Weight averages use logged days only. Includes manual activity.");
    } else if(f->report==FIT_MONTH) {
        int start=activity_date_to_days((ActivityDate){f->year,f->month,1});
        int n=activity_days_in_month(f->year,f->month);
        FitStats t=fit_stats(b,vm->activity,start,n);
        label(c,76,189,34,COL_WHITE,630,"%s %d",activity_month_name(f->month),f->year);
        label(c,76,257,23,COL_MINT,1100,"%u active days      /      %llu min      /      %u sessions      /      %llu kcal estimated",
            t.days,(unsigned long long)t.seconds/60,t.sessions,(unsigned long long)t.kcal10/10);
        int first=0,last=0;
        for(int i=0;i<n;i++) {
            FitDay d=fit_total(b,vm->activity,start+i);
            if(d.kg10) { if(!first) first=d.kg10; last=d.kg10; }
            int x=80+i*36;
            int h=t.peak ? (int)(170ULL*d.seconds/t.peak) : 0;
            fill_round_rect(c,x,499-h,23,h+4,4,t.peak && d.seconds==t.peak ? COL_AMBER : h ? COL_AQUA : COL_BORDER,255);
            label(c,x+1,518,15,COL_MUTED,32,"%d",i+1);
        }
        if(t.peak) label(c,78,573,20,COL_AMBER,560,"Most active    %u %s   /   %u min",activity_date_from_days(t.most).day,activity_month_short(f->month),t.peak/60);
        if(show && first) {
            char a[32],z[32];
            label(c,666,573,20,COL_SKY,530,"Weight    %s   to   %s",kg(a,first),kg(z,last));
        }
    } else {
        int jan=activity_date_to_days((ActivityDate){f->year,1,1});
        int n=337+activity_days_in_month(f->year,2);
        int offset=activity_day_of_week(activity_date_from_days(jan));
        FitStats t=fit_stats(b,vm->activity,jan,n);
        label(c,78,195,33,COL_WHITE,500,"%d   /   Consistency",f->year);
        label(c,78,249,21,COL_MINT,1100,"%u active days    /    %llu min",t.days,(unsigned long long)t.seconds/60);
        for(int i=0;i<n;i++) {
            int x=130+(i+offset)/7*20,y=355+(i+offset)%7*25;
            ActivityDate date=activity_date_from_days(jan+i);
            FitDay d=fit_total(b,vm->activity,jan+i);
            if(date.day==1) label(c,x,316,15,COL_DIM,70,"%s",activity_month_short(date.month));
            float ratio=clampf((float)d.seconds/(vm->workout->settings.daily_time_goal_min*60),0,1);
            Rgb col=d.seconds ? mix_color(COL_ACTIVE,COL_AQUA,ratio) : COL_BTN;
            fill_round_rect(c,x,y,16,20,4,col,jan+i>f->today ? 65 : 255);
        }
        for(int i=0;i<7;i+=2) label(c,77,357+i*25,15,COL_DIM,49,"%s",activity_weekday_short(i));
        label(c,79,566,18,COL_MUTED,1100,"Brighter days have more active minutes. Full brightness marks your daily time goal.");
    }
    fit_footer(c,"Up / Down  Reports      Left / Right  Change range or date      B  Today      L / R  Tabs");
}

static void fit_pulse_chart(Canvas *c,const FitSession *s,uint64_t active,int x,int y,int width,int h) {
    unsigned t=(unsigned)(active/1000);
    int px=0,py=0;
    fill_rect(c,x,y+h,width,1,COL_BORDER,190);
    for(unsigned i=0;i<s->pulses;i++) {
        FitPoint p=s->pulse[i];
        if(p.at>t) continue;
        int u=x+(int)((uint64_t)width*p.at/(t?t:1));
        int v=y+(int)(h*clampf((210.0f-p.value)/170,0,1));
        if(i && p.at-s->pulse[i-1].at<=85) draw_line_aa(c,px,py,u,v,1.8f,COL_RED,240);
        fill_circle_aa(c,u,v,3,COL_WHITE,255);
        px=u; py=v;
    }
}

static void fit_dialog(Canvas *c,const UiViewModel *vm) {
    const Fitness *f=vm->fit;
    const FitSession *s=&f->session;
    int modal=f->modal;
    if(!modal) return;
    fill_rect(c,0,0,1280,720,COL_HEADER,203);
    panel(c,199,65,882,609,26,COL_CARD_DARK);
    char buf[90],val[32];
    const char *ok="Confirm",*back="Cancel";
    if(modal==RESUME_RIDE) {
        center(c,640,144,38,COL_WHITE,"Ride interrupted");
        workout_format_duration(f->saved.active/1000,true,buf,sizeof(buf));
        center(c,640,253,69,COL_MINT,buf);
        center(c,640,340,19,COL_DIM,"ACTIVE TIME SAVED");
        center(c,640,446,24,f->discard ? COL_AMBER : COL_WHITE,f->discard ? "Discard this unfinished ride?" : "Resume paused. Time away will not be added.");
        ok=f->discard ? "Discard ride" : "Resume ride";
        back=f->discard ? "Keep ride" : "Discard...";
    } else if(modal==DAY_EDITOR || modal==WEIGHT_TARGET) {
        bool goal=modal==WEIGHT_TARGET;
        const FitDay *d=&f->draft;
        ActivityDate date=activity_date_from_days(d->day);
        snprintf(buf,sizeof(buf),"%s   /   %u %s %u",activity_weekday_short(activity_day_of_week(date)),date.day,activity_month_name(date.month),date.year);
        center(c,640,103,32,COL_WHITE,goal ? "Weight goal" : buf);
        center(c,640,154,17,COL_MUTED,"Left / Right to adjust     X to clear     ZR to save");
        for(int i=0;i<(goal ? 1 : 5);i++) {
            int y=195+i*70;
            bool on=f->field==i;
            bool locked=!goal && !i && (d->day>f->today || (f->book.flags&HIDE_KG));
            const char *name[]={"Weight","Main ride","Rest day","Note","Save day"};
            fill_round_rect(c,242,y,796,60,12,on ? COL_ACTIVE : COL_INSET,255);
            label(c,268,y+19,21,locked ? COL_DIM : COL_WHITE,201,"%s",goal ? "Goal" : name[i]);
            if(!i || i==1) {
                if(locked) { label(c,561,y+19,20,COL_DIM,410,d->day>f->today ? "Available on this date" : "Hidden"); continue; }
                snprintf(buf,sizeof(buf),"%u min",d->plan);
                center(c,484,y+15,26,COL_MINT,"-");
                center(c,643,y+18,23,COL_WHITE,i ? (d->plan ? buf : "Unplanned") : kg(val,goal ? f->value : d->kg10));
                center(c,932,y+15,26,COL_MINT,"+");
            } else if(i==2) center(c,640,y+18,23,COL_WHITE,d->rest ? "On" : "Off");
            else if(i==3) label(c,464,y+20,18,COL_MUTED,544,"%s",*d->note ? d->note : "Press A to write");
            else draw_check_icon(c,978,y+29,24,COL_MINT,255);
        }
        if(goal) center(c,640,359,21,COL_MUTED,"Set a personal target or clear it at any time.");
        ok=f->field==3 ? "Edit note" : f->field==2 ? "Toggle" : "Save";
    } else if(modal==RIDE_TOOLS) {
        center(c,640,98,30,COL_WHITE,"Ride controls");
        char hr_opt[48];
        if (vm->workout->settings.profile.enabled) {
            snprintf(hr_opt, sizeof(hr_opt), "%s",
                     vm->camera && vm->camera->running ? "Skip pulse check" : "Check pulse now");
        } else if (vm->workout->settings.profile.default_bpm) {
            snprintf(hr_opt, sizeof(hr_opt), "Assumed HR: %u BPM",
                     (unsigned)vm->workout->settings.profile.default_bpm);
        } else {
            snprintf(hr_opt, sizeof(hr_opt), "Heartbeat sensor off");
        }
        const char *options[]={f->minimal ? "Full dashboard" : "Focus mode",
            hr_opt,
            "Log effort",vm->workout->settings.sound_enabled ? "Mute sound" : "Enable sound",
            vm->workout->can_undo_skip ? "Undo last skip" : "No skip to undo",
            "Add 5 min","Add 10 min"};
        for(int i=0;i<7;i++) {
            int y=156+i*60;
            fit_row(c,249,y,782,52,options[i],NULL,f->choice==i);
            if(i>=5 && !fit_offer(vm->workout,s))
                label(c,593,y+17,16,COL_DIM,390,s->extended ? "Already extended" : "Final 30 seconds of the main ride");
        }
        ok="Select";
    } else {
        bool mood=modal==REFLECT;
        const char *feeling[]={"Drained","Tired","Okay","Good","Great"};
        const char *effort[]={"Very easy","Easy","Moderate","Hard","Very hard"};
        center(c,640,116,33,COL_WHITE,mood ? "How do you feel now?" : "How hard does this feel?");
        if(s->pulses) fit_pulse_chart(c,s,vm->workout->total_active_ms,320,192,640,66);
        else center(c,640,209,19,COL_DIM,"Optional check-in");
        for(int i=0;i<5;i++) {
            int x=360+i*140;
            bool on=f->choice==i;
            fill_round_rect(c,x-64,290,128,137,16,on ? COL_ACTIVE : COL_INSET,255);
            if(on) stroke_round_rect(c,x-64,290,128,137,16,2,COL_MINT,255);
            if(mood) {
                draw_arc_aa(c,x,340,28,2,0,1,COL_AMBER,255);
                for(int j=-1;j<=1;j+=2) {
                    fill_circle_aa(c,x+j*9,333,3,COL_AMBER,255);
                    draw_line_aa(c,x,349,x+j*11,349-(i-2)*3,1.5f,COL_AMBER,255);
                }
            } else {
                snprintf(buf,sizeof(buf),"%d",i+1);
                center(c,x,320,40,COL_WHITE,buf);
            }
            center(c,x,383,18,COL_WHITE,mood ? feeling[i] : effort[i]);
        }
        if(s->before && s->after)
            snprintf(buf,sizeof(buf),"Main %u BPM    /    Cooldown %u BPM    /    %+d over %u:%02u",s->before,s->after,s->after-s->before,(s->cool_at-s->main_at)/60,(s->cool_at-s->main_at)%60);
        else snprintf(buf,sizeof(buf),"%u pulse readings    /    %u effort check-ins",s->pulses,s->checks);
        center(c,640,473,21,COL_SKY,buf);
        if(mood && s->ghost) {
            int diff=(int)(vm->workout->total_active_ms/1000)-(int)s->ghost;
            snprintf(buf,sizeof(buf),"%s%d:%02d vs your previous ride in this mode",diff<0 ? "-" : "+",abs(diff)/60,abs(diff)%60);
            center(c,640,520,19,COL_MUTED,buf);
        }
        ok="Save"; back="Skip";
    }
    char bt[48],at[48];
    snprintf(bt,sizeof(bt),"B   %s",back); snprintf(at,sizeof(at),"A   %s",ok);
    action(c,245,592,379,58,bt,COL_BTN,21);
    action(c,656,592,379,58,at,COL_ACTIVE,21);
}

static void fit_ride(Canvas *c,const UiViewModel *vm) {
    const Fitness *f=vm->fit;
    const WorkoutState *w=vm->workout;
    const FitSession *s=&f->session;
    const WorkoutPhase *phase=workout_current_phase(w);
    if(!phase || w->is_event_active) return;
    unsigned sec=w->total_active_ms/1000;
    bool cool=phase->type==PHASE_COOLDOWN;
    bool scan=vm->camera && vm->camera->running;
    if(f->minimal && !scan && !w->end_confirm_pending && !w->skip_confirm_pending &&
       !(w->pulse.readings && w->total_active_ms-w->pulse.accepted_ms<4000)) {
        fill_rect(c,0,0,1280,720,COL_HEADER,255);
        char t[60];
        center(c,640,109,43,COL_MINT,w->is_paused ? "Paused" : workout_phase_label(phase->type));
        workout_format_duration((w->phase_remaining_ms+999)/1000,false,t,sizeof(t));
        center(c,640,214,strlen(t)>5 ? 158 : 214,COL_WHITE,t);
        fit_meter(c,180,485,920,12,1-(float)w->phase_remaining_ms/phase->duration_ms,COL_AQUA);
        snprintf(t,sizeof(t),"Next    /    %s",w->phase_index+1<w->phase_count ? workout_phase_label(w->phases[w->phase_index+1].type) : "Finish");
        center(c,640,552,29,COL_BLUE_LIGHT,t);
        center(c,640,666,18,COL_DIM,"Up  Dashboard     A  Pause / resume     ZR  Controls");
        return;
    }
    if(w->settings.profile.enabled && !scan && s->pulses) {
        fill_round_rect(c,41,192,270,94,13,COL_HEADER,220);
        label(c,57,204,15,COL_MUTED,245,"PULSE HISTORY   /   BPM");
        fit_pulse_chart(c,s,w->total_active_ms,59,230,234,42);
    }
    if(s->ghost) {
        int x=965,y=198;
        fill_round_rect(c,x,y,275,96,14,COL_HEADER,225);
        label(c,x+17,y+12,16,COL_BLUE_LIGHT,249,"LAST RIDE   /   %u:%02u",s->ghost/60,s->ghost%60);
        unsigned max=s->ghost;
        if(w->total_planned_ms/1000>max) max=w->total_planned_ms/1000;
        fit_meter(c,x+18,y+45,235,7,(float)sec/max,COL_AQUA);
        int pos=x+18+235ULL*s->ghost/max;
        fill_rect(c,pos-2,y+38,4,21,COL_AMBER,255);
        label(c,x+17,y+65,16,COL_WHITE,234,"%u:%02u active",sec/60,sec%60);
    }
    bool offer=fit_offer(w,s);
    if(!w->is_paused && (offer || cool || s->prompt_until>sec || vm->now_ms<f->banner_until)) {
        char text[100];
        if(offer) snprintf(text,sizeof(text),"%s next   /   ZR for +5 or +10 min%s",w->phase_index+1<w->phase_count ? "Cooldown" : "Finish",
            w->settings.profile.enabled && !scan ? "    /    Right for pulse" : "");
        else if(vm->now_ms<f->banner_until) snprintf(text,sizeof(text),"%s",f->banner);
        else if(cool && s->before && s->after) snprintf(text,sizeof(text),"Main %u BPM    /    Cooldown %u BPM    /    Change %+d",s->before,s->after,s->after-s->before);
        else if(cool) snprintf(text,sizeof(text),"%s",w->settings.profile.enabled ?
                      (scan ? "Cooldown pulse check" : "Right to check pulse    /    Down to log effort") :
                      "How does this feel?    /    Down to log effort");
        else snprintf(text,sizeof(text),"How does this feel?    /    Down to log effort");
        fill_round_rect(c,333,21,614,36,17,COL_HEADER,251);
        center(c,640,30,18,offer ? COL_AMBER : COL_MINT,text);
    }
    if(cool) {
        float radius=38+8*sin_rad_ui((float)(w->total_active_ms%7000)*TWO_PI_UI/7000);
        draw_arc_aa(c,1126,378,radius,3,0,1,COL_MINT,202);
        draw_arc_aa(c,1126,378,radius+10,2,0,1,COL_MINT,92);
    }
    if(w->settings.profile.enabled && w->total_planned_ms) {
        uint64_t elapsed=w->total_planned_ms-workout_remaining_ms(w);
        for(uint64_t t=w->pulse.next_ms;t>=w->total_active_ms && t-w->total_active_ms<workout_remaining_ms(w);t+=60000) {
            int x=(int)((elapsed+t-w->total_active_ms)*1280/w->total_planned_ms);
            fill_circle_aa(c,x,6,2,COL_WHITE,192);
        }
    }
}
