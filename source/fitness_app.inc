// App-side routing for the dashboard and the in-ride sheet.
static bool journal_write(App *a,uint64_t now) {
    Fitness *f=&a->fit;
    f->revision++;
    if(f->locked || !fit_save(&f->book,&a->book_io)) {
        f->dirty=!f->locked;
        f->retry_at=now+10000;
        app_set_toast(a,now,f->locked ? "Journal is read only. Check fitness.bin." : "Journal not saved. Check SD card.");
        return false;
    }
    f->dirty=false;
    return true;
}

static void dashboard_tab(App *a,int tab) {
    Fitness *f=&a->fit;
    f->tab=(tab+FIT_TAB_COUNT)%FIT_TAB_COUNT;
    f->row=0;
    f->day=f->today;
    f->repeat_dir=a->repeat_dir=0;
    a->setup_focus=SETUP_FOCUS_START;
    f->revision++;
}

static void edit_day(App *a,int day,bool weigh) {
    Fitness *f=&a->fit;
    const FitDay *d=fit_find(&f->book,day);
    f->draft=d ? *d : (FitDay){.day=day};
    f->modal=DAY_EDITOR;
    f->field=day>f->today || (f->book.flags&HIDE_KG) ? 1 : 0;
    if(weigh && !f->field && !f->draft.kg10) {
        f->draft.kg10=fit_weight(&f->book,day);
        if(!f->draft.kg10) f->draft.kg10=a->workout.settings.profile.kg*10;
    }
}

static void adjust_journal(App *a,int delta) {
    Fitness *f=&a->fit;
    uint16_t *weight=f->modal==WEIGHT_TARGET ? &f->value : &f->draft.kg10;
    if(f->field==0) {
        if(!*weight) {
            *weight=fit_weight(&f->book,f->draft.day);
            if(!*weight) *weight=a->workout.settings.profile.kg*10;
            if(!*weight) *weight=700;
        } else adjust_u16_clamped(weight,delta,300,3000);
    } else if(f->field==1) {
        adjust_u16_clamped(&f->draft.plan,delta*5,0,360);
        f->draft.rest=0;
    } else if(f->field==2) {
        f->draft.rest=!f->draft.rest;
        if(f->draft.rest) f->draft.plan=0;
    }
    f->revision++;
}

static void journal_input(App *a,u64 k,uint64_t now,int vertical,int horizontal) {
    Fitness *f=&a->fit;
    bool goal=f->modal==WEIGHT_TARGET;
    int first=goal ? 0 : (f->draft.day>f->today || (f->book.flags&HIDE_KG)) ? 1 : 0;
    f->repeat_dir=0;
    if(vertical && !goal) f->field=first+(f->field-first+vertical+5-first)%(5-first);
    if(horizontal && f->field<3) {
        adjust_journal(a,horizontal);
        if(f->field!=2) { f->repeat_dir=horizontal; f->repeat_at=now+320; f->repeats=0; }
    }
    if(k&HidNpadButton_X) {
        if(goal) f->value=0;
        else if(f->field==0) f->draft.kg10=0;
        else if(f->field==1) f->draft.plan=0;
        else if(f->field==3) memset(f->draft.note,0,sizeof(f->draft.note));
    }
    if((k&HidNpadButton_A) && f->field==3) {
        char text[80]={0};
        if(prompt_event_keyboard("Day note",f->draft.note,text,sizeof(text)))
            memcpy(f->draft.note,text,sizeof(text));
        return;
    }
    if((k&HidNpadButton_A) && f->field==2) { adjust_journal(a,1); return; }
    if(!(k&(HidNpadButton_A|HidNpadButton_ZR))) return;
    if(f->locked) { app_set_toast(a,now,"Journal is read only"); return; }
    if(goal) f->book.goal=f->value;
    else {
        FitDay *d=fit_day(&f->book,f->draft.day,true);
        if(!d) { app_set_toast(a,now,"Journal full"); return; }
        *d=f->draft;
    }
    f->modal=NONE_OPEN;
    f->repeat_dir=0;
    if(journal_write(a,now)) app_set_toast(a,now,goal ? "Weight goal saved" : "Day saved");
}

