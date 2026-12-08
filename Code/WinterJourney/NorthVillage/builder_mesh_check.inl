// Native proof only. Work on the actual indexed packed triangles. AABB bounds
// only reject distant pairs; close pairs use all vertex/face and edge pairs.
struct Vertex {V p,n;float uv[2],w[4];uint8_t b[4];};
static_assert(sizeof(Vertex)==52);
struct Bounds{
    V lo{1e8f,1e8f,1e8f},hi{-1e8f,-1e8f,-1e8f};
    void add(V p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    float gap(Bounds b)const{
        auto d=[](float a,float b,float c,float e){return std::max({0.f,a-e,c-b});};
        V v={d(lo.x,hi.x,b.lo.x,b.hi.x),d(lo.y,hi.y,b.lo.y,b.hi.y),d(lo.z,hi.z,b.lo.z,b.hi.z)};
        return dot(v,v);
    }
};
struct Tri {int a,b,c;};
struct Mesh {std::vector<Vertex> verts;std::vector<Tri> faces[19];};
inline std::array<Mesh,4> readMeshes(){
    std::ifstream f("..\\Cast\\Build\\cast.pak",std::ios::binary);f.exceptions(std::ios::failbit|std::ios::badbit);
    auto rd=[&](auto* p,size_t n){f.read((char*)p,n*sizeof(*p));};auto u=[&](){unsigned i;rd(&i,1);return i;};
    char magic[8];rd(magic,8);if(std::string(magic,8)!="WINTER01")throw std::runtime_error("bad Cast header");
    for(unsigned n=u();n--;)f.seekg(u(),std::ios::cur);
    std::array<Mesh,4> models;auto count=u();if(count<=30)throw std::runtime_error("missing snowman");
    for(unsigned id=0;id<count;id++){f.seekg(228,std::ios::cur);for(unsigned n=u();n--;){
        auto nv=u(),ni=u();f.seekg(12,std::ios::cur);
        if(id!=0&&id!=1&&id!=9&&id!=30){f.seekg(52ull*nv+4ull*ni,std::ios::cur);continue;}
        auto& m=models[id==30?2:id==9?3:id];std::vector<Vertex> v(nv);std::vector<unsigned> ix(ni);
        rd(v.data(),nv);rd(ix.data(),ni);std::vector<int> idx(nv,-1);
        for(unsigned j:ix)if(idx.at(j)<0){idx[j]=int(m.verts.size());m.verts.push_back(v[j]);}
        for(unsigned j=0;j<ni;j+=3){auto a=ix[j],b=ix[j+1],c=ix[j+2];
            // A cross-cuff triangle counts as sleeve, not as exempt mitten.
            int bone=v[a].b[0];for(auto k:{b,c})if((bone==8||bone==14)&&v[k].b[0]!=bone)bone=v[k].b[0];
            m.faces[bone].push_back({idx[a],idx[b],idx[c]});}
    }}return models;
}
inline V skin(const town::Rig& r,const Vertex& v){
    V p{};for(int i=0;i<4;i++)if(v.w[i])p=p+r.pose.bones[v.b[i]](v.p)*v.w[i];return r.world(p);
}
struct Face{
    V p[3];Bounds box;
    Face(V a,V b,V c):p{a,b,c}{box.add(a);box.add(b);box.add(c);}
};
inline float sq(V v){return dot(v,v);}
inline float segment(V x,V a,V b){V ab=b-a;return sq(x-a-ab*sat(dot(x-a,ab)/std::max(sq(ab),1e-14f)));}
inline float pointFace(V p,const Face& t){
    V a=t.p[0],b=t.p[1],c=t.p[2],n=cross(b-a,c-a);float d=sq(n);
    if(d>1e-14f&&dot(cross(b-a,p-a),n)>=0&&dot(cross(c-b,p-b),n)>=0&&dot(cross(a-c,p-c),n)>=0){
        float s=dot(p-a,n);return s*s/d;}
    return std::min({segment(p,a,b),segment(p,b,c),segment(p,c,a)});
}
inline float distance2(const Face& a,const Face& b,float best){
    if(a.box.gap(b.box)>=best)return best;
    for(int k=0;k<3;k++){
        best=std::min({best,pointFace(a.p[k],b),pointFace(b.p[k],a)});
        for(int swap=0;swap<2;swap++){
            const auto& f=swap?b:a;const auto& g=swap?a:b;
            V x=f.p[k],u=f.p[(k+1)%3]-x,n=cross(g.p[1]-g.p[0],g.p[2]-g.p[0]);float d=dot(u,n);
            if(std::abs(d)>1e-12f){float s=dot(g.p[0]-x,n)/d;
                if(s>=0&&s<=1&&pointFace(x+u*s,g)<1e-12f)return 0;}
        }
        for(int j=0;j<3;j++){
            V x=a.p[k],y=b.p[j],u=a.p[(k+1)%3]-x,v=b.p[(j+1)%3]-y,n=cross(u,v);
            float d=sq(n);if(d<1e-14f)continue;
            float s=dot(cross(y-x,v),n)/d,t=dot(cross(y-x,u),n)/d;
            if(s>0&&s<1&&t>0&&t<1)best=std::min(best,sq(x+u*s-y-v*t));
        }
    }return best;
}
struct Tree {
    struct Node{Bounds box;int l=-1,r=-1,a,b;};
    std::vector<Face> faces;std::vector<Node> nodes;
    int build(int a,int b){
        int i=int(nodes.size());nodes.emplace_back();auto& n=nodes[i];n.a=a;n.b=b;
        for(int f=a;f<b;f++){n.box.add(faces[f].box.lo);n.box.add(faces[f].box.hi);}
        if(b-a>8){
            V d=n.box.hi-n.box.lo;int axis=d.x>d.y&&d.x>d.z?0:d.y>d.z?1:2,m=(a+b)/2;
            auto center=[&](const Face& f){V p=f.box.lo+f.box.hi;return axis==0?p.x:axis==1?p.y:p.z;};
            std::nth_element(faces.begin()+a,faces.begin()+m,faces.begin()+b,[&](const Face& x,const Face& y){return center(x)<center(y);});
            int l=build(a,m),r=build(m,b);nodes[i].l=l;nodes[i].r=r;
        }return i;
    }
    float query(int i,const Face& f,float best)const{
        const auto& n=nodes[i];if(best<=0||n.box.gap(f.box)>=best)return best;
        if(n.l<0){for(int j=n.a;j<n.b&&best>0;j++)best=distance2(f,faces[j],best);return best;}
        best=query(n.l,f,best);return query(n.r,f,best);
    }
};
struct YardMeshes {
    std::array<Mesh,4> m=readMeshes();Tree parts[6];float gapByPiece[6]{},gapAt[6]{},ballRadius=0;int gapBone[6]{};
    YardMeshes(){for(auto& v:m[3].verts)ballRadius=std::max(ballRadius,len(v.p)*.82f);
        if(ballRadius<=0)throw std::runtime_error("missing physical ball");
        for(int k=0;k<6;k++){auto& tree=parts[k];for(auto t:m[2].faces[k]){
        auto p=[&](int i){return (m[2].verts[i].p-snowyard::pins[k])*snowyard::size;};
        tree.faces.emplace_back(p(t.a),p(t.b),p(t.c));}if(tree.faces.empty())throw std::runtime_error("missing piece");tree.build(0,int(tree.faces.size()));}}
    float ballToChild(const town::Rig& r,V ball,bool includeArms=false)const{
        if(std::hypot(r.pose.world.x-ball.x,r.pose.world.z-ball.z)>.85f)return .45f;
        auto& child=m[r.id];std::vector<V> points;points.reserve(child.verts.size());
        for(auto& v:child.verts)points.push_back(skin(r,v));
        float best=.50f*.50f;Bounds mark;mark.add(ball);
        for(int bone=0;bone<15;bone++)if(includeArms||bone<=5||bone>=9&&bone<=11)for(auto f:child.faces[bone]){
            Face tri(points[f.a],points[f.b],points[f.c]);
            if(mark.gap(tri.box)<best)best=std::min(best,pointFace(ball,tri));
        }return std::sqrt(best)-ballRadius;
    }
    // Distances over a threshold are returned capped. Transform each actor
    // into the rigid piece's own frame, keeping the snow triangle BVH static.
    void clearance(const town::Rig& r,V origin,float t,float& rigid,float& limb,float& hand,float& touch,bool verbose){
        auto& m0=m[r.id];auto task=snowyard::job(r.id,t);std::vector<V> world;world.reserve(m0.verts.size());Bounds all;
        for(auto& v:m0.verts){V p=skin(r,v)-origin;world.push_back(p);all.add(p);}
        for(int k=0;k<6;k++){
            auto p=snowyard::piece(k,t);auto& tree=parts[k];auto box=tree.nodes[0].box;Bounds horizon;
            for(int j=0;j<8;j++)horizon.add(p.at+p.r(V{j&1?box.lo.x:box.hi.x,j&2?box.lo.y:box.hi.y,j&4?box.lo.z:box.hi.z}*p.growth));
            const float cap=.046f;
            if(all.gap(horizon)>cap*cap){
                if(k==task.k&&task.grip>.999f)touch=cap;continue;
            }
            std::vector<V> local;local.reserve(world.size());for(auto v:world){V d=v-p.at;local.push_back(V{dot(d,p.r.x),dot(d,p.r.y),dot(d,p.r.z)}*(1/p.growth));}
            for(int bone=0;bone<15;bone++){
                bool glove=bone==8||bone==14,active=glove&&task.k==k&&task.grip>.005f;
                float d=cap*cap/(p.growth*p.growth);
                for(auto tri:m0.faces[bone]){
                    Face f(local[tri.a],local[tri.b],local[tri.c]);d=tree.query(0,f,d);if(d==0)break;
                }
                float gap=std::sqrt(d)*p.growth;
                if(active){if(task.grip>.999f){
                    if(verbose&&gap>touch+.002f)std::printf("mitten gap %.2fs %u bone%d / piece%d %.4f\n",t,r.id,bone,k,gap);
                    if(gap>gapByPiece[k]){gapByPiece[k]=gap;gapAt[k]=t;gapBone[k]=bone;}
                    touch=std::max(touch,gap);}}
                else {
                    float& measure=glove?hand:(bone<=5||bone>=9&&bone<=11)?rigid:limb;
                    if(gap+1e-5f<measure&&verbose)std::printf("clearance t%.2f child%u bone%d piece%d %.4f\n",t,r.id,bone,k,gap);
                    if(verbose&&gap<.002f){static float last[2][15][6]{};
                        auto& tm=last[r.id][bone][k];if(t>tm+.75f){std::printf("clash %.2fs %u bone%d / piece%d %.4f\n",t,r.id,bone,k,gap);tm=t;}}
                    measure=std::min(measure,gap);
                }
            }
        }
    }
};
