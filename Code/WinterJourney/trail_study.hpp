// Included by the native release study, not the frame loop.
inline void checkVisitors(std::ostream& log){
    auto verify=[](bool pass,const char* why){if(!pass)throw std::runtime_error(why);};
    int streams=0;float maxStep=0;
    for(int plate:{2,4,23,26,29})for(auto species:{Story::Bears,Story::Deer,Story::Yeti}){
        if(plate==23&&species!=Story::Bears)continue;
        for(unsigned seed:{0u,1u,91u}){
            Scene s{species,plate,0,seed,lensFor(plate),true};
            std::vector<V> previous;std::vector<bool> middle;int count=0;
            for(int i=0;i<=int(trailSeconds*24);i++){
                s.time=i/24.;std::vector<Draw> d;wildlife(s,d);
                if(!i){count=int(d.size());middle.resize(count);previous.resize(count);}
                verify(int(d.size())==count&&count>0,"A visitor appeared or disappeared during its crossing");
                for(int k=0;k<count;k++){
                    const auto& a=d[k];verify(a.opacity==1,"Background wildlife was rendered translucent");
                    V foot=s.cam.project(a.pose.world);
                    if(i==0||i==int(trailSeconds*24)){
                        // Bound all skinned extremities, not just an offscreen root:
                        // every joint plus its padded local mesh extent must clear the frame.
                        for(int j=0;j<17;j++){
                            auto local=a.pose.bones[j](fauna::rigs[a.model][j]);
                            V center=a.pose.world+ry(a.pose.yaw)(local*a.scale);
                            for(float x:{-.54f,.54f})for(float z:{-.54f,.54f}){
                                float px=s.cam.project(center+V{x,0,z}*a.scale).x;
                                verify(foot.x<0?px<0:px>1280,"Visible guest geometry at lifetime boundary");
                            }
                        }
                    }
                    if(foot.x>=0&&foot.x<1280&&i){
                        maxStep=std::max(maxStep,len(a.pose.world-previous[k]));
                        if(foot.x>250&&foot.x<1000)middle[k]=true;
                    }
                    previous[k]=a.pose.world;
                }
            }
            verify(std::all_of(middle.begin(),middle.end(),[](bool b){return b;}),"Visitor never crossed into view");
            streams+=count;
        }
    }
    verify(maxStep<.16f,"A walking visitor teleported");
    JourneyClock q(43);q.now={{Story::Nativity,4,43},10,5};q.call(Story::Bears);
    verify(q.bearPending&&q.now.bearStart<0,"Manual bear call over Nativity");
    for(unsigned i=0;i<4096;i++){
        auto manger=visits({Story::Nativity,4,0,i,lensFor(4)}).cast;
        verify(manger!=Guest::Bears&&manger!=Guest::Deer,"Wild bear or reindeer at the Nativity");
        for(auto wildlifeStory:{Story::Bears,Story::Deer})for(int host:{2,26,29})
            verify(visits({wildlifeStory,host,0,i,lensFor(host)}).cast!=Guest::Nativity,"Nativity on a bear or deer card");
        if(visits({Story::Quiet,2,0,i,lensFor(2)}).cast==Guest::Nativity){
            q.now={{Story::Quiet,2,i},7,5};q.dispatchCalls();
            verify(q.bearPending&&q.now.bearStart<0,"Manual bear call over a background manger");
        }
    }
    log<<"Wildlife crossings: "<<streams<<" individual tracks at 24 Hz, every draw opaque; both ends outside frame. Maximum on-screen root step "<<maxStep<<" m. Manual/automatic Nativity exclusions passed.\n";
    int invitations=0;
    for(unsigned seed=0;seed<4096;seed++){
        Scene s{Story::Quiet,21,0,seed,lensFor(21)};
        bool invited=visits(s).owl;s.time=7.8;verify(invited==visits(s).owl,"Town owl rerolled during a visit");
        s.story=Story::Peek;verify(invited==visits(s).owl,"Peek/quiet town owl odds differ");
        invitations+=invited;
    }
    verify(invitations>930&&invitations<1120,"Town owl rate not approximately 1 in 4");
    Scene owl{Story::Owl,21,0,43,lensFor(21),true};auto pos=[&](float t){return owl.cam.project(fauna::townOwlPoint(owl,t));};
    float enter=fauna::townOrbitStart,loop=fauna::townOrbitPeriod;
    V entry=pos(0),start=pos(enter),q1=pos(enter+.25f*loop),q2=pos(enter+.5f*loop),q3=pos(enter+.75f*loop),end=pos(enter+loop),exit=pos(fauna::townFlightSeconds);
    verify(entry.x< -80&&exit.x>1360&&std::abs(start.x-end.x)<.01f&&q1.x>start.x+100&&q3.x<start.x-70&&q2.y<start.y-25&&q2.z<start.z-4,
           "The named-town owl must fly in, complete a banked circuit and clear the far edge");
    log<<"Roofline owl: "<<invitations<<"/4096 visit seeds; one full circuit, width "<<q1.x-q3.x<<" px, depth change "<<start.z-q2.z<<" m. No opacity envelope.\n";
    for(int plate:{1,2,12,14,19,20,21,22,23}){
        Scene s{Story::Owl,plate,0,43,lensFor(plate),plate!=14};
        auto point=[&](double t){s.time=t;std::vector<Draw> d;fauna::bird(s,d);return d.at(0).pose.world;};
        for(double t=.063;t<(plate==21?24.:15.);t+=.05){
            s.time=t;bool powered=fauna::owlArc(s).wing.beats>0;
            auto prev=point(t-.02),next=point(t+.02);
            float dy=next.y-prev.y,screen=s.cam.project(next).y-s.cam.project(prev).y;
            if(std::abs(dy)>.00001f)verify(powered?(dy>0&&screen<0):(dy<0&&screen>0),"Owl altitude or projected flight disagrees with wing phase");
        }
    }
    log<<"Owl flight: model altitude and screen altitude rose on wingbeats and fell during glides on all nine sampled host lenses.\n";
}