static void ride_sheet(App *a,u64 k,int v,int h,uint64_t now,uint64_t epoch) {
    Fitness *f=&a->fit;
    FitSession *s=&f->session;
    WorkoutState *w=&a->workout;
    if(f->modal==RIDE_TOOLS) {
        f->choice=(f->choice+v+7)%7;
        if(!(k&HidNpadButton_A)) return;
        int action=f->choice;
        f->modal=NONE_OPEN;
        switch(action) {
            case 0: f->minimal=!f->minimal; break;
            case 1: app_handle_touch_hit(a,UI_HIT_RIDE_PULSE,0,now,epoch); break;
            case 2: f->modal=RATE_RIDE; f->choice=2; break;
            case 3: app_handle_touch_hit(a,UI_HIT_TRACKER_MUTE,0,now,epoch); break;
            case 4: app_handle_touch_hit(a,UI_HIT_TRACKER_UNDO_SKIP,0,now,epoch); break;
            default:
                if(fit_extend(w,s,action==5 ? 5 : 10)) {
                    f->next_save=0;
                    app_set_toast(a,now,"Extra time added");
                } else app_set_toast(a,now,"Available in the last 30 seconds of the main ride");
        }
        return;
    }
    f->choice=(f->choice+h+v+5)%5;
    if(!(k&HidNpadButton_A)) return;
    if(f->modal==RATE_RIDE) {
        if(s->checks==FIT_CHECKS) {
            memmove(s->effort,s->effort+1,(FIT_CHECKS-1)*sizeof(FitPoint));
            s->checks--;
        }
        s->effort[s->checks++]=(FitPoint){w->total_active_ms/1000,f->choice+1};
        s->prompt_until=0;
        f->next_save=0;
        app_set_toast(a,now,"Effort saved");
    } else if(w->total_active_ms>=5000 && !f->locked) {
        FitDay *d=fit_day(&f->book,f->day,false);
        if(d) {
            d->mood=f->choice+1;
            f->book.feedback[f->book.imported%WORKOUT_MAX_HISTORY].mood=d->mood;
            if(journal_write(a,now)) app_set_toast(a,now,"Mood saved");
        }
    } else app_set_toast(a,now,"No saved ride for this check-in");
    f->modal=NONE_OPEN;
}

