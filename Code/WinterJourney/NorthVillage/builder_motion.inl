// Included inside snowyard. A fixed world-space footprint is both an ankle
// target and a boot heading: a child cannot swivel on a planted toe to turn.
constexpr float gameStart=55.f,passPeriod=4.4f;
inline float turn(float a,float b,float u){return a+std::remainder(b-a,2*pi)*u;}
inline float beat(float t,float a,float b,float c,float d){return cue(t,a,b)*(1-cue(t,c,d));}
inline town::Path mixPath(town::Path a,town::Path b,float u){return {mix(a.p,b.p,u),turn(a.yaw,b.yaw,u)};}
inline town::Path station(int w,int k,float t){
    auto p=piece(k,t);auto out=outside(w,k);auto grip=(palms(w,0,p,k)+palms(w,1,p,k))*.5f;
    // At ground level leave space for the knees and the bent trunk. The arm
    // reaches forward, not straight down between the knees as in a deep squat.
    float reach=mix(k>=4?.434f:k<2?.443f:.475f,k==3?.336f:.375f,cue(grip.y,.28f,.99f));
    V at=grip+out*reach;at.y=0;return {at,town::yawTo(out*-1)};
}
struct Pass{
    int n,from,hand;float phase,release,air,loft;bool caught,fresh;
    explicit Pass(float t){
        float u=std::max(0.f,t-gameStart);n=int(std::floor(u/passPeriod));phase=u-n*passPeriod;
        from=n&1;hand=((n+1)/2)&1;caught=n%3==2;fresh=n==0||n%3!=0;
        release=n%3==0?2.16f:n%3==1?2.35f:2.08f;
        air=n%3==0?.85f:n%3==1?.75f:.87f;loft=4.905f*air*air;
    }
    float scoop(float t,int w)const{
        if(w!=from||!fresh)return 0;float at=gameStart+n*passPeriod;
        return beat(t,at+(n?0.f:-.32f),at+.68f,at+.89f,at+1.62f);
    }
    float evade(int w)const{
        if(w==from||caught)return 0;float d=phase-release;
        return beat(d,-.58f,.54f,air+.12f,air+1.22f);
    }
    // Both miss lanes finish where the receiver used to be, on the inside of
    // their sidestep; the powder reads beside the boots, never on top of them.
    V landing()const{return from?V{-3.22f,.052f,.79f}:V{-1.31f,.052f,1.03f};}
};
inline town::Path court(int w,float t){
    Pass g(t);float v=g.phase;float direction=w?1.f:-1.f;
    float side=(g.n&2)?-1.f:1.f,move=beat(v,.03f,.75f,3.46f,4.36f);
    V p={w?-1.05f:-3.36f,0,w?1.04f:.72f};
    p.z+=side*move*(w==g.from?.10f:g.caught?.20f:.045f);p.x+=direction*.055f*move;
    float dodge=g.evade(w);
    p.x+=direction*(w?.42f:.49f)*dodge;p.z-=(w?.47f:.44f)*dodge;
    return {p,town::yawTo(V{-direction*2.31f,0,-direction*.32f})+direction*.30f*dodge};
}
inline town::Path path(int w,float t,V origin){
    if(t>=gameStart){auto p=court(w,t);p.p=p.p+origin;return p;}
    float side=w?1.f:-1.f;
    float u=w?cue(t,18.60f,23.92f):cue(t,9.7f,15.4f),v=w?cue(t,31.94f,35.04f):cue(t,27.7f,34.8f);
    auto p=v==1?station(w,w?4:5,t):u==1?station(w,w?3:2,t):station(w,w?1:0,t);
    auto visit=[&](town::Path dest,float f,float bow){
        V d=dest.p-p.p;d.x+=side*bow*pi*std::cos(pi*f);
        float facing=turn(p.yaw,town::yawTo(d),cue(f,0,.24f));facing=turn(facing,dest.yaw,cue(f,.76f,1));
        p=mixPath(p,dest,f);p.p.x+=side*bow*std::sin(pi*f);p.yaw=facing;
    };
    if(u>0&&u<1)visit(station(w,w?3:2,t),u,.55f);
    // Release the hat, then walk around its pickup pocket to the downstage
    // end of the twig. The other builder gets there earlier and waits.
    if(v>0&&v<1)visit(station(w,w?4:5,t),v,.43f);
    town::Path look{{side*.84f,0,.51f},town::yawTo({-side*.84f,0,-.51f})};
    p=mixPath(p,look,cue(t,41.15f,43.05f));
    if(t>46.8f){
        auto finish=court(w,gameStart);
        V corner=w?V{.72f,0,1.07f}:V{-1.53f,0,.73f};
        auto walking=[&](V a,V b){return town::yawTo(b-a);};
        p.yaw=turn(p.yaw,walking(look.p,corner),cue(t,46.8f,47.8f));
        p.p=mix(p.p,corner,cue(t,47.5f,49.5f));
        p.yaw=turn(p.yaw,walking(corner,finish.p),cue(t,49.f,50.1f));
        p.p=mix(p.p,finish.p,cue(t,49.55f,53.35f));
        p.yaw=turn(p.yaw,finish.yaw,cue(t,53.f,54.8f));
    }
    return {origin+p.p,p.yaw};
}
struct Shoe {V at;float yaw,u;};
inline Shoe shoe(int w,int foot,float t,V origin){
    // Keep an unbroken foot phase through the faster defensive shuffle. Map
    // each strike back to seconds before consulting the seekable court route.
    float period=w?.84f:.88f,shuffle=w?.49f:.52f,pivot=gameStart/period;
    float cycles=t<=gameStart?t/period:pivot+(t-gameStart)/shuffle;
    float u=cycles+.5f*foot+.17f*w;u-=std::floor(u);
    auto seconds=[&](float step){return step<pivot?step*period:gameStart+(step-pivot)*shuffle;};
    auto stamp=[&](float step){
        float tm=seconds(step);
        auto p=path(w,tm,origin);float s=foot?-1.f:1.f;
        Rot turn=ry(p.yaw);V axis=turn.x*s;
        float lateral=std::max({0.f,dot(path(w,seconds(step-.5f),origin).p-p.p,axis),dot(path(w,seconds(step+.5f),origin).p-p.p,axis)});
        p.p=p.p+axis*((w?.163f:.144f)+.66f*lateral)+turn.z*(s*(w?-.052f:.050f));return p;};
    float strike=cycles+(.30f-u);auto a=stamp(strike),b=stamp(strike+1);
    float v=sat((u-.60f)/.40f),arc=std::sin(pi*v);auto p=mixPath(a,b,ease(v));
    p.p.y+=std::min(.056f,.23f*len(b.p-a.p))*arc*arc;return {p.p,p.yaw,u};
}
inline void gameHands(town::Rig& r,int w,float t){
    Pass g(t);int nextHand=((g.n+2)/2)&1;bool attack=g.from==w;
    // Only a catch carries over. After a miss the new thrower starts empty.
    float u=g.phase,d=u-g.release,arrival=g.release+g.air;
    for(int h=0;h<2;h++){
        float sign=h?-1.f:1.f;V sh=r.shoulder(h),idle=sh+V{sign*.085f,-.265f,.11f};
        V carry=sh+V{-sign*.015f,-.13f,.20f},hand=idle;
        if(attack&&h==g.hand){
            hand=mix(g.fresh?mix(idle,carry,cue(u,.69f,1.32f)):carry,sh+V{sign*.10f,-.25f,-.10f},cue(d,-.82f,-.33f));
            hand=mix(hand,sh+V{-sign*.015f,.075f,.315f},cue(d,-.32f,.11f));
            hand=mix(hand,idle,cue(d,.16f,.72f));
            hand=mix(hand,{sh.x,.052f,.32f},g.scoop(t,w));
        }else if(!attack){
            if(g.caught){
                V receive=sh+V{-sign*.055f,.090f,.26f};
                hand=mix(hand,receive,beat(u,g.release-.15f,arrival-.18f,arrival,arrival+.45f)*(h==nextHand?1.f:.64f));
                if(h==nextHand)hand=mix(hand,carry,cue(u,arrival,arrival+.40f));
            }else hand=mix(hand,sh+V{sign*(w?.16f:.22f),w?.10f:.06f,.12f},g.evade(w));
        }else hand=mix(hand,sh+V{sign*.14f,-.13f,.16f},beat(d,-.65f,-.28f,.12f,.62f));
        r.palm(h,hand);
    }
}
inline town::Rig builder(int w,float t,V origin){
    auto p=path(w,t,origin);town::Rig r(w,p.p,p.yaw);auto task=job(w,t);auto item=piece(task.k,t);
    auto a=shoe(w,0,t,origin),b=shoe(w,1,t,origin);
    auto& j=town::joints[w];auto& bones=r.pose.bones;V hip=(j[3]+j[9])*.5f;
    V target=(palms(w,0,item,task.k)+palms(w,1,item,task.k))*.5f;
    float effort=task.grip,low=1-cue(target.y,.19f,.89f);
    float gather=t>=gameStart-.32f?Pass(t).scoop(t,w):0.f;
    float speed=sat(len(path(w,t+.025f,origin).p-path(w,t-.025f,origin).p)/.020f);
    float support=std::cos(2*pi*(a.u-.30f))*speed; // positive means left carries the weight
    float lean=.055f+effort*(.11f+1.02f*low)+1.08f*gather+.045f*speed;
    float sit=.027f+effort*(.036f+(w?.19f:.17f)*low)+(w?.397f:.339f)*gather;
    sit-=.044f*effort*cue(target.y,.88f,1.14f);
    if(effort>.001f){
        float desired=target.y+(task.k<2?mix(.24f,.285f,cue(target.y,.25f,.42f)):task.k>=4?.145f:.20f)-(j[6].y-hip.y)*std::cos(lean);
        sit=std::max(sit,(hip.y-desired)*effort);
    }
    float twist=0;
    if(t>=gameStart){Pass g(t);float d=g.phase-g.release,arrivalAge=d-g.air;
        if(w==g.from){
            float turnSide=g.hand?-1.f:1.f,wind=beat(d,-.83f,-.37f,-.29f,.08f),send=beat(d,-.25f,.10f,.18f,.72f);
            twist=turnSide*(.26f*wind-.22f*send);lean+=.095f*send;sit+=.06f*wind;
        }else if(g.caught){float give=beat(arrivalAge,-.42f,-.09f,.10f,.49f);sit+=.073f*give;lean+=.085f*give;}
        else {float dodge=g.evade(w);sit+=(w?.18f:.255f)*dodge;lean+=(w?.30f:.43f)*dodge;twist+=(w?-.34f:.28f)*dodge;}
    }
    V root={(t>=gameStart?.026f:.040f)*support,hip.y-sit+.008f*speed*support*support,-.065f*low*effort};
    Rot pelvis=ry(.27f*twist)*rz(-.039f*support)*rx(.74f*lean),trunk=ry(twist)*rz(-.030f*support)*rx(lean);
    if(effort>0){
        // Intersect the two measured shoulder-to-mitten reach intervals; a
        // low hand on an inclined twig, not the midpoint, limits the squat.
        float lo=-5,hi=5;
        for(int h=0;h<2;h++){
            int f=6+h*6;V sh=pelvis(j[1]-hip)+trunk(j[f]-j[1]);
            V goal=r.local(origin+palms(w,h,item,task.k));
            float arm=len(j[f+1]-j[f])+len(j[f+2]-j[f+1])+.034f*j[2].y-.002f;
            float x=goal.x-root.x-sh.x,z=goal.z-root.z-sh.z;
            float dy=std::sqrt(std::max(.00001f,arm*arm-x*x-z*z));
            lo=std::max(lo,goal.y-sh.y-dy);hi=std::min(hi,goal.y-sh.y+dy);
        }
        root.y=mix(root.y,std::max(lo,std::min(hi,root.y)),effort);
    }
    Shoe feet[]={a,b};V ankle[2];
    for(int h=0;h<2;h++){
        int f=3+6*h;Rot foot=ry(feet[h].yaw-p.yaw);
        ankle[h]=r.local(feet[h].at)-foot(j[17+h]-j[f+2]);V d=pelvis(j[f]-hip);
        float leg=(len(j[f+1]-j[f])+len(j[f+2]-j[f+1]))*.992f;
        float x=root.x+d.x-ankle[h].x,z=root.z+d.z-ankle[h].z;
        root.y=std::min(root.y,ankle[h].y-d.y+std::sqrt(std::max(.0001f,leg*leg-x*x-z*z)));
    }
    bones[0]=attach(hip,root,pelvis);
    // Hinge through the waist, not through the neck. Chest and head share the
    // same animated neck socket even at maximum reach toward the snow.
    bones[1]=attach(j[1],bones[0](j[1]),trunk);
    V neck=j[2]+V{0,-.04f,0};float admire=beat(t,41.6f,43.1f,46.8f,47.7f);
    float nod=.05f+effort*(.22f+.54f*low)-.15f*admire+.025f*std::sin(t*2.1f)*admire+.45f*gather;
    bones[2]=attach(neck,bones[1](neck),rx(mix(nod,lean,.46f)));
    for(int k:{15,16})bones[k]=attach(j[k],bones[1](j[k]),trunk);
    for(int h=0;h<2;h++){
        int f=3+6*h;float side=h?-1.f:1.f;
        r.chain(f,bones[0](j[f]),ankle[h],{side*(.16f+.28f*low*effort),0,1},false);
        bones[f+2]=attach(j[f+2],bones[f+1](j[f+2]),ry(feet[h].yaw-p.yaw));
        r.soles[h]=r.world(bones[f+2](j[17+h]));
        V neutral=r.walkHand(h,town::walkBeat(t,w?.84f:.88f,speed));
        auto goal=mix(neutral,r.local(origin+palms(w,h,item,task.k)),effort);
        if(task.k>=4&&effort>0)r.tip[h]=r.world(r.chain(6+6*h,r.shoulder(h),goal,mix(V{side*.63f,-.86f,-.44f},V{side*.74f,-.26f,-.93f},effort),true));
        else r.palm(h,goal);
    }
    if(t>=gameStart-.65f){
        V prior[]={r.tip[0],r.tip[1]};gameHands(r,w,t);
        float enter=cue(t,gameStart-.65f,gameStart);
        for(int h=0;h<2;h++)r.palm(h,r.local(mix(prior[h],r.tip[h],enter)));
    }
    return r;
}
inline void passBall(float t,V origin,const town::Rig& a,const town::Rig& b,std::vector<Draw>& out){
    Pass g(t);float age=g.phase-g.release;
    float scale=.82f*(g.fresh?cue(g.phase,.68f,.89f):1.f);if(scale<=0)return;
    int recv=((g.n+2)/2)&1;V at;
    if(age<0)at=(g.from?b:a).tip[g.hand];
    else if(age>=g.air){
        if(!g.caught){
            float u=(age-g.air)/.57f;
            if(u<1){V snow=origin+g.landing();snow.y=0;
                auto& puff=town::prop(out,18,snow,mix(.30f,1.14f,ease(u)),float(g.n%11)*.61f);
                puff.opacity=.94f*(1-cue(u,.20f,1));puff.shadow=false;}
            return;
        }
        at=(g.from?a:b).tip[recv];
    }
    else {
        float release=gameStart+g.n*passPeriod+g.release,v=age/g.air;
        V start=builder(g.from,release,origin).tip[g.hand];
        V end=g.caught?builder(1-g.from,release+g.air,origin).tip[recv]:origin+g.landing();
        at=mix(start,end,v)+V{0,g.loft*v*(1-v),0};
    }
    town::prop(out,9,at,scale);
}
