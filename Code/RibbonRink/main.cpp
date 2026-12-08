#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <bcrypt.h>
#include <chrono>
#include <memory>
#include "render.hpp"
#ifdef WINTER_JOURNEY
#include "../WinterJourney/study.hpp"
#elif defined(GLACIER_ELVES)
#include "../GlacierElves/glacier.hpp"
#endif

namespace {
#ifdef WINTER_JOURNEY
using Player=winter::Journey;
Player* activeShow=nullptr;
constexpr auto caption=L"Christmas Lantern II - Winter Postcards";
constexpr auto details=L"Winter Postcards 1.4.5 | Christmas Lantern II\n\nRight Arrow or Space: fade. N or Page Down: cut.\nB: call polar bears. Y: call the yeti. P or Pause/Break: pause/resume.\n1-9: 10-90 second hold. 0: 60-120 seconds. A: original timing.\nG: garage framing. Esc: exit.\n\nCredits and MIT software license: github.com/BigSamYork/Winter-Postcards";
constexpr auto errorTitle="Christmas Lantern II - Winter Postcards";
#elif defined(GLACIER_ELVES)
using Player=workshop::Glacier;
constexpr auto caption=L"Christmas Lantern II - Glacier Elves";
constexpr auto details=L"Glacier Elves 0.2.0 | Christmas Lantern II\n\nTwo elves dress a living fir at Lake McDonald. Direct3D 11, silent and offline.\nG: garage framing. Space: pause the evening show. Esc: exit.";
constexpr auto errorTitle="Christmas Lantern II - Glacier Elves";
#else
using Player=rink::Renderer;
constexpr auto caption=L"Christmas Lantern II - Ribbon Rink";
constexpr auto details=L"Ribbon Rink 0.1.0 | Christmas Lantern II\n\nThree skaters on photographic ice. Direct3D 11, silent and offline.\nG: toggle the garage door top band. Space: pause the evening show. Esc: exit.";
constexpr auto errorTitle="Christmas Lantern II - Ribbon Rink";
#endif
using Clock=std::chrono::steady_clock;
namespace fs=std::filesystem;
enum class Mode {Show,Window,Saver,Preview,Config,Study};
Mode mode=Mode::Show;bool ready=false,garage=false,done=false,paused=false;
POINT mouse{};Clock::time_point start;
LRESULT CALLBACK events(HWND window,UINT msg,WPARAM key,LPARAM flags){
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{PAINTSTRUCT p;BeginPaint(window,&p);EndPaint(window,&p);return 0;}
    case WM_SETCURSOR:if(mode==Mode::Saver||mode==Mode::Show){SetCursor(nullptr);return TRUE;}break;
    case WM_KEYDOWN:case WM_SYSKEYDOWN:
        if(mode==Mode::Preview)break;
#ifdef WINTER_JOURNEY
        if(msg==WM_KEYDOWN&&(key=='P'||key==VK_PAUSE)){
            if(!(flags&(1L<<30)))paused=!paused;
            return 0;
        }
        if(msg==WM_KEYDOWN&&activeShow&&ready&&(key==VK_RIGHT||key==VK_SPACE||key==VK_NEXT||key=='N'||key=='B'||key=='Y'||key=='A'||(key>='0'&&key<='9')||(key>=VK_NUMPAD0&&key<=VK_NUMPAD9))){
            if(!(flags&(1L<<30)))activeShow->control(key,window);
            return 0;
        }
#endif
        if(msg==WM_KEYDOWN&&key=='G'){if(!(flags&(1L<<30)))garage=!garage;return 0;}
        if(mode!=Mode::Saver&&msg==WM_KEYDOWN&&key==VK_SPACE){if(!(flags&(1L<<30)))paused=!paused;return 0;}
        if(mode==Mode::Saver||key==VK_ESCAPE||(msg==WM_SYSKEYDOWN&&key==VK_F4)){done=true;return 0;}break;
    case WM_MOUSEMOVE:if(mode==Mode::Saver&&ready&&Clock::now()-start>std::chrono::seconds(1)){
        POINT pt{};if(GetCursorPos(&pt)&&(std::abs(pt.x-mouse.x)>5||std::abs(pt.y-mouse.y)>5))done=true;}break;
    case WM_MBUTTONDOWN:case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MOUSEWHEEL:if(mode==Mode::Saver)done=true;break;
    case WM_ACTIVATEAPP:if(mode==Mode::Saver&&ready&&!key)done=true;break;
    case WM_CLOSE:case WM_DESTROY:done=true;return 0;
    }
    return DefWindowProcW(window,msg,key,flags);
}
#if !defined(GLACIER_ELVES) && !defined(WINTER_JOURNEY)
void study(const fs::path& dir){
    fs::create_directories(dir);rink::Renderer engine(nullptr,1280,600);std::ofstream log(dir/L"study.txt");
    log<<"GPU: "<<fs::path(engine.gpu).u8string()<<"; MSAA "<<engine.samples<<"x\n"<<std::flush;
    float maxPlant=0,minGap=99,maxAir=0,maxPivot=0;int spin=0,spiral=0,land=0,maskContacts=0;
    std::array<rink::V,3> prior{};std::array<bool,3> wasSet{};
    std::array<float,3> best{100,100,100};std::array<double,3> highlight{};
    for(int i=0;i<45*60*30;i++){
        double t=i/30.;std::array<rink::Pose,3> poses;
        for(int k=0;k<3;k++){
            auto p=rink::skate(engine.actors[k].bind,k,t,0);poses[k]=p;
            for(auto foot:p.soles){
                if(!std::isfinite(foot.y)||foot.y<-.004f)throw std::runtime_error("Blade beneath ice");
                auto sole=p.world+rink::ry(p.yaw)(foot);
                if(sole.y<.003f){
                    int x=int(640+1050*sole.x/-sole.z),y=int(170+1050*2.25f/-sole.z);
                    if(x<0||x>=1280||y<0||y>=600||engine.iceFootprint[y*1280+x]<200)throw std::runtime_error("Blade left the photographed ice");
                    ++maskContacts;
                }
            }
            auto pivot=p.world+rink::ry(p.yaw)(p.soles[0]);bool set=p.spin>.99999f;
            if(set&&wasSet[k])maxPivot=std::max(maxPivot,rink::len(pivot-prior[k]));
            prior[k]=pivot;wasSet[k]=set;
            if(p.air<.00001&&std::abs(p.soles[0].y-p.soles[1].y)>.05f)
                maxPlant=std::max(maxPlant,std::abs(std::min(p.soles[0].y,p.soles[1].y)));
            maxAir=std::max(maxAir,p.air);spin+=p.spin>.98;spiral+=p.spiral>.9;land+=p.air>.17;
            for(int j=0;j<k;j++)minGap=std::min(minGap,rink::len(p.world-poses[j].world));
        }
        if(t<240)for(int k=0;k<3;k++){
            auto& p=poses[k];int action=p.air>.226?2:p.spiral>.97?1:p.spin>.999?0:-1;
            if(action<0)continue;
            float sx=640+1050*p.world.x/(-p.world.z),gap=1280;
            for(int j=0;j<3;j++)if(j!=k)gap=std::min(gap,std::abs(sx-(640+1050*poses[j].world.x/(-poses[j].world.z))));
            if(gap<190||sx<155||sx>1125)continue;
            float score=-p.world.z+.003f*std::abs(sx-640)+(action==0?-2.f*std::cos(p.yaw):2.f*std::abs(std::cos(p.yaw)));
            if(score<best[action]){best[action]=score;highlight[action]=t;}
        }
    }
    log<<"Closest center spacing "<<minGap<<" m; peak jump "<<maxAir<<" m; max single-support blade height "<<maxPlant<<" m; peak consecutive spin-pivot drift "<<maxPivot<<" m; "<<maskContacts<<" planted blade samples on photographed ice\n"<<std::flush;
    if(maxPlant>.014||maxPivot>.001||minGap<.92||maxAir<.21||!spin||!spiral||!land||!maskContacts||*std::max_element(best.begin(),best.end())>=100)throw std::runtime_error("Skater choreography check failed; see study.txt");
    for(int i=0;i<5;i++){double t=std::array<double,5>{2.4,6.35,12.85,14.38,21.75}[i];engine.frame(t,0);engine.bmp(dir/(L"still"+std::to_wstring(i)+L".bmp"));}
    for(int i=0;i<3;i++){engine.frame(highlight[i],0);engine.bmp(dir/(L"move"+std::to_wstring(i)+L".bmp"));}
    for(int i=0;i<224;i++){
        double t=i<56?1.0+i/16.:i<112?highlight[1]-1.3+(i-56)/16.:i<168?highlight[2]-1.46+(i-112)/16.:highlight[0]-1.45+(i-168)/16.;
        engine.frame(t,0);engine.bmp(dir/(L"motion"+std::to_wstring(i)+L".bmp"));
    }
    log<<"Exported 5 stills, 3 selected elements and 224 motion frames. Cue centers: "<<highlight[0]<<", "<<highlight[1]<<", "<<highlight[2]<<"\n";
}
#endif
int run(HINSTANCE instance){
    int argc=0;LPWSTR* args=CommandLineToArgvW(GetCommandLineW(),&argc);if(!args)throw std::runtime_error("Cannot read command line");
    std::vector<std::wstring> av(args,args+argc);LocalFree(args);
    std::wstring opt=argc>1?av[1]:L"";for(auto& c:opt)c=wchar_t(towlower(c));
    HWND parent=nullptr;
    if(opt.empty())mode=_wcsicmp(fs::path(av[0]).extension().c_str(),L".scr")==0?Mode::Saver:Mode::Show;
    else if(opt==L"/w")mode=Mode::Window;
    else if(opt==L"/s")mode=Mode::Saver;
    else if(opt==L"/show")mode=Mode::Show;
    else if(opt==L"/garage"){mode=Mode::Show;garage=true;}
    else if(opt==L"/c"||opt.rfind(L"/c:",0)==0)mode=Mode::Config;
    else if(opt==L"/study"&&argc==3)mode=Mode::Study;
    else if(opt==L"/p"||opt.rfind(L"/p:",0)==0){
        mode=Mode::Preview;std::wstring arg=opt.size()>3?opt.substr(3):argc>2?av[2]:L"";wchar_t* end=nullptr;
        parent=reinterpret_cast<HWND>(UINT_PTR(wcstoull(arg.c_str(),&end,0)));if(!end||*end||!IsWindow(parent))return 1;
    }else throw std::runtime_error("Use /w for a window, /garage for garage framing, or /s for screen saver mode.");
    if(mode==Mode::Config){MessageBoxW(nullptr,details,caption,MB_OK);return 0;}
    if(mode==Mode::Study){
#ifdef WINTER_JOURNEY
        winter::checkShow(av[2]);
#elif defined(GLACIER_ELVES)
        workshop::inspect(av[2]);
#else
        study(av[2]);
#endif
        return 0;}
    SetProcessDPIAware();WNDCLASSW wc{};wc.lpfnWndProc=events;wc.hInstance=instance;wc.lpszClassName=L"ChristmasLanternII.RibbonRink";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    if(!RegisterClassW(&wc))throw std::runtime_error("Cannot register rink window");
    RECT rect{};DWORD style=WS_POPUP,ex=0;
    if(mode==Mode::Preview){style=WS_CHILD;GetClientRect(parent,&rect);}
    else if(mode==Mode::Window){style=WS_OVERLAPPEDWINDOW;rect={60,60,1060,529};AdjustWindowRect(&rect,style,FALSE);}
    else {POINT pt{};GetCursorPos(&pt);MONITORINFO mi{sizeof(mi)};
        if(!GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTOPRIMARY),&mi))throw std::runtime_error("Cannot locate display");rect=mi.rcMonitor;ex=WS_EX_TOPMOST;}
    HWND win=CreateWindowExW(ex,wc.lpszClassName,caption,style,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,parent,nullptr,instance,nullptr);
    if(!win)throw std::runtime_error("Cannot create rink window");
    auto render=std::make_unique<Player>(win,mode==Mode::Preview?640:1920,mode==Mode::Preview?300:900);
    uint32_t seed;if(BCryptGenRandom(nullptr,reinterpret_cast<PUCHAR>(&seed),sizeof(seed),BCRYPT_USE_SYSTEM_PREFERRED_RNG)<0)throw std::runtime_error("Cannot choose choreography");