static bool fitness_input(App *a,u64 k,uint64_t now,uint64_t epoch) {
    Fitness *f=&a->fit;
    WorkoutState *w=&a->workout;
    int v=k&HidNpadButton_AnyUp ? -1 : k&HidNpadButton_AnyDown ? 1 : 0;
    int h=k&HidNpadButton_AnyLeft ? -1 : k&HidNpadButton_AnyRight ? 1 : 0;
    f->revision++;
    if(f->modal==RESUME_RIDE) {
        if(k&HidNpadButton_B) f->discard=!f->discard;
        if(k&HidNpadButton_A) {
            if(f->discard) {
                if(!fit_forget(&a->resume_io)) { app_set_toast(a,now,"Could not discard ride"); return true; }
            } else if(fit_resume(w,&f->session,&f->saved,now)) {
                f->live=true;
                f->tab=FIT_RIDE;
                app_set_toast(a,now,"Recovered paused ride. Press A to resume.");
            } else return true;
            f->modal=NONE_OPEN;
        }
        return true;
    }
    if(f->modal) {
        if(k&HidNpadButton_B) { f->modal=NONE_OPEN; f->repeat_dir=0; }
        else if(f->modal==DAY_EDITOR || f->modal==WEIGHT_TARGET) journal_input(a,k,now,v,h);
        else ride_sheet(a,k,v,h,now,epoch);
        return true;
    }
    if(w->screen==SCREEN_SUMMARY) {
        if(f->retry_history) { app_set_toast(a,now,"Waiting for ride save. Check SD card."); return true; }
        if(k&HidNpadButton_X) { f->modal=REFLECT; f->choice=2; return true; }
        if(k&HidNpadButton_B) { workout_return_to_setup(w); dashboard_tab(a,FIT_TODAY); return true; }
    }
    if(w->screen==SCREEN_TRACKER && !w->is_event_active) {
        if(k&HidNpadButton_ZR) { f->modal=RIDE_TOOLS; f->choice=0; return true; }
        if(v<0) { f->minimal=!f->minimal; return true; }
        if(v>0) { f->modal=RATE_RIDE; f->choice=2; return true; }
        if(h>0) return app_handle_touch_hit(a,UI_HIT_RIDE_PULSE,0,now,epoch);
        if(h<0) {
            const WorkoutPhase *p=workout_current_phase(w);
            if(!w->can_undo_skip && p && p->type==PHASE_COOLDOWN) {
                f->session.cool_step=(f->session.cool_step+1)%3;
                return true;
            }
            return app_handle_touch_hit(a,UI_HIT_TRACKER_UNDO_SKIP,0,now,epoch);
        }
    }
    if(w->screen!=SCREEN_SETUP || a->hist_modal!=HIST_MODAL_NONE) return false;
    if(k&(HidNpadButton_L|HidNpadButton_R|HidNpadButton_B)) {
        dashboard_tab(a,k&HidNpadButton_B ? FIT_TODAY : f->tab+(k&HidNpadButton_R ? 1 : -1));
        return true;
    }
    if(f->tab==FIT_RIDE) return false;
    if(f->tab==FIT_TODAY) {
        f->row=(f->row+v+4)%4;
        if((k&HidNpadButton_ZR) || ((k&HidNpadButton_A) && !f->row)) {
            const FitDay *d=fit_find(&f->book,f->today);
            if(d && d->plan) w->settings.main_min=d->plan;
            f->tab=FIT_RIDE;
            start_ride_action(a,now);
        } else if((k&HidNpadButton_X) || ((k&HidNpadButton_A) && f->row==1))
            edit_day(a,f->today,true);
        else if((k&HidNpadButton_Y) || ((k&HidNpadButton_A) && f->row==2))
            edit_day(a,f->today+1,false);
        else if(k&HidNpadButton_A) open_history_screen(a,epoch);
    } else if(f->tab==FIT_CALENDAR) {
        f->day+=h+v*7;
        if(k&(HidNpadButton_X|HidNpadButton_Y)) {
            ActivityDate d=activity_date_from_days(f->day);
            activity_step_month(&d.year,&d.month,k&HidNpadButton_X ? -1 : 1);
            unsigned max=activity_days_in_month(d.year,d.month);
            if(d.day>max) d.day=max;
            f->day=activity_date_to_days(d);
        }
        if(f->day<0) f->day=0;
        if(f->day>47481) f->day=47481;
        if(k&HidNpadButton_A) edit_day(a,f->day,false);
        if(k&HidNpadButton_ZR) {
            open_history_screen(a,epoch);
            a->history_view=HIST_VIEW_MONTH;
            a->selected_date=activity_date_from_days(f->day);
            a->activity_year=a->selected_date.year;
            a->activity_month=a->selected_date.month;
            open_day_detail_modal(a,a->selected_date);
        }
    } else if(f->tab==FIT_PROGRESS) {
        f->report=(f->report+v+FIT_REPORTS)%FIT_REPORTS;
        if(k&HidNpadButton_A) f->report=(f->report+1)%FIT_REPORTS;
        if(f->report==FIT_TREND) f->range=(f->range+h+4)%4;
        if(f->report==FIT_MONTH && h) {
            uint16_t yr=f->year;
            uint8_t mo=f->month;
            activity_step_month(&yr,&mo,h);
            f->year=yr; f->month=mo;
        }
        if(f->report==FIT_YEAR && f->year+h>=1970 && f->year+h<=2099) f->year+=h;
    } else {
        f->row=(f->row+v+6)%6;
        if(k&HidNpadButton_A) switch(f->row) {
            case 0: open_heartbeat(a); break;
            case 1: open_goals_modal(a); break;
            case 2:
                if(f->book.flags&HIDE_KG) { app_set_toast(a,now,"Show weight to set a goal"); break; }
                f->modal=WEIGHT_TARGET; f->field=0; f->draft.day=f->today;
                f->value=f->book.goal ? f->book.goal : fit_weight(&f->book,f->today);
                break;
            default:
                if(!f->locked) { f->book.flags^=1u<<(f->row-3); journal_write(a,now); }
        }
    }
    return true;
}

static void fitness_tick(App *a,uint64_t now,uint64_t epoch,bool focus) {
    Fitness *f=&a->fit;
    WorkoutState *w=&a->workout;
    int today=activity_date_to_days(activity_date_from_epoch(epoch));
    if(f->today!=today) { f->today=today; ++f->revision; }
    if(w->is_running) {
        if(w->is_event_active || !focus) f->modal=NONE_OPEN;
        if(fit_notify(f,w,now)) pulse_sound(w,WORKOUT_CUE_EVENT_CHIME,now);
        if(now>=f->next_save) {
            if(!fit_checkpoint(w,&f->session,epoch,&a->resume_io)) app_set_toast(a,now,"Recovery unavailable. Check SD card.");
            f->next_save=now+15000;
        }
    } else if(f->live) {
        f->live=false;
        f->modal=NONE_OPEN;
        f->finish_ms=now;
        f->day=today;
        f->revision++;
        if(!w->history_dirty) fit_forget(&a->resume_io);
    }
    if(w->history_dirty && (!f->retry_history || now>=f->retry_at)) {
        if(!storage_history_save(&w->history,&a->history_io)) {
            f->retry_history=true;
            f->retry_at=now+5000;
            app_set_toast(a,now,"Ride save failed. Retrying.");
            return;
        }
        w->history_dirty=f->retry_history=false;
        if(!w->history.count) memset(f->book.feedback,0,sizeof(f->book.feedback));
        if(!fit_sync(&f->book,&w->history)) app_set_toast(a,now,"Journal full");
        if(w->history.count && w->screen==SCREEN_SUMMARY) {
            FitDay *d=fit_day(&f->book,f->day,false);
            FitSession *s=&f->session;
            if(d) {
                d->mood=0;
                d->effort=s->checks ? s->effort[s->checks-1].value : 0;
            }
            unsigned i=f->book.imported%WORKOUT_MAX_HISTORY;
            f->book.feedback[i].number=f->book.imported;
            f->book.feedback[i].day=f->day;
            f->book.feedback[i].seconds=w->total_active_ms/1000;
            f->book.feedback[i].before=s->before;
            f->book.feedback[i].after=s->after;
            f->book.feedback[i].checks=s->checks;
            f->book.feedback[i].mood=0;
            memcpy(f->book.feedback[i].effort,s->effort,sizeof(s->effort));
        }
        journal_write(a,now);
        fit_forget(&a->resume_io);
    }
    if(f->dirty && now>=f->retry_at) journal_write(a,now);
}

