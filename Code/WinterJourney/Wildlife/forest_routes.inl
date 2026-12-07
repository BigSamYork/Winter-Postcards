// The two Cathedral props are solid only on their finite, yawed picture
// planes. Use those planes' own tangents; a constant world-Z offset is not
// a near/far lane when the east tree faces obliquely toward the lens.
inline V treeFloor(const PhotoTree& t,float sideways,float depth){
    return t.pose.world+ry(t.pose.yaw)({sideways,0,depth});
}
inline Mark placingRoute(const Camera& cam,double time){
    auto east=cathedralTree(cam,0),west=cathedralTree(cam,1);
    V first=treeFloor(east,-.30f,-.765f),second=treeFloor(west,.71f,.685f);
    V entry=treeFloor(east,3.8f,-1.05f),turnOut=treeFloor(east,2.12f,-.89f);
    V nearEdge{5.35f,0,-6.23f},apron{1.18f,0,-6.97f};
    struct Cue{float t;V p;float yaw;};
    float towardWest=east.pose.yaw-pi*.5f;
    Cue marks[]={{0,entry,towardWest},{6.7f,treeFloor(east,-.28f,-.87f),towardWest},{8,first,east.pose.yaw-.54f},
        {12.1f,first,east.pose.yaw-.54f},{13.1f,treeFloor(east,-.28f,-.88f),1.13f},
        {14.95f,turnOut,.77f},{16.85f,nearEdge,-1.61f},
        {21.8f,second,-.84f},{26.8f,second,-.84f},
        {28.5f,treeFloor(west,.78f,1.35f),1.23f},
        {31.3f,apron,1.46f},{40,nearEdge,1.43f}};
    size_t i=1;while(i+1<std::size(marks)&&time>marks[i].t)++i;
    auto a=marks[i-1],b=marks[i];float f=ease(float((time-a.t)/(b.t-a.t)));
    return {mix(a.p,b.p,f),a.yaw+std::remainder(b.yaw-a.yaw,2*pi)*f};
}
inline Mark forestCrossing(const Scene&s,const Actor&a,float u){
    if(s.plate==4){
        auto tree=cathedralTree(s.cam,0);
        float stagger=a.ordinal==1?-.10f:a.ordinal==2?.10f:0;
        float back=-.98f+stagger,front=.75f+stagger,r=(front-back)*.5f;
        constexpr float edge=4.35f,pivot=-2.62f;
        float straight=edge-pivot,dist=u*(2*straight+pi*r);
        float x=edge-dist,z=back,turn=0;
        if(dist>straight){
            turn=std::min(pi,(dist-straight)/r);
            x=pivot-r*std::sin(turn)+std::max(0.f,dist-straight-pi*r);
            z=back+r*(1-std::cos(turn));
        }
        return {treeFloor(tree,x,z),tree.pose.yaw-pi*.5f+turn};
    }
    float side=s.seed&1?1.f:-1.f;
    auto path=[&](float v){
        float x=640+side*(2*v-1)*1060;
        float row;
        if(s.plate==2){
            // Both prints of the cabin have an immovable photographed stump.
            auto tree=cabinTree(s.cam);
            float along=(x-731)*(-tree.pose.world.z/s.cam.focal);
            float q=(x-449.f)/107.f,detour=std::exp(-q*q);
            V p=treeFloor(tree,along,((s.seed&2)?.65f:-.75f)+.10f*detour);
            float outside=ease((std::abs(x-731)-195.f)/180.f);
            float px=s.cam.project(p).x;
            // Give the adult's antlers room to clear the edge before the visit starts.
            float pad=75.f*ease(std::max(-px,px-1280.f)/180.f);
            return mix(p,s.cam.ground(px+(px<0?-pad:pad),577.f+11*detour),outside);
        }else{
            // Both prints of this meadow are callable. A distant lane is
            // safe for either pair even when the host moved them for a rally.
            row=435.f+4.f*std::sin(v*pi);
        }
        row+=a.ordinal==1?-3.f:a.ordinal==2?3.f:0.f;
        return s.cam.ground(x,row);
    };
    auto p=path(u),d=path(u+.0003f)-path(u-.0003f);
    return {p,std::atan2(d.x,d.z)};
}
inline Mark forestLoop(const Scene&s,const Actor&a,double angle){
    auto path=[&](double th){
        // A long circuit round BOTH trees. Change depth around the open
        // outer ends, rather than threading a torso through the east card.
        float sn=float(std::sin(th)),cs=float(std::cos(th));
        float x=653+527*sn;
        float row=mix(448.f,575.f,ease((cs+.39f)/.78f));
        row+=a.ordinal==1?-4.f:a.ordinal==2?3.f:0;
        return s.cam.ground(x,row);
    };
    auto p=path(angle),d=path(angle+.001)-path(angle-.001);
    // At the outermost marks the path moves in Z, not in place.
    return {p,std::atan2(d.x,d.z)};
}