#ifdef WINTER_JOURNEY
    render->init(seed);activeShow=render.get();
#endif
    ShowWindow(win,SW_SHOW);if(mode!=Mode::Preview)SetForegroundWindow(win);
    GetCursorPos(&mouse);start=Clock::now();auto previous=start;ready=true;
    if(mode==Mode::Show&&!SetThreadExecutionState(ES_CONTINUOUS|ES_DISPLAY_REQUIRED|ES_SYSTEM_REQUIRED))throw std::runtime_error("Could not keep the show display awake");
#if defined(GLACIER_ELVES) || defined(WINTER_JOURNEY)
    double t=0;
#else
    double t=(seed%769)*.173;
#endif
    MSG msg{};
    while(!done){
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)done=true;TranslateMessage(&msg);DispatchMessageW(&msg);}
        if(done)break;
        auto now=Clock::now();if(!paused)t+=std::chrono::duration<double>(now-previous).count();previous=now;
        if(IsIconic(win)){WaitMessage();previous=Clock::now();continue;}
        if(!GetClientRect(win,&rect))break;
        render->garage=garage;render->frame(t,seed);render->show(rect.right,rect.bottom);
#ifdef WINTER_JOURNEY
        if(mode==Mode::Window){
            static std::wstring oldTitle;auto title=render->titleText();
            if(paused)title+=L" (paused)";
            if(title!=oldTitle){SetWindowTextW(win,title.c_str());oldTitle=std::move(title);}
        }
        if(paused){WaitMessage();previous=Clock::now();}
#endif
    }
    if(mode==Mode::Show)SetThreadExecutionState(ES_CONTINUOUS);
#ifdef WINTER_JOURNEY
    activeShow=nullptr;
#endif
    render.reset();DestroyWindow(win);return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);if(FAILED(hr))return 1;
    int result=1;try{result=run(instance);}
    catch(const std::exception& e){if(mode==Mode::Study){
#if defined(GLACIER_ELVES) || defined(WINTER_JOURNEY)
        std::ofstream f("study-error.txt");
#else
        std::ofstream f("rink-study-error.txt");
#endif
        f<<e.what();}
        else if(mode!=Mode::Preview)MessageBoxA(nullptr,e.what(),errorTitle,MB_OK|MB_ICONERROR);}
    CoUninitialize();return result;
}