static bool fitness_touch(App *a,int x,int y,uint64_t now,uint64_t epoch) {
    Fitness *f=&a->fit;
    WorkoutState *w=&a->workout;
    u64 key=0;
    if(f->modal) {
        if(y>=590) key=x<640 ? HidNpadButton_B : HidNpadButton_A;
        else if(f->modal==RIDE_TOOLS && y>=156 && y<576) {
            f->choice=(y-156)/60; key=HidNpadButton_A;
        } else if((f->modal==DAY_EDITOR || f->modal==WEIGHT_TARGET) && y>=195 && y<545) {
            int field=(y-195)/70;
            if((f->modal==WEIGHT_TARGET && field) || (f->modal==DAY_EDITOR && !field &&
               (f->draft.day>f->today || (f->book.flags&HIDE_KG)))) return true;
            f->field=field;
            key=field>=2 ? HidNpadButton_A : x<520 ? HidNpadButton_Left : x>770 ? HidNpadButton_Right : 0;
        } else if((f->modal==REFLECT || f->modal==RATE_RIDE) && y>=290 && y<440 && x>=290 && x<990) {
            f->choice=(x-290)/140;
            f->revision++;
        }
    } else if(w->screen==SCREEN_SETUP && a->hist_modal==HIST_MODAL_NONE) {
        if(y<58 && x>=200 && x<1100) { dashboard_tab(a,(x-200)/180); return true; }
        if(f->tab==FIT_RIDE) return false;
        if(f->tab==FIT_TODAY && x>=794 && y>=188 && y<552) {
            f->row=(y-188)/91; key=HidNpadButton_A;
        } else if(f->tab==FIT_PROFILE && y>=154 && y<610) {
            f->row=(y-154)/76; key=HidNpadButton_A;
        } else if(f->tab==FIT_CALENDAR) {
            if(y>=192 && y<624 && x>=56 && x<868) {
                ActivityDate d=activity_date_from_days(f->day);
                d.day=1;
                int next=activity_date_to_days(d)-activity_day_of_week(d)+(y-192)/72*7+(x-56)/116;
                if(next>=0 && next<=47481) { f->day=next; f->revision++; }
            } else if(x>=886 && y>=475) key=y<549 ? HidNpadButton_A : HidNpadButton_ZR;
            else if(y<150) key=x<430 ? HidNpadButton_X : HidNpadButton_Y;
        } else if(f->tab==FIT_PROGRESS) {
            if(y<145 && x>=48 && x<1232) { f->report=(x-48)/296; ++f->revision; }
            else key=x<640 ? HidNpadButton_Left : HidNpadButton_Right;
        }
    } else if(w->screen==SCREEN_TRACKER && !w->is_event_active && f->minimal && !a->camera.running &&
              !w->end_confirm_pending && !w->skip_confirm_pending) {
        key=y>=650 && x>800 ? HidNpadButton_ZR : HidNpadButton_AnyUp;
    } else if(w->screen==SCREEN_TRACKER && !w->is_event_active && y>=660 && x>=800) key=HidNpadButton_ZR;
    else if(w->screen==SCREEN_SUMMARY && y>=660) {
        if(x<172) return app_handle_touch_hit(a,UI_HIT_SUMMARY_NEW_RIDE,0,now,epoch);
        key=x<306 ? HidNpadButton_B : HidNpadButton_X;
    }
    else return false;
    if(key) fitness_input(a,key,now,epoch);
    return true;
}
