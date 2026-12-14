// GTA VI MENA - standalone premium launcher. Original code and artwork.
// PLAY runs the game runtime directly (no other launcher UI).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <windowsx.h>
#include <shlobj.h>
#include <pdh.h>
#include <dxgi1_4.h>
#include <psapi.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <wininet.h>
#include <bcrypt.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <cctype>
#include <cstring>
#include <algorithm>
#include <cstdint>
using namespace std;
using namespace Gdiplus;

static HWND g_h;
static string g_runtimeDir,g_gameDir,g_dataDir,g_cacheDir;
static int g_page=0,g_tab=0,g_cat=2,g_profile=1,g_measure=0;
static bool g_running=false,g_searchFocus=false,g_presetsOpen=false;
static string g_query;
static int g_hover=-1,g_press=-1;
static DWORD g_t0=0,g_pageT=0,g_toastT=0,g_warmT=0,g_runStart=0,g_tabT=0; static int g_tabFrom=0;
static string g_toast;
static HANDLE g_proc=NULL;
static Image* g_banner=NULL;
static map<int,float> g_hov;      // hover animation 0..1 per hit id
static map<int,float> g_pill;     // segmented pill x animation per row key
static float g_msHist[240]={0}; static DWORD g_lastPush=0;
static int g_ovPosX=-99999,g_ovPosY=-99999; static bool g_ovDrag=false,g_ovResize=false; static int g_dragDX=0,g_dragDY=0;
static float g_ovScale=0; // 0 = follow Panel size preset; else custom scale, persisted
static int g_changed=6;
static bool g_dirty=true; static bool g_partialPaint=false; static bool g_sizing=false;
static Bitmap* g_bgCache=NULL; static int g_bgCacheW=0,g_bgCacheH=0;
static Bitmap* g_bannerCache=NULL; static int g_bannerCacheW=0,g_bannerCacheH=0;
static HDC g_bufDC=NULL; static HBITMAP g_bufBmp=NULL; static int g_bufW=0,g_bufH=0;
static bool g_pathsOk=false; static DWORD g_pathsT=0;
static void toggleOverlay(); static void hideOverlay(); static void toggleSpeedo(); static void hideSpeedo();
static int g_spPosX=-99999,g_spPosY=-99999; static float g_spScale=1.0f; static volatile bool g_ovRunFwd;
static float g_cpuPct=-1,g_gpuPct=-1,g_ramPct=-1,g_vramPct=-1; static double g_ramGB=0,g_ramTot=0,g_vramGB=0,g_vramTot=0;
static float g_liveFps=-1; static float g_liveMs=-1;
static int g_fgOn=-1; // -1 unknown, 0 off, 1 on (from engine log)
static string fgMult(); static bool fgWanted(); static DWORD g_lastSample=0;
static void sampleStats(bool heavy=true);
static bool g_advOpen=false;
static const int APP_VERSION=10019; // V1.0.19 (major*10000+minor*100+patch)
static string appVersionStr(){return "V"+to_string(APP_VERSION/10000)+"."+to_string((APP_VERSION/100)%100)+"."+to_string(APP_VERSION%100);}
static string g_updTag,g_updUrl,g_updSha,g_updState;
static volatile bool g_updAvail=false,g_updBusy=false,g_updChecking=false; static string g_updStatus="Not checked yet";
// Update download/install progress shown in the UI (bar + percentage).
static volatile int g_updPct=-1; static volatile long long g_updGot=0,g_updTotal=0;
static void setUpdProgress(int pct,const string&state){
 if(pct>=0)g_updPct=max(0,min(100,pct));
 g_updState=state;g_updStatus=state;
 if(g_h)InvalidateRect(g_h,NULL,FALSE);
} static float g_panelScroll=0,g_panelMaxScroll=0;
static float g_panelX=0,g_panelY=0,g_panelW=0,g_panelH=0;

static Color C(int r,int g,int b,int a=255){return Color(a,r,g,b);}
// Cleaner palette closer to modern launchers (Kelvaroq-style)
// Launcher palette sampled from user screenshot: near-black navy, dark-blue
// panels, mint accents/sliders/selected, blue-grey text, orange badges.
// F4 panel / F5 speedometer keep their own OV_/hardcoded colors below.
static Color BG=C(4,8,15),SIDE=C(5,10,18),CARD=C(10,19,32),CARD2=C(14,27,44),
 LINE=C(28,44,66),TXT=C(232,238,246),MUT=C(138,155,179),DIM=C(105,122,148),
 PINK=C(168,230,184),PINK2=C(190,242,203),GREEN=C(159,232,176),SEL=C(24,48,40),
 SELTXT=C(220,250,220),AMBER=C(232,163,61),ACC=C(168,230,184),CYAN=C(159,232,176);
// F4 panel / F5 speedometer palette: exact v9 working colors, independent of launcher theme.
static Color OV_PINK=C(246,168,182),OV_GREEN=C(120,220,150),OV_AMBER=C(247,184,84),OV_ACC=C(96,236,172),OV_CYAN=C(112,224,255);
static Color mixc(Color a,Color b,float t){
 return C((int)(a.GetR()+(b.GetR()-a.GetR())*t),(int)(a.GetG()+(b.GetG()-a.GetG())*t),
          (int)(a.GetB()+(b.GetB()-a.GetB())*t),(int)(a.GetA()+(b.GetA()-a.GetA())*t));}
static float ease(float t){t=max(0.f,min(1.f,t));return 1-powf(1-t,3);}
static float hov(int id){auto it=g_hov.find(id);return it==g_hov.end()?0:it->second;}

static string exeDir(){char p[MAX_PATH];GetModuleFileNameA(NULL,p,MAX_PATH);string s=p;size_t i=s.find_last_of("\\/");return i==string::npos?".":s.substr(0,i);}
static string iniPath(){return exeDir()+"\\gta-vi-mena.ini";}

// ---------- settings model ----------
struct Row{string name,desc;vector<string> opts;int sel;};
struct Cat{string name;int icon;vector<Row> rows;};
static vector<Cat> g_cats;
static vector<vector<Row>> g_adv;
static string fgMult(){int m=(g_cats.size()>1&&g_cats[1].rows.size()>3)?g_cats[1].rows[3].sel:1;return to_string(m+2)+"x";}
static bool fgWanted(){return g_cats.size()>1&&g_cats[1].rows.size()>2&&g_cats[1].rows[2].sel==0;}
static void buildCats(){
 auto R=[](string n,string d,vector<string>o,int s){return Row{n,d,o,s};};
 vector<string> q={"Default","Low","Medium","High","Ultra"};
 vector<string> onoff={"On","Off"};
 g_cats={
  {"Picture",5,{R("Resolution","Output resolution of the game window.",{"1280x720","1920x1080","2560x1440","3840x2160"},1),
                R("Display mode","Borderless is recommended for the panel overlay.",{"Borderless","Fullscreen","Windowed"},0),
                R("Brightness","Overall picture brightness.",{"Low","Medium","High"},1),
                R("Motion blur","Blur while the camera moves fast.",onoff,1),
                R("Film grain","Cinematic grain over the picture.",onoff,1)}},
  {"Upscaling & frame generation",9,{R("Upscaler","DLSS, FSR or XeSS reconstruct the picture. Off = game default.",{"DLSS","FSR","Off","XeSS"},0),
                R("Upscaler mode","Lower renders faster, higher looks sharper.",{"Performance","Balanced","Quality","Ultra quality","Native"},0),
                R("Frame generation","Generates extra frames between real ones.",onoff,0),
                R("Frame generation multiplier","Shown frames per real frame. FSR is 2x.",{"2x","3x","4x"},1),
                R("Frame generator","What generates the extra frames.",{"DLSS","FSR","XeSS"},0),
                R("FPS cap","Frame-rate cap the game aims for.",{"Off","30","40","60"},3),
                R("Sharpness","Post sharpening strength.",{"Low","Medium","High"},1)}},
  {"Ray tracing",6,{R("Ray tracing","",onoff,0),
                R("Reflection quality","Changing it during a game could crash the game.",q,3),
                R("Ray-traced sun shadows","Changing it during a game could crash the game.",q,2),
                R("Ray-traced local shadows","Changing it during a game could crash the game.",q,2),
                R("Ray-traced ambient occlusion","Contact shadows in corners.",q,2)}},
  {"Game quality",7,{R("Texture quality","Higher needs more video memory.",q,2),
                R("Shadow quality","Resolution of dynamic shadows.",q,2),
                R("Reflection quality","Non ray-traced reflections.",q,2),
                R("Traffic density","How busy the streets feel.",{"Low","Medium","High"},1),
                R("Population density","Pedestrians in the city.",{"Low","Medium","High"},1)}},
  {"Performance panel",13,{R("Performance panel","Show the panel while playing.",onoff,0),
                R("Panel position","Corner of the screen.",{"Top left","Top right","Bottom left"},0),
                R("Frame time graph","History graph inside the panel.",onoff,0),
                R("Measure this game","Record frame times for benchmarks.",onoff,1)}},
  {"Controls & keys",14,{R("Controller prompts","Button icons shown in game.",{"PlayStation","Xbox"},0),
                R("Mouse sensitivity","Look sensitivity with the mouse.",{"Low","Medium","High"},1),
                R("Invert Y axis","Flip vertical look.",onoff,1),
                R("Vibration","Controller rumble.",onoff,0)}},
  {"Language",10,{R("Interface language","Menus and launcher text.",{"English","Arabic"},0),
                R("Subtitles","Dialogue subtitles in game.",{"Arabic","English","Off"},0),
                R("Subtitle size","Size of subtitle text.",{"Small","Medium","Large"},1)}},
  {"Sound",11,{R("Master volume","Everything together.",{"Low","Medium","High","Max"},2),
                R("Music volume","Radio and score.",{"Low","Medium","High","Max"},2),
                R("Effects volume","World and weapon sounds.",{"Low","Medium","High","Max"},2),
                R("Voice volume","Dialogue loudness.",{"Low","Medium","High","Max"},2)}},
  {"About",8,{}}
 };
 g_adv={
  {R("Vignette","Dark edges around the picture.",onoff,1),R("Depth of field","Blur far away objects.",onoff,1),R("HDR output","High dynamic range picture.",onoff,1)},
  {R("Ray reconstruction","AI denoising for ray tracing.",onoff,1),R("Reflex low latency","Lower input delay.",onoff,0),R("Render scale","Internal rendering scale.",{"75%","100%","125%"},1)},
  {R("RT reflections range","How far reflections are traced.",q,2),R("RT shadow distance","How far ray-traced shadows reach.",q,2),R("RT denoiser","Cleans ray tracing noise.",onoff,0)},
  {R("Anisotropic filtering","Texture sharpness at angles.",{"4x","8x","16x"},2),R("Geometry detail","Detail of distant objects.",q,2),R("Water quality","Ocean and pool detail.",q,2)},
  {R("Panel size","Size of the performance panel.",{"Small","Medium","Large"},1),R("Panel opacity","How see-through the panel is.",{"Low","Medium","High"},1),R("Show 1% low","Lowest frame rate in the panel.",onoff,0)},
  {R("Aim sensitivity","Sensitivity while aiming.",{"Low","Medium","High"},1),R("Deadzone","Stick deadzone size.",{"Small","Medium","Large"},1),R("Swap triggers","Swap L2/R2 with L1/R1.",onoff,1)},
  {R("Subtitle background","Dark box behind subtitles.",onoff,0),R("Subtitle color","Color of subtitle text.",{"White","Yellow","Cyan"},0),R("Menu language","Language of menus.",{"English","Arabic"},0)},
  {R("Radio volume","In-car radio loudness.",{"Low","Medium","High","Max"},2),R("Menu sounds","UI click sounds.",onoff,0),R("Audio output","Output device type.",{"Speakers","Headphones"},1)},
  {}
 };
}
static void save(){
 string p=iniPath();char b[64];
 WritePrivateProfileStringA("paths","runtime",g_runtimeDir.c_str(),p.c_str());
 WritePrivateProfileStringA("paths","game",g_gameDir.c_str(),p.c_str());
 WritePrivateProfileStringA("paths","data",g_dataDir.c_str(),p.c_str());
 WritePrivateProfileStringA("paths","cache",g_cacheDir.c_str(),p.c_str());
 auto w=[&](const char*s,string k,int v){sprintf(b,"%d",v);WritePrivateProfileStringA(s,k.c_str(),b,p.c_str());};
 w("ui","profile",g_profile);w("ui","panelX",g_ovPosX);w("ui","panelY",g_ovPosY);w("ui","panelScale",(int)(g_ovScale*1000));w("ui","spX",g_spPosX);w("ui","spY",g_spPosY);w("ui","spScale",(int)(g_spScale*1000));w("ui","measure",g_measure);w("ui","cat",g_cat);w("ui","page",g_page);
 for(size_t c=0;c<g_cats.size();c++)for(size_t r=0;r<g_cats[c].rows.size();r++)
   w("settings","c"+to_string(c)+"r"+to_string(r),g_cats[c].rows[r].sel);
 for(size_t c=0;c<g_adv.size();c++)for(size_t r=0;r<g_adv[c].size();r++)
   w("settings","a"+to_string(c)+"r"+to_string(r),g_adv[c][r].sel);
}
static void rtLockInit();
static void load(){
 rtLockInit();
 buildCats();
 string p=iniPath();char buf[MAX_PATH];
 auto gp=[&](const char*k,string&d){GetPrivateProfileStringA("paths",k,"",buf,MAX_PATH,p.c_str());if(buf[0])d=buf;};
 g_runtimeDir=exeDir()+"\\engine";
 g_gameDir="C:\\GTA6.Xbox.v1.0.2.1-CYBERLEEK";
 g_dataDir="C:\\Users\\igabr\\OneDrive\\Documents\\data1";
 g_cacheDir=exeDir()+"\\cache";
 CreateDirectoryA(g_cacheDir.c_str(),NULL);gp("game",g_gameDir);gp("data",g_dataDir); // runtime/cache auto: engine & cache beside launcher, old saved paths ignored
 g_profile=max(0,min(1,(int)GetPrivateProfileIntA("ui","profile",1,p.c_str())));
 g_measure=GetPrivateProfileIntA("ui","measure",0,p.c_str())?1:0;
 g_cat=max(0,min(8,(int)GetPrivateProfileIntA("ui","cat",2,p.c_str())));
 g_ovPosX=GetPrivateProfileIntA("ui","panelX",-99999,p.c_str());
 g_ovPosY=GetPrivateProfileIntA("ui","panelY",-99999,p.c_str());
 g_ovScale=GetPrivateProfileIntA("ui","panelScale",0,p.c_str())/1000.f;
 if(g_ovScale<0.45f||g_ovScale>1.6f)g_ovScale=0;
 g_spPosX=GetPrivateProfileIntA("ui","spX",-99999,p.c_str());
 g_spPosY=GetPrivateProfileIntA("ui","spY",-99999,p.c_str());
 g_spScale=GetPrivateProfileIntA("ui","spScale",1000,p.c_str())/1000.f;
 if(g_spScale<0.45f||g_spScale>1.8f)g_spScale=1.0f;
 for(size_t c=0;c<g_cats.size();c++)for(size_t r=0;r<g_cats[c].rows.size();r++){
   string k="c"+to_string(c)+"r"+to_string(r);
   int v=GetPrivateProfileIntA("settings",k.c_str(),g_cats[c].rows[r].sel,p.c_str());
   if(v>=0&&v<(int)g_cats[c].rows[r].opts.size())g_cats[c].rows[r].sel=v;
 }
 for(size_t c=0;c<g_adv.size();c++)for(size_t r=0;r<g_adv[c].size();r++){
   string k="a"+to_string(c)+"r"+to_string(r);
   int v=GetPrivateProfileIntA("settings",k.c_str(),g_adv[c][r].sel,p.c_str());
   if(v>=0&&v<(int)g_adv[c][r].opts.size())g_adv[c][r].sel=v;
 }
 // migrate v2 keys
 if(GetPrivateProfileIntA("settings","c2r0",-1,p.c_str())<0){
   g_cats[2].rows[0].sel=GetPrivateProfileIntA("ui","rt",0,p.c_str())?1:0;
 }
}
static string masked(string p){
 string low=p;for(auto&c:low)c=tolower((unsigned char)c);
 for(const char*w:{"vodka","skuza"}){size_t i;while((i=low.find(w))!=string::npos){p.replace(i,strlen(w),"***");low.replace(i,strlen(w),"***");}}
 return p;}
static bool exists(const string&p){return GetFileAttributesA(p.c_str())!=INVALID_FILE_ATTRIBUTES;}
static bool existsCached(const string&p){static map<string,pair<bool,DWORD>> c;DWORD now=GetTickCount();auto it=c.find(p);if(it!=c.end()&&now-it->second.second<2000)return it->second.first;bool v=exists(p);c[p]={v,now};return v;}
static string engineDir(){return exeDir()+"\\engine";}
static string engineExe(){return engineDir()+"\\mena-engine.exe";}
static bool integratedEngine(){return exists(engineExe());}
static bool pathsOkCached(){DWORD now=GetTickCount();
 if(now-g_pathsT>2000){g_pathsT=now;g_pathsOk=integratedEngine()&&exists(g_gameDir+"\\game_scarlett_master.exe");}
 return g_pathsOk;}
// Integrated engine only: engine\\mena-engine.exe beside the launcher.
// No external runtime is ever asked for or used.
static string runtimeExe(){return engineExe();}
static string runtimeWorkDir(){return engineDir();}
static string gameExe(){return g_gameDir+"\\game_scarlett_master.exe";}
static void toast(const string&s){g_toast=s;g_toastT=GetTickCount();}
static string pickFolder(const char*title){
 BROWSEINFOA bi{};bi.hwndOwner=g_h;bi.lpszTitle=title;bi.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE;
 LPITEMIDLIST id=SHBrowseForFolderA(&bi);if(!id)return "";
 char path[MAX_PATH];SHGetPathFromIDListA(id,path);CoTaskMemFree(id);return path;
}
static bool ensurePaths(){
 if(!integratedEngine()){
   MessageBoxA(g_h,"The built-in engine is missing (engine\\mena-engine.exe). Reinstall GTA VI MENA or check for updates in Settings.","GTA VI MENA",MB_ICONERROR);
   return false;
 }
 if(!exists(gameExe())){
   MessageBoxA(g_h,"Choose the game folder (the folder that contains the game).","GTA VI MENA",MB_ICONINFORMATION);
   string d=pickFolder("Select game folder");if(d.empty())return false;g_gameDir=d;
   if(!exists(gameExe())){MessageBoxA(g_h,"Game not found in that folder.","GTA VI MENA",MB_ICONERROR);return false;}
 }
 save();return true;
}

// V1.0.9: seed the integrated shader cache from the previous install's
// cache when ours is empty, so first launch does not recompile ~80k
// pipelines (which made Windows show "not responding"). Copy only;
// the old cache and the save data are never touched.
static bool dirHasFiles(const string&d){WIN32_FIND_DATAA fd;HANDLE h=FindFirstFileA((d+"\\*").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return false;bool any=false;do{string n=fd.cFileName;if(n!="."&&n!=".."){any=true;break;}}while(FindNextFileA(h,&fd));FindClose(h);return any;}
static void copyTree(const string&src,const string&dst){CreateDirectoryA(dst.c_str(),NULL);WIN32_FIND_DATAA fd;HANDLE h=FindFirstFileA((src+"\\*").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;do{string n=fd.cFileName;if(n=="."||n=="..")continue;if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)copyTree(src+"\\"+n,dst+"\\"+n);else CopyFileA((src+"\\"+n).c_str(),(dst+"\\"+n).c_str(),TRUE);}while(FindNextFileA(h,&fd));FindClose(h);}
static void seedCache(const string&cache){
 // V1.0.14: a half-copied cache used to count as "seeded" forever, so
 // every launch recompiled tens of thousands of pipelines and the
 // overlay looked stuck. Merge in only the missing files once (never
 // overwrite ours), then leave a marker so later launches skip the scan.
 string marker=cache+"\\.mena-cache-seeded-v2";
 if(exists(marker))return;
 char app[MAX_PATH];if(!GetEnvironmentVariableA("APPDATA",app,MAX_PATH))return;
 const char* olds[]={"\\app.skuza.vodka\\cache","\\vodka\\cache","\\larp\\cache"};
 for(auto o:olds){string old=string(app)+o;if(dirHasFiles(old)){toast("Importing shader cache...");copyTree(old,cache);break;}}
 HANDLE m=CreateFileA(marker.c_str(),GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 if(m!=INVALID_HANDLE_VALUE)CloseHandle(m);
}
// V1.0.14: never start a second engine beside a running one. Two
// engines compiling at once on 16GB RAM is a crash / kick-out and
// halves the frame rate; the old one may still be alive after the
// launcher was closed or PLAY was pressed again.
static bool engineAlreadyRunning(){
 HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);
 if(snap==INVALID_HANDLE_VALUE)return false;
 PROCESSENTRY32 pe{};pe.dwSize=sizeof(pe);bool found=false;
 if(Process32First(snap,&pe))do{
   string n=pe.szExeFile;for(auto&c:n)c=tolower((unsigned char)c);
   if(n=="mena-engine.exe"&&pe.th32ProcessID!=GetCurrentProcessId()){found=true;break;}
 }while(Process32Next(snap,&pe));
 CloseHandle(snap);return found;
}
static void launchDirect(const string&args,bool stoppable=true){
 if(g_running&&g_proc&&stoppable){TerminateProcess(g_proc,0);CloseHandle(g_proc);g_proc=NULL;g_running=false;g_runStart=0;hideOverlay();toast("Game stopped");return;}
 if(!g_running&&engineAlreadyRunning()){toast("Game already running - close it first");MessageBoxA(g_h,"The game is already running. Close it first, then press PLAY again.","GTA VI MENA",MB_ICONINFORMATION);return;}
 if(!ensurePaths())return;
 bool integrated=integratedEngine();
 auto setenvIf=[&](const char*k,const string&sub){string p=runtimeWorkDir()+"\\"+sub;if(exists(p))SetEnvironmentVariableA(k,p.c_str());};
 setenvIf("LARP_DLSS_PATH","dlss");setenvIf("LARP_STREAMLINE_DIR","streamline");setenvIf("LARP_FSR_PATH","fsr");setenvIf("LARP_XESS_PATH","xess");
 SetEnvironmentVariableA("LARP_RESOLUTION","1920x1080");
 // V1.0.12: Focus (character slow-motion) corrupted the whole picture
 // (green/orange tiles) with the experimental composite-shader toggles
 // off in the inherited settings. Force the title's original screen
 // effects back on so no replacement composite shader runs during
 // Focus; the slow-motion ability itself stays fully usable.
 // V1.0.18 restore the original Vodka behaviour (user: Focus was
 // clean in Vodka). Engine code differs from upstream only by the
 // F9/F10, overlay and ghosting patches; what was missing here was
 // Vodka's downloaded runtimes (engine/dlss + engine/streamline,
 // now bundled) and his Vodka settings: DLSS Performance + DLSS
 // frame generation 3x and post effects off, while our settings.ini
 // held only frame_generation=3x with no DLSS/Streamline present,
 // so the title fell back to its own TAAU path and Focus corrupted.
 { // V1.0.19: Upscaler / mode / frame generation / FPS cap controls
   // (Tune > Upscaling & frame generation), defaults = the proven
   // Vodka behaviour above: DLSS Performance + DLSS FG 3x.
   auto sel=[&](int r,int d){return (g_cats.size()>1&&r<(int)g_cats[1].rows.size())?g_cats[1].rows[r].sel:d;};
   const char* ups[]={"dlss","fsr","off","xess"};
   const char* scale[]={"0.5","0.58","0.667","0.77","1.0"};
   const char* gen[]={"dlss","fsr","xess"};
   const char* cap[]={NULL,"30","40","60"};
   SetEnvironmentVariableA("LARP_UPSCALER",ups[max(0,min(3,sel(0,0)))]);
   SetEnvironmentVariableA("LARP_UPSCALER_SCALE",scale[max(0,min(4,sel(1,0)))]);
   bool fgOn=sel(2,0)==0;
   string fg=fgOn?to_string(max(0,min(2,sel(3,1)))+2)+"x":"off";
   SetEnvironmentVariableA("LARP_FRAME_GENERATION",fg.c_str());
   SetEnvironmentVariableA("LARP_FRAME_GENERATOR",gen[max(0,min(2,sel(4,0)))]);
   SetEnvironmentVariableA("LARP_FRAME_RATE",cap[max(0,min(3,sel(5,3)))]);
 }
 SetEnvironmentVariableA("LARP_AIM_VIGNETTE","0");
 SetEnvironmentVariableA("LARP_DARK_EDGES","1");
 SetEnvironmentVariableA("LARP_DEPTH_OF_FIELD","0");
 SetEnvironmentVariableA("LARP_VIGNETTE","0");
 SetEnvironmentVariableA("LARP_HEAT_HAZE","0");
 // V1.0.16 (crash at 95% compiling, 23:19 screenshot): every launch
 // from V1.0.13 on died during/just after pipeline compiling, while
 // the 22:55 V1.0.12 launch (same save/cache) played in-world. The
 // difference was the V1.0.13+ env bundle (frame_rate=60,
 // frame_generation=0, texture_detail=1, fewer pipeline workers)
 // plus a rebuilt engine. Revert launch env to the proven V1.0.12
 // set (resolution + original screen effects only, engine defaults
 // for workers) and clear every later var explicitly so nothing
 // inherited can re-enable it. Stability first; 60 fps tuning comes
 // back one change at a time once launches are clean again.
 for(const char*k:{"LARP_TEXTURE_DETAIL","LARP_PIPELINE_WORKERS",
   "LARP_IN_WORLD_PIPELINE_WORKERS","LARP_LAZY_PIPELINES",
   "LARP_PIPELINE_BANNER","LARP_HOST_RAM_FLOOR_MB","LARP_DRAW_SCALE",
   "LARP_CROWD_DENSITY","LARP_TRAFFIC_DENSITY","LARP_REFLEX"})
   SetEnvironmentVariableA(k,NULL);
 // Save is always preserved: data dir is never changed by integration.
 if(!g_dataDir.empty())SetEnvironmentVariableA("LARP_DATA_DIR",g_dataDir.c_str());
 {string cache=exeDir()+"\\cache";CreateDirectoryA(cache.c_str(),NULL);seedCache(cache);SetEnvironmentVariableA("LARP_CACHE_DIR",cache.c_str());}
 string cmd="\""+runtimeExe()+"\" "+args;
 vector<char> buf(cmd.begin(),cmd.end());buf.push_back(0);
 string logPath=exeDir()+"\\gta-vi-mena.log";
 SECURITY_ATTRIBUTES sa{};sa.nLength=sizeof(sa);sa.bInheritHandle=TRUE;
 HANDLE log=CreateFileA(logPath.c_str(),FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
 HANDLE nul=CreateFileA("NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
 STARTUPINFOA si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESTDHANDLES;
 si.hStdInput=nul;si.hStdOutput=(log!=INVALID_HANDLE_VALUE?log:nul);si.hStdError=(log!=INVALID_HANDLE_VALUE?log:nul);
 PROCESS_INFORMATION pi{};
 BOOL ok=CreateProcessA(NULL,buf.data(),NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,runtimeWorkDir().c_str(),&si,&pi);
 if(log!=INVALID_HANDLE_VALUE)CloseHandle(log);
 if(nul!=INVALID_HANDLE_VALUE)CloseHandle(nul);
 if(ok){
   g_proc=pi.hProcess;CloseHandle(pi.hThread);g_running=true;g_runStart=GetTickCount();toast("Launching game...");
 }else MessageBoxA(g_h,"Could not start the game.","GTA VI MENA",MB_ICONERROR);
}

// ---------- in-app updater (GitHub Releases) ----------
static string httpGet(const string&url,int&status){
 status=0;string out;
 HINTERNET net=InternetOpenA("GTA-VI-MENA-Updater",INTERNET_OPEN_TYPE_PRECONFIG,NULL,NULL,0);
 if(!net)return out;
 string headers="Accept: application/vnd.github+json\r\nUser-Agent: GTA-VI-MENA\r\n";
 HINTERNET req=InternetOpenUrlA(net,url.c_str(),headers.c_str(),(DWORD)headers.size(),
   INTERNET_FLAG_RELOAD|INTERNET_FLAG_NO_CACHE_WRITE|INTERNET_FLAG_SECURE,0);
 if(req){
   DWORD code=0,sz=sizeof(code);
   HttpQueryInfoA(req,HTTP_QUERY_STATUS_CODE|HTTP_QUERY_FLAG_NUMBER,&code,&sz,NULL);
   status=(int)code;
   char buf[16384];DWORD rd=0;
   while(InternetReadFile(req,buf,sizeof(buf),&rd)&&rd){out.append(buf,rd);if(out.size()>8*1024*1024)break;}
   InternetCloseHandle(req);
 }
 InternetCloseHandle(net);return out;
}
static string jsonStr(const string&j,const string&key,size_t from=0){
 string pat="\""+key+"\"";size_t i=j.find(pat,from);if(i==string::npos)return "";
 i=j.find(':',i+pat.size());if(i==string::npos)return "";
 i=j.find('"',i);if(i==string::npos)return "";
 string v;for(size_t k=i+1;k<j.size();k++){char c=j[k];
   if(c=='\\'&&k+1<j.size()){char n=j[++k];v+=(n=='/'?'/':n);}
   else if(c=='"')break;else v+=c;}
 return v;
}
static int tagVersion(string t){ // semantic: "V1.0.2"/"1.0.2"/"V1.0" -> 10002/10002/10000
 int parts[3]={0,0,0};int idx=0;bool any=false;
 for(char c:t){
  if(c>='0'&&c<='9'){any=true;if(idx<3)parts[idx]=parts[idx]*10+(c-'0');}
  else if(c=='.'&&any){idx++;if(idx>2)break;}
  else if(any)break;
 }
 return any?parts[0]*10000+parts[1]*100+parts[2]:0;
}
static string sha256File(const string&path){
 HANDLE fh=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
 if(fh==INVALID_HANDLE_VALUE)return "";
 BCRYPT_ALG_HANDLE alg=NULL;BCRYPT_HASH_HANDLE hash=NULL;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)!=0){CloseHandle(fh);return "";}
 DWORD objLen=0,cb=0;
 BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&objLen,sizeof(objLen),&cb,0);
 vector<BYTE> obj(objLen);
 if(BCryptCreateHash(alg,&hash,obj.data(),objLen,NULL,0,0)!=0){BCryptCloseAlgorithmProvider(alg,0);CloseHandle(fh);return "";}
 BYTE buf[65536];DWORD rd=0;
 while(ReadFile(fh,buf,sizeof(buf),&rd,NULL)&&rd)BCryptHashData(hash,buf,rd,0);
 CloseHandle(fh);
 BYTE dig[32];BCryptFinishHash(hash,dig,32,0);
 BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(alg,0);
 char hex[65];for(int i=0;i<32;i++)sprintf(hex+i*2,"%02x",dig[i]);hex[64]=0;
 return hex;
}
static DWORD WINAPI updCheckThread(LPVOID){
 g_updChecking=true;g_updStatus="Checking for updates...";if(g_h)InvalidateRect(g_h,NULL,FALSE);
 int status=0;
 string j=httpGet("https://api.github.com/repos/iexs77/GTA-VI-MENA/releases/latest",status);
 if(status==200&&!j.empty()){
   string tag=jsonStr(j,"tag_name");
   if(tagVersion(tag)>APP_VERSION){
     // Announcement only: no in-app download. The button opens the
     // GitHub release page so the user downloads it himself.
     g_updTag=tag;g_updUrl=jsonStr(j,"html_url");
     if(g_updUrl.empty())g_updUrl="https://github.com/iexs77/GTA-VI-MENA/releases/latest";
     g_updAvail=true;g_updState="New update "+tag+" available";g_updStatus=g_updState;
   }else if(!tag.empty()){g_updAvail=false;g_updStatus="You are up to date ("+appVersionStr()+")";}
   else g_updStatus="No release published yet";
 }else if(status==404)g_updStatus="No release published yet";
 else g_updStatus="Could not check - check connection";
 g_updChecking=false;if(g_h)InvalidateRect(g_h,NULL,FALSE);
 return 0;
}
static void checkUpdates(){if(g_updChecking||g_updBusy)return;CreateThread(NULL,0,updCheckThread,NULL,0,NULL);}
static void openUpdatePage(){
 if(!g_updAvail)return;
 ShellExecuteA(NULL,"open",g_updUrl.c_str(),NULL,NULL,SW_SHOW);
}
// Minimal DEFLATE (RFC 1951) inflate + ZIP member extraction.
// Written for the GTA VI MENA launcher runtime downloader: no zlib
// dependency, stored + fixed/dynamic Huffman blocks, window 32K.

struct Inflate {
  const uint8_t* in; size_t inLen, inPos = 0;
  uint32_t bitBuf = 0; int bitCnt = 0;
  std::vector<uint8_t> out;
  bool ok = true;
  Inflate(const uint8_t* p, size_t n) : in(p), inLen(n) {}
  int bits(int need) {
    while (bitCnt < need) {
      if (inPos >= inLen) { ok = false; return 0; }
      bitBuf |= (uint32_t)in[inPos++] << bitCnt;
      bitCnt += 8;
    }
    int v = (int)(bitBuf & ((1u << need) - 1));
    bitBuf >>= need; bitCnt -= need;
    return v;
  }
  struct Huff {
    uint16_t counts[16] = {0};
    std::vector<uint16_t> symbols;
    bool build(const uint8_t* lengths, int n) {
      memset(counts, 0, sizeof(counts));
      for (int i = 0; i < n; i++) counts[lengths[i]]++;
      if (counts[0] == n) return false;
      int left = 1;
      for (int len = 1; len < 16; len++) {
        left <<= 1; left -= counts[len];
        if (left < 0) return false;
      }
      uint16_t offs[16] = {0};
      for (int len = 1; len < 15; len++) offs[len + 1] = offs[len] + counts[len];
      symbols.assign(n, 0);
      for (int i = 0; i < n; i++)
        if (lengths[i]) symbols[offs[lengths[i]]++] = (uint16_t)i;
      return true;
    }
  };
  int decode(const Huff& h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
      code |= bits(1);
      if (!ok) return -1;
      int count = h.counts[len];
      if (code - first < count) return h.symbols[index + (code - first)];
      index += count; first = (first + count) << 1; code <<= 1;
    }
    ok = false; return -1;
  }
  bool block(const Huff& lit, const Huff& dist) {
    static const int lenBase[] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
    static const int lenExtra[] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
    static const int distBase[] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
    static const int distExtra[] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
    for (;;) {
      int sym = decode(lit);
      if (!ok || sym < 0) return false;
      if (sym < 256) { out.push_back((uint8_t)sym); continue; }
      if (sym == 256) return true;
      sym -= 257;
      if (sym >= 29) { ok = false; return false; }
      int len = lenBase[sym] + (lenExtra[sym] ? bits(lenExtra[sym]) : 0);
      int dsym = decode(dist);
      if (!ok || dsym < 0 || dsym >= 30) return false;
      int d = distBase[dsym] + (distExtra[dsym] ? bits(distExtra[dsym]) : 0);
      if (!ok || d > (int)out.size()) return false;
      size_t from = out.size() - d;
      for (int i = 0; i < len; i++) out.push_back(out[from + i]);
    }
  }
  bool run(size_t expected) {
    out.reserve(expected);
    for (;;) {
      int last = bits(1), type = bits(2);
      if (!ok) return false;
      if (type == 0) {
        bitBuf = 0; bitCnt = 0;
        if (inPos + 4 > inLen) return false;
        int len = in[inPos] | (in[inPos + 1] << 8);
        int nlen = in[inPos + 2] | (in[inPos + 3] << 8);
        inPos += 4;
        if (len != (nlen ^ 0xFFFF) || inPos + len > inLen) return false;
        out.insert(out.end(), in + inPos, in + inPos + len);
        inPos += len;
      } else if (type == 1 || type == 2) {
        Huff lit, dist;
        if (type == 1) {
          uint8_t ll[288], dd[32];
          for (int i = 0; i < 144; i++) ll[i] = 8;
          for (int i = 144; i < 256; i++) ll[i] = 9;
          for (int i = 256; i < 280; i++) ll[i] = 7;
          for (int i = 280; i < 288; i++) ll[i] = 8;
          for (int i = 0; i < 32; i++) dd[i] = 5;
          if (!lit.build(ll, 288) || !dist.build(dd, 32)) return false;
        } else {
          int hlit = bits(5) + 257, hdist = bits(5) + 1, hclen = bits(4) + 4;
          static const int order[] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
          uint8_t cl[19] = {0};
          for (int i = 0; i < hclen; i++) cl[order[i]] = (uint8_t)bits(3);
          Huff ch;
          if (!ok || !ch.build(cl, 19)) return false;
          uint8_t lengths[288 + 32] = {0};
          int total = hlit + hdist;
          for (int i = 0; i < total;) {
            int sym = decode(ch);
            if (!ok || sym < 0) return false;
            if (sym < 16) lengths[i++] = (uint8_t)sym;
            else if (sym == 16) {
              if (i == 0) return false;
              int rep = 3 + bits(2);
              uint8_t prev = lengths[i - 1];
              while (rep-- > 0) { if (i >= total) return false; lengths[i++] = prev; }
            } else if (sym == 17) {
              int rep = 3 + bits(3);
              while (rep-- > 0) { if (i >= total) return false; lengths[i++] = 0; }
            } else {
              int rep = 11 + bits(7);
              while (rep-- > 0) { if (i >= total) return false; lengths[i++] = 0; }
            }
          }
          if (!lit.build(lengths, hlit) || !dist.build(lengths + hlit, hdist)) return false;
        }
        if (!block(lit, dist)) return false;
      } else return false;
      if (last) break;
    }
    return ok && out.size() == expected;
  }
};

// Extract one member from a ZIP archive held in memory (central
// directory scan; stored or deflate; zip64 sizes in extra field).
static bool zipExtract(const std::vector<uint8_t>& zip, const std::string& member,
                       std::vector<uint8_t>& out) {
  auto rd16 = [&](size_t p) -> uint32_t {
    return p + 2 <= zip.size() ? zip[p] | (zip[p + 1] << 8) : 0; };
  auto rd32 = [&](size_t p) -> uint32_t {
    return p + 4 <= zip.size() ? (uint32_t)zip[p] | ((uint32_t)zip[p + 1] << 8) |
      ((uint32_t)zip[p + 2] << 16) | ((uint32_t)zip[p + 3] << 24) : 0; };
  auto rd64 = [&](size_t p) -> uint64_t {
    uint64_t v = 0; for (int i = 7; i >= 0; i--) v = (v << 8) | (p + i < zip.size() ? zip[p + i] : 0);
    return v; };
  if (zip.size() < 22) return false;
  // find End Of Central Directory
  size_t eocd = SIZE_MAX;
  size_t scan = zip.size() > 65557 ? zip.size() - 65557 : 0;
  for (size_t p = zip.size() - 22 + 1; p-- > scan;) {
    if (rd32(p) == 0x06054b50) { eocd = p; break; }
  }
  if (eocd == SIZE_MAX) return false;
  uint64_t cdSize = rd32(eocd + 12), cdOff = rd32(eocd + 16);
  if (cdSize == 0xFFFFFFFF || cdOff == 0xFFFFFFFF) {
    // zip64 locator sits right before the EOCD
    if (eocd < 20 || rd32(eocd - 20) != 0x07064b50) return false;
    uint64_t z64 = rd64(eocd - 20 + 8);
    if (rd32((size_t)z64) != 0x06064b50) return false;
    cdSize = rd64((size_t)z64 + 40); cdOff = rd64((size_t)z64 + 48);
  }
  size_t p = (size_t)cdOff, cdEnd = (size_t)(cdOff + cdSize);
  if (cdEnd > zip.size()) return false;
  while (p + 46 <= cdEnd && rd32(p) == 0x02014b50) {
    uint32_t method = rd16(p + 10);
    uint64_t compSize = rd32(p + 20), rawSize = rd32(p + 24);
    uint32_t nameLen = rd16(p + 28), extraLen = rd16(p + 30), commentLen = rd16(p + 32);
    uint64_t localOff = rd32(p + 42);
    std::string name((const char*)&zip[p + 46], nameLen);
    // zip64 extra: raw, comp, local offset in that order when 0xFFFFFFFF
    size_t ep = p + 46 + nameLen, eEnd = ep + extraLen;
    while (ep + 4 <= eEnd) {
      uint32_t tag = rd16(ep), sz = rd16(ep + 2);
      if (tag == 0x0001) {
        size_t q = ep + 4;
        if (rawSize == 0xFFFFFFFF) { rawSize = rd64(q); q += 8; }
        if (compSize == 0xFFFFFFFF) { compSize = rd64(q); q += 8; }
        if (localOff == 0xFFFFFFFF) { localOff = rd64(q); q += 8; }
      }
      ep += 4 + sz;
    }
    if (name == member) {
      size_t lp = (size_t)localOff;
      if (lp + 30 > zip.size() || rd32(lp) != 0x04034b50) return false;
      size_t dataOff = lp + 30 + rd16(lp + 26) + rd16(lp + 28);
      if (dataOff + compSize > zip.size() || rawSize > 512ull * 1024 * 1024) return false;
      if (method == 0) {
        out.assign(zip.begin() + dataOff, zip.begin() + dataOff + (size_t)compSize);
        return out.size() == rawSize;
      }
      if (method != 8) return false;
      Inflate inf(&zip[dataOff], (size_t)compSize);
      if (!inf.run((size_t)rawSize)) return false;
      out = std::move(inf.out);
      return true;
    }
    p += 46 + nameLen + extraLen + commentLen;
  }
  return false;
}


// ---------- runtime downloader (like Vodka's Downloads page) ----------
// Official sources only, every archive pin and every installed file
// verified by SHA-256 before it is moved into engine\. Nothing is
// installed on a hash mismatch. Manifest mirrors Vodka v0.7.0
// launcher/src-tauri/src/runtimes.rs (same URLs and pins).
struct RtMember{const char*name;const char*inArchive;const char*sha;};
struct RtPackage{const char*id;const char*title;const char*detail;const char*folder;
 const char*url;const char*pin;bool files;vector<RtMember> members;};
static vector<RtPackage> rtPackages(){
 return {
  {"agility","Direct3D 12 Agility SDK 1.620.2","Microsoft Direct3D 12 runtime.","D3D12",
   "https://api.nuget.org/v3-flatcontainer/microsoft.direct3d.d3d12/1.620.2/microsoft.direct3d.d3d12.1.620.2.nupkg","",false,
   {{"D3D12Core.dll","build/native/bin/x64/D3D12Core.dll","70a6d47d335b4a15180544c01a35b84474522a369dc582d85fe057313a3aeaa0"},
    {"LICENSE.txt","LICENSE.txt","c30b054818f141f016901bbb6260069bed3bdb0ee30bbad52f389258ec1a50af"}}},
  {"sdl","SDL3 3.4.20","Window and controller support.","",
   "https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20-win32-x64.zip","",false,
   {{"SDL3.dll","SDL3.dll","66844f10251cc1c10619ed5d8e4e3224f564900ee6d69ba87d63de782addae40"},
    {"sdl3-license.txt","LICENSE.txt","1c040b8271b37e5076359f8fd54240e371114112924d2df81ef87c7d6a1dfdfd"}}},
  {"dlss","NVIDIA DLSS 310.9.16","DLSS upscaling for GeForce RTX.","dlss",
   "https://github.com/NVIDIA/DLSS/raw/9981c6350dc58c0ce21f024fd65e31e851c31689/lib/Windows_x86_64/rel","",true,
   {{"nvngx_dlss.dll","","d00b5b0ab29c3ca101b70c3a5ecb3a01b7ef33766a3383a28a18623083e6123e"}}},
  {"dlss-rr","NVIDIA DLSS Ray Reconstruction","Denoises ray tracing. Needs nvngx_dlssd.dll.","dlss",
   "https://github.com/NVIDIA/DLSS/raw/9981c6350dc58c0ce21f024fd65e31e851c31689/lib/Windows_x86_64/rel","",true,
   {{"nvngx_dlssd.dll","","b49435ae346f227feafe7bbe937d88277ea0ee7323975ec06488f377fdb46cee"}}},
  {"streamline","NVIDIA Streamline 2.14.16","DLSS frame generation + Reflex.","streamline",
   "https://github.com/NVIDIA-RTX/Streamline/releases/download/v2.14.16/streamline-sdk-v2.14.16.zip",
   "32041e51db0cab709a271b72a352281b690c2abbd669a827809401a5dd23956b",false,
   {{"sl.interposer.dll","bin/x64/sl.interposer.dll","b1d7395aebd7b9722841d64dcf7433680020b6a8e421f851c16d5ba0c2182edf"},
    {"sl.common.dll","bin/x64/sl.common.dll","38eea3b4209afc455636ea372b5933d65fcc13becec6c84d101dcfc4d8648f75"},
    {"sl.dlss_g.dll","bin/x64/sl.dlss_g.dll","3ed9538df724993bea8a050195a6a78b9c8c8a566d5b05ade477aab3c390e90f"},
    {"sl.reflex.dll","bin/x64/sl.reflex.dll","443577e869352436ff7ec8f4d9c90418d3e95368436ce219261e0f4f07a38122"},
    {"sl.pcl.dll","bin/x64/sl.pcl.dll","5698c38e722318681f215c9fe68e45b9bedd51378acc699d8eee26e961e57770"},
    {"nvngx_dlssg.dll","bin/x64/nvngx_dlssg.dll","8d59d49b36410dd6b62fef2503a5871d347415bd85d943fa0848563a95dd50c7"}}},
  {"fsr","AMD FidelityFX 2.4.0","FSR upscaling and 2x frame generation.","fsr",
   "https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK/raw/7539ae8b6568ad29ed78a753404351daf3b5cca7/Kits/FidelityFX/signedbin","",true,
   {{"amd_fidelityfx_loader_dx12.dll","","e2191d3c0828be45eb8affd4e3ec0378f2293adc345b772a7170edcf3b021ecb"},
    {"amd_fidelityfx_upscaler_dx12.dll","","aad4fccccb29084a655f9a4f9f613bd22c8c03fb4a0f8840148cc6543b4ccace"},
    {"amd_fidelityfx_framegeneration_dx12.dll","","e6843252f58b0341a0d80f6a20bc0d840643ee95bc48c22cac08745344577bb6"}}},
  {"xess","Intel XeSS 3.0.2","XeSS upscaling and frame generation.","xess",
   "https://github.com/intel/xess/releases/download/v3.0.2/XeSS_SDK_3.0.2.zip",
   "88b8a373f30e33f3558a77a93e634f11b8132fc3047ea1a8edeead32b8471990",false,
   {{"libxess.dll","bin/libxess.dll","251659dd84a3e84de67c886a4186e01f3eca49b00641906fe38bb6b807e5d5b7"},
    {"libxess_fg.dll","bin/libxess_fg.dll","ec5e0c65e075570c6ede72618bb666d0be0c2e10b2ea9762c0fe8cb8e375ab27"},
    {"libxell.dll","bin/libxell.dll","d2030dcd694fda8f2ec7e044b13e6db8f0b56d4ba9113a5efad334e3f3ded8c7"},
    {"LICENSE.txt","LICENSE.txt","784be42c39a4a4d03cf85d88e15e59d75828fca773ce45b8dbfffbd7eaf208df"}}},
  {"dlss-int8","DLSS INT8 Accelerator 0.4.3","For RTX 20/30 only. Not needed on RTX 50.","dlss-int8",
   "https://github.com/sdli1995/dlssg_for_sm86/releases/download/0.4.3-bugfix2/dlssg-release-0.4.3-bugfix2-x64.zip",
   "032735c063d372d52961ca4583d449fa2f800be74d5d6373da3ee9b574bc0860",false,
   {{"dlssg_sm86.dll","version.dll","898190fe1521027cd6b3a2a881a2558a993be7dbf9c94ec90c6128e36f634a56"},
    {"dlssg_sm86\\backend\\sm86_backend.dll","dlssg_sm86/backend/sm86_backend.dll","2e73ff16db16cf75bd9aecfdbe918520c112db4595572602bab0be311e472fdb"},
    {"dlssg_sm86\\kernels\\fg_kernels.dll","dlssg_sm86/kernels/fg_kernels.dll","1b98a185873edefbfac0fbc2874b1da85289b84c963d340f87c7cc5e7eaff7b3"},
    {"dlssg_sm86\\runtime\\nvngx_dlssg.dll","dlssg_sm86/runtime/nvngx_dlssg.dll","cadee1aa6db3907babdc3285da2aebc4553d92b89c38ba3eae8abd8bba1bea72"},
    {"dlssg_sm86\\sr\\nvngx_dlss.dll","dlssg_sm86/sr/nvngx_dlss.dll","858ccff96360c3098db9264cd6f13d04a027e09b6ce7ad5bbc297570e824b4f2"},
    {"dlssg_sm86\\sr\\sr_kernels.dll","dlssg_sm86/sr/sr_kernels.dll","da77fb2ee39137145545511b68a179c85942b32615ddc615dcc4807a9c48801c"},
    {"dlssg_sm86\\rr\\nvngx_dlssd.dll","dlssg_sm86/rr/nvngx_dlssd.dll","8be37e0da7a04852a84e45315f7d231ca59a3c3c71f6b4ea9680e883966b3cbf"},
    {"dlssg_sm86\\rr\\rr_kernels.dll","dlssg_sm86/rr/rr_kernels.dll","66450c1e516c8341323adb95eb4b872b8165ee6bec0edc0c7919368c94d4cc7a"},
    {"THIRD_PARTY_NOTICES.txt","THIRD_PARTY_NOTICES.txt","4963071aad4988b4b2323a35eb36ae0fbb23faba3d50be03cf0d85313f5206b9"}}},
  {"mfg","Universal MFG-Unlocker 1.7.3","For RTX 20/30/40 only. Not needed on RTX 50.","mfg",
   "https://github.com/dashdogy/MFG-Unlocker/releases/download/v1.7.3/MFGUnlocker-v1.7.3.zip",
   "004a22747fd00aa0ea906b5d9a6f2f7ef35578631b7f3849da73cba811cd1222",false,
   {{"MFGUnlocker.dll","MFGUnlocker.dll","ae31d1d40ad47c017e7a61c94b40ee828475ebc544bf4a84711c70b7fa46db7c"}}},
 };
}
// state: 0 unknown, 1 installed (hash verified), 2 missing, 3 busy, 4 error
struct RtState{volatile int state=0;volatile int pct=-1;string msg;};
static vector<RtState> g_rt(9);
static volatile bool g_rtBusy=false,g_rtScanned=false;
static CRITICAL_SECTION g_rtLock;
static void rtSet(int i,int state,int pct,const string&msg){
 EnterCriticalSection(&g_rtLock);
 g_rt[i].state=state;g_rt[i].pct=pct;g_rt[i].msg=msg;
 LeaveCriticalSection(&g_rtLock);
 if(g_h)InvalidateRect(g_h,NULL,FALSE);
}
static string rtDest(const RtPackage&p,const RtMember&m){
 string d=engineDir();
 if(p.folder[0])d+="\\"+string(p.folder);
 return d+"\\"+m.name;
}
static void mkDirs(string path){ // create every parent folder of a file path
 size_t i=0;
 while((i=path.find('\\',i))!=string::npos){CreateDirectoryA(path.substr(0,i).c_str(),NULL);i++;}
}
static bool rtInstalled(const RtPackage&p){
 for(auto&m:p.members){
   string d=rtDest(p,m);
   if(!exists(d))return false;
   string h=sha256File(d);
   string want=m.sha;for(auto&c:want)c=tolower((unsigned char)c);
   if(h!=want)return false;
 }
 return true;
}
static DWORD WINAPI rtScanThread(LPVOID){
 auto pkgs=rtPackages();
 for(int i=0;i<(int)pkgs.size();i++){
   if(g_rt[i].state==3)continue;
   rtSet(i,rtInstalled(pkgs[i])?1:2,-1,"");
 }
 g_rtScanned=true;if(g_h)InvalidateRect(g_h,NULL,FALSE);
 return 0;
}
static void rtLockInit(){static bool init=false;if(!init){InitializeCriticalSection(&g_rtLock);init=true;}}
static void rtScan(){rtLockInit();CreateThread(NULL,0,rtScanThread,NULL,0,NULL);}
// Download url to a memory buffer with progress (official HTTPS only).
static bool rtDownload(int idx,const string&url,vector<unsigned char>&out,string&err){
 HINTERNET net=InternetOpenA("GTA-VI-MENA-Runtimes",INTERNET_OPEN_TYPE_PRECONFIG,NULL,NULL,0);
 if(!net){err="No connection";return false;}
 string headers="User-Agent: GTA-VI-MENA\r\n";
 HINTERNET req=InternetOpenUrlA(net,url.c_str(),headers.c_str(),(DWORD)headers.size(),
   INTERNET_FLAG_RELOAD|INTERNET_FLAG_NO_CACHE_WRITE|INTERNET_FLAG_SECURE,0);
 if(!req){InternetCloseHandle(net);err="Download failed - check connection";return false;}
 DWORD code=0,sz=sizeof(code);
 HttpQueryInfoA(req,HTTP_QUERY_STATUS_CODE|HTTP_QUERY_FLAG_NUMBER,&code,&sz,NULL);
 if(code!=200){InternetCloseHandle(req);InternetCloseHandle(net);
   err="Server answered "+to_string(code);return false;}
 DWORD total=0;sz=sizeof(total);
 HttpQueryInfoA(req,HTTP_QUERY_CONTENT_LENGTH|HTTP_QUERY_FLAG_NUMBER,&total,&sz,NULL);
 unsigned char buf[262144];DWORD rd=0;long long got=0;int lastPct=-1;
 while(InternetReadFile(req,buf,sizeof(buf),&rd)&&rd){
   out.insert(out.end(),buf,buf+rd);got+=rd;
   if(got>512ll*1024*1024){err="File too large";InternetCloseHandle(req);InternetCloseHandle(net);return false;}
   if(total){int pct=(int)(got*100/total);
     if(pct!=lastPct){lastPct=pct;
       char mb[96];sprintf(mb,"Downloading %.0f / %.0f MB",got/1048576.0,total/1048576.0);
       rtSet(idx,3,pct,mb);}}
 }
 InternetCloseHandle(req);InternetCloseHandle(net);
 if(total&&got!=(long long)total){err="Download incomplete - try again";return false;}
 return true;
}
static string sha256Mem(const vector<unsigned char>&data){
 BCRYPT_ALG_HANDLE alg=NULL;BCRYPT_HASH_HANDLE hash=NULL;
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)!=0)return "";
 DWORD objLen=0,cb=0;
 BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&objLen,sizeof(objLen),&cb,0);
 vector<BYTE> obj(objLen);
 if(BCryptCreateHash(alg,&hash,obj.data(),objLen,NULL,0,0)!=0){BCryptCloseAlgorithmProvider(alg,0);return "";}
 size_t off=0;
 while(off<data.size()){size_t n=min<size_t>(data.size()-off,1<<20);
   BCryptHashData(hash,(PUCHAR)data.data()+off,(DWORD)n,0);off+=n;}
 BYTE dig[32];BCryptFinishHash(hash,dig,32,0);
 BCryptDestroyHash(hash);BCryptCloseAlgorithmProvider(alg,0);
 char hex[65];for(int i=0;i<32;i++)sprintf(hex+i*2,"%02x",dig[i]);hex[64]=0;
 return hex;
}
static bool writeFileAtomic(const string&dest,const vector<unsigned char>&data){
 mkDirs(dest);
 string tmp=dest+".mena-tmp";
 HANDLE fh=CreateFileA(tmp.c_str(),GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
 if(fh==INVALID_HANDLE_VALUE)return false;
 size_t off=0;bool ok=true;
 while(off<data.size()){DWORD wr=0;
   if(!WriteFile(fh,data.data()+off,(DWORD)min<size_t>(data.size()-off,1<<20),&wr,NULL)||!wr){ok=false;break;}
   off+=wr;}
 CloseHandle(fh);
 if(!ok){DeleteFileA(tmp.c_str());return false;}
 if(!MoveFileExA(tmp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
   DeleteFileA(tmp.c_str());return false;}
 return true;
}
static bool rtInstallOne(int idx){
 auto pkgs=rtPackages();const RtPackage&p=pkgs[idx];
 rtSet(idx,3,0,"Downloading...");
 vector<pair<string,vector<unsigned char>>> staged; // dest, bytes
 string err;
 if(p.files){
   for(auto&m:p.members){
     vector<unsigned char> data;
     if(!rtDownload(idx,string(p.url)+"/"+m.name,data,err)){rtSet(idx,4,-1,err);return false;}
     rtSet(idx,3,100,"Verifying...");
     string want=m.sha;for(auto&c:want)c=tolower((unsigned char)c);
     if(sha256Mem(data)!=want){rtSet(idx,4,-1,"Hash mismatch - not installed");return false;}
     staged.push_back({rtDest(p,m),move(data)});
   }
 }else{
   vector<unsigned char> zip;
   if(!rtDownload(idx,p.url,zip,err)){rtSet(idx,4,-1,err);return false;}
   rtSet(idx,3,100,"Verifying...");
   if(p.pin[0]){
     string want=p.pin;for(auto&c:want)c=tolower((unsigned char)c);
     if(sha256Mem(zip)!=want){rtSet(idx,4,-1,"Archive hash mismatch - not installed");return false;}
   }
   for(auto&m:p.members){
     vector<unsigned char> data;
     if(!zipExtract(zip,m.inArchive,data)){rtSet(idx,4,-1,string("Missing in archive: ")+m.inArchive);return false;}
     string want=m.sha;for(auto&c:want)c=tolower((unsigned char)c);
     if(sha256Mem(data)!=want){rtSet(idx,4,-1,"Hash mismatch - not installed");return false;}
     staged.push_back({rtDest(p,m),move(data)});
   }
 }
 rtSet(idx,3,100,"Installing...");
 for(auto&s:staged){
   if(!writeFileAtomic(s.first,s.second)){
     rtSet(idx,4,-1,"Could not write file - close the game first");return false;}
 }
 rtSet(idx,1,-1,"Installed");
 return true;
}
struct RtJob{int idx;}; // idx -1 = all missing
static DWORD WINAPI rtInstallThread(LPVOID lp){
 int idx=((RtJob*)lp)->idx;delete (RtJob*)lp;
 if(idx>=0)rtInstallOne(idx);
 else{
   auto pkgs=rtPackages();
   for(int i=0;i<(int)pkgs.size();i++){
     // skip the RTX 20/30/40-only packs in "download all": this card
     // (RTX 50) does not need them and they must stay off.
     string id=pkgs[i].id;
     if(id=="dlss-int8"||id=="mfg")continue;
     if(g_rt[i].state==1)continue;
     rtInstallOne(i);
   }
 }
 g_rtBusy=false;
 toast("Runtimes updated");
 if(g_h)InvalidateRect(g_h,NULL,FALSE);
 return 0;
}
static void rtInstall(int idx){
 if(g_rtBusy){toast("A runtime download is already running");return;}
 if(g_running){toast("Close the game first");return;}
 g_rtBusy=true;
 CreateThread(NULL,0,rtInstallThread,new RtJob{idx},0,NULL);
}

static void play(){launchDirect("run \""+gameExe()+"\" --execute --console series-s");}
static void warmup(){g_warmT=GetTickCount();launchDirect("prepare-shaders \""+g_gameDir+"\" --prepare-mode fast",false);toast("Warming up shaders...");}

// ---------- drawing ----------
const float UI_SCALE=0.88f; // slightly smaller UI elements overall
struct Hit{int x,y,w,h,id;}; static vector<Hit> g_hits;
static void hit(int x,int y,int w,int h,int id){if(!g_partialPaint)g_hits.push_back({x,y,w,h,id});}
static void rpath(GraphicsPath&p,float x,float y,float w,float h,float r){
 r=min(r,min(w,h)/2);
 p.AddArc(x,y,r*2,r*2,180,90);p.AddArc(x+w-r*2,y,r*2,r*2,270,90);
 p.AddArc(x+w-r*2,y+h-r*2,r*2,r*2,0,90);p.AddArc(x,y+h-r*2,r*2,r*2,90,90);p.CloseFigure();}
static void rr(Graphics&g,float x,float y,float w,float h,float r,Color fill,Color line){
 GraphicsPath p;rpath(p,x,y,w,h,r);
 SolidBrush b(fill);g.FillPath(&b,&p);
 if(line.GetA()>0){Pen pn(line,1);g.DrawPath(&pn,&p);}}
static void rrGrad(Graphics&g,float x,float y,float w,float h,float r,Color a,Color b,Color line){
 GraphicsPath p;rpath(p,x,y,w,h,r);
 LinearGradientBrush br(PointF(x,y),PointF(x,y+h),a,b);g.FillPath(&br,&p);
 if(line.GetA()>0){Pen pn(line,1);g.DrawPath(&pn,&p);}}
static void shadow(Graphics&g,float x,float y,float w,float h,float r){
 rr(g,x+2,y+5,w,h,r,C(0,0,0,16),C(0,0,0,0));
 rr(g,x+1,y+2,w,h,r,C(0,0,0,10),C(0,0,0,0));}
static Font* font(float sz,bool bold=false){
 static map<int,Font*> cache; int k=(int)(sz*10)*2+(bold?1:0);
 auto it=cache.find(k); if(it!=cache.end())return it->second;
 // Prefer Segoe UI; fallback keeps text visible on systems missing the font
 Font*f=new Font(L"Segoe UI",sz,bold?FontStyleBold:FontStyleRegular,UnitPixel);
 if(f->GetLastStatus()!=Ok){delete f;f=new Font(L"Segoe UI Variable",sz,bold?FontStyleBold:FontStyleRegular,UnitPixel);}
 if(f->GetLastStatus()!=Ok){delete f;f=new Font(L"Arial",sz,bold?FontStyleBold:FontStyleRegular,UnitPixel);}
 cache[k]=f; return f;}
// Proper UTF-8 → wide conversion (old begin/end version broke any non-ASCII text)
static wstring ws(const string&s){
 if(s.empty())return L"";
 int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),(int)s.size(),NULL,0);
 if(n<=0){ // fallback for pure ANSI
  wstring w; w.reserve(s.size());
  for(unsigned char c:s) w.push_back((wchar_t)c);
  return w;}
 wstring w(n,0);
 MultiByteToWideChar(CP_UTF8,0,s.c_str(),(int)s.size(),&w[0],n);
 return w;}
static void tx(Graphics&g,float x,float y,const string&s,float sz,Color c,bool bold=false){
 Font*f=font(sz,bold);SolidBrush b(c);
 StringFormat sf; sf.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsMeasureTrailingSpaces);
 sf.SetAlignment(StringAlignmentNear); sf.SetLineAlignment(StringAlignmentNear);
 g.DrawString(ws(s).c_str(),-1,f,PointF(x,y),&sf,&b);}
static float tw(Graphics&g,const string&s,float sz,bool bold=false){
 static map<string,float> cache; string k=s+"|"+to_string((int)(sz*10))+(bold?"b":"");
 auto it=cache.find(k); if(it!=cache.end())return it->second;
 Font*f=font(sz,bold);RectF r;
 StringFormat sf; sf.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsMeasureTrailingSpaces);
 g.MeasureString(ws(s).c_str(),-1,f,PointF(0,0),&sf,&r);
 if(cache.size()>600)cache.clear(); cache[k]=r.Width; return r.Width;}
static void dot(Graphics&g,float x,float y,float r,Color c){SolidBrush b(c);g.FillEllipse(&b,x-r,y-r,r*2,r*2);}
static void tri(Graphics&g,float x,float y,float w,float h,Color c){
 PointF p[3]={{x,y},{x,y+h},{x+w,y+h/2}};SolidBrush b(c);g.FillPolygon(&b,p,3);}

// vector icons, 16px box at x,y
static void icon(Graphics&g,float x,float y,int kind,Color c,float s=1.0f){
 Pen pn(c,1.7f*s);pn.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
 SolidBrush br(c);
 auto L=[&](float x1,float y1,float x2,float y2){g.DrawLine(&pn,x+x1*s,y+y1*s,x+x2*s,y+y2*s);};
 auto E=[&](float ex,float ey,float w,float h){g.DrawEllipse(&pn,x+ex*s,y+ey*s,w*s,h*s);};
 auto Rc=[&](float ex,float ey,float w,float h){g.DrawRectangle(&pn,x+ex*s,y+ey*s,w*s,h*s);};
 switch(kind){
  case 0: Rc(1,1,14,14);L(8,1,8,15);L(1,8,15,8);break;                       // library
  case 1: {GraphicsPath p;PointF pts[4]={{x+8*s,y},{x+13*s,y+8*s},{x+10*s,y+15*s},{x+5*s,y+15*s}};
           p.AddBezier(pts[0],PointF(x+13*s,y+5*s),PointF(x+14*s,y+10*s),pts[2]);
           p.AddBezier(pts[2],PointF(x+8*s,y+13*s),PointF(x+3*s,y+12*s),PointF(x+3*s,y+8*s));
           p.AddBezier(PointF(x+3*s,y+8*s),PointF(x+3*s,y+5*s),PointF(x+6*s,y+4*s),pts[0]);
           g.DrawPath(&pn,&p);}break;                                        // flame
  case 2: L(2,14,10,6);E(9,1,6,6);L(11,3,13,5);break;                        // wrench
  case 3: E(4,4,8,8);dot(g,x+8*s,y+8*s,1.6f*s,c);
          for(int i=0;i<8;i++){double a=i*3.14159/4;L(8+cos(a)*6,8+sin(a)*6,8+cos(a)*7.6,8+sin(a)*7.6);}break; // gear
  case 4: E(2,2,10,10);L(11,11,15,15);break;                                 // search
  case 5: Rc(1,3,14,11);dot(g,x+5*s,y+6.5f*s,1.4f*s,c);L(1,13,6,8);L(6,8,9,11);L(9,11,12,8);L(12,8,15,12);break; // picture
  case 6: E(3,3,10,10);for(int i=0;i<8;i++){double a=i*3.14159/4;L(8+cos(a)*7,8+sin(a)*7,8+cos(a)*8.6,8+sin(a)*8.6);}break; // sun
  case 7: L(2,5,14,5);L(2,11,14,11);dot(g,x+6*s,y+5*s,2.2f*s,c);dot(g,x+11*s,y+11*s,2.2f*s,c);break; // sliders
  case 8: E(1,1,14,14);L(8,11,8,7);dot(g,x+8*s,y+4.5f*s,1.2f*s,c);break;    // info
  case 9: E(1,4,14,9);L(8,13,8,15);L(4,8,7,6);L(7,6,9,9);L(9,9,12,7);break;  // gauge
  case 10:E(1,1,14,14);L(1,8,15,8);E(5,1,6,14);break;                        // globe
  case 11:L(2,6,5,6);L(5,6,9,2);L(9,2,9,14);L(9,14,5,10);L(5,10,2,10);L(2,10,2,6);
          g.DrawArc(&pn,x+10*s,y+4*s,6*s,8*s,-60,120);break;                // sound
  case 12:L(8,2,8,10);L(4,6,8,10);L(12,6,8,10);L(3,13,13,13);break;          // download
  case 13:Rc(1,2,14,11);L(4,10,7,6);L(7,6,9,8);L(9,8,12,5);break;            // panel
  case 14:Rc(1,5,14,8);L(5,7,5,11);L(3,9,7,9);dot(g,x+11*s,y+8*s,1.1f*s,c);dot(g,x+13*s,y+10*s,1.1f*s,c);break; // gamepad
  case 15:L(3,8,7,12);L(7,12,13,4);break;                                    // check
  case 16:Rc(1,4,14,10);L(1,7,15,7);L(6,4,8,4);break;                        // folder
  case 17:L(8,3,8,13);L(3,8,13,8);break;                                     // plus
  case 18:L(4,6,8,10);L(8,10,12,6);break;                                    // chevron
  case 19:{GraphicsPath p;p.AddArc(x+2*s,y+2*s,12*s,12*s,60,300);g.DrawPath(&pn,&p);
           tri(g,x+11*s,y+1*s,5*s,5*s,c);}break;                            // refresh
  case 20:L(3,3,13,13);L(13,3,3,13);break;                                   // x
  default:E(1,1,14,14);break;
 }
}
// segmented control with sliding pill; key uniquely identifies the row
static void seg(Graphics&g,float x,float y,const vector<string>&opts,int sel,int base,int key,float h=34){
 vector<float> ws;float total=0;
 for(auto&o:opts){float w=tw(g,o,14.5f,true)+30;ws.push_back(w);total+=w;}
 rr(g,x,y,total,h,9,C(7,13,24),LINE);
 float selX=x;for(int i=0;i<sel;i++)selX+=ws[i];
 float cur=g_pill.count(key)?g_pill[key]:selX;
 cur+=(selX-cur)*0.22f;if(fabsf(selX-cur)<0.4f)cur=selX;else g_dirty=true;g_pill[key]=cur;
 rrGrad(g,cur+3,y+3,ws[sel]-6,h-6,7,mixc(SEL,GREEN,0.12f),SEL,C(0,0,0,0));
 float cx=x;
 for(size_t i=0;i<opts.size();i++){
   float hv=hov(base+(int)i);
   if((int)i!=sel&&hv>0.02f)rr(g,cx+3,y+3,ws[i]-6,h-6,7,mixc(C(7,13,24),C(19,38,62),hv),C(0,0,0,0));
   bool s2=(int)i==sel;
   tx(g,cx+(ws[i]-tw(g,opts[i],14.5f,s2))/2,y+(h-20)/2,opts[i],14.5f,s2?SELTXT:MUT,s2);
   hit((int)cx,(int)y,(int)ws[i],(int)h,base+(int)i);cx+=ws[i];
 }
}
static float segW(Graphics&g,const vector<string>&opts){float t=0;for(auto&o:opts)t+=tw(g,o,14.5f,true)+30;return t;}
static void toggle(Graphics&g,float x,float y,bool on,int id){
 float hv=hov(id);
 rr(g,x,y,44,22,11,on?mixc(SEL,GREEN,0.25f):mixc(C(28,44,66),C(38,58,86),hv),LINE);
 float knobX=x+3+(on?22:0);
 dot(g,knobX+8,y+11,8,C(242,246,252));
 hit((int)x,(int)y,44,22,id);
}
static void btn(Graphics&g,float x,float y,float w,float h,const string&label,int id,int ico=-1,bool primary=false){
 float hv=hov(id);float pr=(g_press==id)?1.5f:0;
 Color fill=primary?mixc(PINK,PINK2,hv):mixc(C(10,19,32,235),C(19,38,62,245),hv);
 Color line=primary?PINK:mixc(LINE,ACC,hv*0.8f);
 if(primary){int glow=(int)(30+40*hv);
   rr(g,x-5,y-5,w+10,h+10,14,C(168,230,184,max(0,glow)),C(0,0,0,0));}
 rr(g,x+pr,y+pr,w-2*pr,h-2*pr,10,fill,line);
 float lx=x+18;
 if(ico>=0){icon(g,lx,y+h/2-8,ico,primary?C(6,18,12):TXT);lx+=26;}
 tx(g,lx,y+h/2-(h>=60?16:10),label,15.5f,primary?C(6,18,12):TXT,true);
 hit((int)x,(int)y,(int)w,(int)h,id);
}

static void drawBanner(Graphics&g,float x,float y,float w,float h){
 int iw=(int)w,ih=(int)h;
 if(!g_bannerCache||g_bannerCacheW!=iw||g_bannerCacheH!=ih){
   if(g_bannerCache)delete g_bannerCache;
   g_bannerCache=new Bitmap(iw,ih,PixelFormat32bppARGB);
   g_bannerCacheW=iw;g_bannerCacheH=ih;
   Graphics bg(g_bannerCache);
   bg.SetInterpolationMode(InterpolationModeHighQualityBicubic);
   if(g_banner){
     float sw=(float)g_banner->GetWidth(),sh=(float)g_banner->GetHeight();
     float scale=max(w/sw,h/sh)*1.04f;
     float dw=sw*scale,dh=sh*scale;
     bg.DrawImage(g_banner,RectF((w-dw)/2,(h-dh)/2,dw,dh));
   }else{
     LinearGradientBrush br(PointF(0,0),PointF(w,h),C(70,30,110),C(240,120,90));
     bg.FillRectangle(&br,0.0f,0.0f,w,h);
   }
   LinearGradientBrush wash(PointF(0,0),PointF(w*0.72f,0),C(5,8,16,242),C(5,8,16,8));
   bg.FillRectangle(&wash,0.0f,0.0f,w*0.82f,h);
   LinearGradientBrush bot(PointF(0,h-70),PointF(0,h),C(5,8,16,0),C(5,8,16,190));
   bg.FillRectangle(&bot,0.0f,h-70.0f,w,70.0f);
   LinearGradientBrush sheen(PointF(0,0),PointF(0,h*0.45f),C(255,255,255,26),C(255,255,255,0));
   bg.FillRectangle(&sheen,0.0f,0.0f,w,h*0.45f);
 }
 shadow(g,x,y,w,h,16);
 GraphicsPath clip;rpath(clip,x,y,w,h,16);
 Region old;g.GetClip(&old);g.SetClip(&clip);
 g.DrawImage(g_bannerCache,RectF(x,y,w,h));
 g.SetClip(&old);
 Pen pn(C(255,255,255,90),1);g.DrawPath(&pn,&clip);
}
static void drawPanel(Graphics&g,float x,float y,float sc,int bgA=128){
 // Panel from screenshot: 300x192 design units, scaled by sc.
 // bgA: background alpha (semi-transparent so the game shows through).
 GraphicsState st=g.Save();
 g.TranslateTransform(x,y); g.ScaleTransform(sc,sc);
 float w=300,h=192;
 // rounded corners (same radius as Overview preview), inset 1px so the
 // anti-aliased edge is not clipped by the overlay bitmap
 rr(g,1,1,w-2,h-2,16,C(5,8,14,bgA),C(86,110,150,235));
 Color pTXT=C(255,255,255),pMUT=C(205,218,238),pDIM=C(172,188,214);
 auto ptx=[&](float px,float py,const string&t,float sz,Color c){
   tx(g,px+1,py+1,t,sz,C(0,0,0,190),true); tx(g,px,py,t,sz,c,true); };
 ptx(16,10,"GTA VI MENA",13.5f,pTXT);
 ptx(w-16-tw(g,"ADVANCED",11.5f,true),10,"ADVANCED",11.5f,pDIM);
 char b[64];
 if(g_liveFps>0) sprintf(b,"%.0f",g_liveFps); else strcpy(b,"--");
 ptx(16,28,b,44,C(110,245,160));
 ptx(16+tw(g,b,44,true)+8,52,"FPS",15,pMUT);
 if(g_liveMs>0) sprintf(b,"FRAME TIME %.1f MS",g_liveMs);
 else if(g_liveFps>0) sprintf(b,"FRAME TIME %.1f MS",1000.0/g_liveFps);
 else strcpy(b,"FRAME TIME -- MS");
 ptx(16,82,b,13,pMUT);
 { // Frame generation status: real state from the engine log while
   // running; before launch, whether the files + setting are ready.
   string fg; Color fc;
   if(g_running&&g_fgOn==1){fg="FG "+fgMult()+" ON";fc=C(110,245,160);}
   else if(g_running&&g_fgOn==0){fg="FG OFF";fc=OV_AMBER;}
   else if(!fgWanted()){fg="FG OFF";fc=pDIM;}
   else if(existsCached(engineDir()+"\\streamline\\sl.interposer.dll")&&existsCached(engineDir()+"\\dlss\\nvngx_dlss.dll")){fg="FG "+fgMult()+" READY";fc=C(110,245,160);}
   else{fg="FG MISSING FILES";fc=OV_AMBER;}
   ptx(w-16-tw(g,fg,13,true),82,fg,13,fc);
 }
 float gx=16,gy=100,gw=w-32,gh=38;
 rr(g,gx,gy,gw,gh,6,C(10,16,28,max(40,bgA*55/100)),C(32,46,70,180));
 // live frame-time (ms) history: 240 samples @33ms, fractional scroll
 // between samples so the green line moves continuously, not in steps.
 // Gaps (0 = no real data) break the line; nothing is invented.
 float mx=50.f; for(int i=0;i<240;i++) mx=max(mx,g_msHist[i]*1.15f);
 float frac=g_lastPush?min(1.f,(GetTickCount()-g_lastPush)/33.f):0.f;
 GraphicsState gst=g.Save();
 GraphicsPath clipG;rpath(clipG,gx+1,gy+1,gw-2,gh-2,5);g.SetClip(&clipG);
 GraphicsPath gp; bool pen=false; float ppx=0,ppy=0;
 for(int i=0;i<240;i++){
   if(g_msHist[i]<=0){pen=false;continue;}
   float px=gx+gw*(i-frac)/239.0f;
   float py=gy+gh-4-(g_msHist[i]/mx)*(gh-10);
   py=max(gy+3,min(gy+gh-3,py));
   if(!pen){gp.StartFigure();gp.AddLine(px,py,px,py);pen=true;}
   else gp.AddLine(ppx,ppy,px,py);
   ppx=px;ppy=py;
 }
 Pen pn(OV_ACC,1.8f);pn.SetLineJoin(LineJoinRound);g.DrawPath(&pn,&gp);
 g.Restore(gst);
 // CPU / GPU / RAM / VRAM: real percentages; -- when a sensor is unavailable.
 struct Bar{const char*n;float pct;Color c;char gb[24];};
 Bar bars[4]={{"CPU",g_cpuPct,OV_CYAN,""},
              {"GPU",g_gpuPct,OV_GREEN,""},
              {"RAM",g_ramPct,C(196,160,255),""},
              {"VRAM",g_vramPct,OV_AMBER,""}};
 if(g_ramTot>0) sprintf(bars[2].gb,"%.1f/%.0f GB",g_ramGB,g_ramTot);
 if(g_vramTot>0&&g_vramPct>=0) sprintf(bars[3].gb,"%.1f/%.0f GB",g_vramGB,g_vramTot);
 float colW=(w-32-3*8)/4.0f;
 for(int i=0;i<4;i++){
   float bx=16+i*(colW+8), by2=146;
   ptx(bx,by2,bars[i].n,10.5f,pDIM);
   char v[16]; if(bars[i].pct>=0) sprintf(v,"%.0f%%",bars[i].pct); else strcpy(v,"--");
   ptx(bx+colW-tw(g,v,11.5f,true),by2-1,v,11.5f,pTXT);
   rr(g,bx,by2+16,colW,5,2.5f,C(30,42,64,190),C(0,0,0,0));
   if(bars[i].pct>=0)
     rr(g,bx,by2+16,colW*max(0.f,min(1.f,bars[i].pct/100.f)),5,2.5f,bars[i].c,C(0,0,0,0));
   if(bars[i].gb[0]) ptx(bx,by2+24,bars[i].gb,9,pDIM);
 }
 g.Restore(st);
}
static void perfOverlay(Graphics&g,float x,float y){ drawPanel(g,x,y,0.9f); }
static bool containsCI(string a,string b){
 for(auto&c:a)c=tolower((unsigned char)c);for(auto&c:b)c=tolower((unsigned char)c);
 return a.find(b)!=string::npos;}
static int changedCount(){return g_changed;}
static void applyPreset(int p){
 // 0 Performance 1 Quality 2 Balanced 3 Cinematic
 if(p==0){g_profile=1;g_cats[1].rows[1].sel=0;g_cats[1].rows[2].sel=0;g_cats[2].rows[0].sel=1;g_cats[3].rows[0].sel=2;}
 if(p==1){g_profile=0;g_cats[1].rows[1].sel=2;g_cats[2].rows[0].sel=0;g_cats[2].rows[1].sel=3;g_cats[3].rows[0].sel=3;}
 if(p==2){g_profile=1;g_cats[1].rows[1].sel=1;g_cats[2].rows[0].sel=0;g_cats[2].rows[1].sel=2;g_cats[3].rows[0].sel=2;}
 if(p==3){g_profile=0;g_cats[0].rows[0].sel=3;g_cats[1].rows[1].sel=3;g_cats[2].rows[0].sel=0;g_cats[2].rows[1].sel=4;g_cats[2].rows[2].sel=4;g_cats[3].rows[0].sel=4;}
 g_changed=p==0?0:6+p*2;save();toast("Preset applied");
}

static void drawRows(Graphics&g,float px,float py,float pw,const vector<pair<int,int>>&rows,float slide){
 float ry=py;
 for(auto&cr:rows){
   int c=cr.first,r=cr.second;Row&row=g_cats[c].rows[r];
   float a=ease(min(1.f,(GetTickCount()-g_pageT)/350.0f));
   float ox=(1-a)*20+slide;
   tx(g,px+26+ox,ry,row.name,15.5f,C(255,255,255),true);
   if(!g_query.empty())tx(g,px+34+ox+tw(g,row.name,15.5f,true),ry+1," - "+g_cats[c].name,12,C(118,134,160));
   if(!row.desc.empty())tx(g,px+26+ox,ry+23,row.desc,13,C(168,182,205));
   float sw=segW(g,row.opts);
   seg(g,px+pw-sw-26+ox,ry-2,row.opts,row.sel,1000+c*100+r*10,c*10+r);
   ry+=68;
   // subtle separator
   rr(g,px+26,ry-14,pw-52,1,0,C(255,255,255,28),C(0,0,0,0));
 }
}
static void draw(HWND hwnd){
 PAINTSTRUCT ps;HDC dc0=BeginPaint(hwnd,&ps);RECT rc;GetClientRect(hwnd,&rc);
 int W=(int)(rc.right/UI_SCALE),H=(int)(rc.bottom/UI_SCALE);
 if(!g_bufDC||g_bufW!=rc.right||g_bufH!=rc.bottom){
   if(g_bufBmp)DeleteObject(g_bufBmp);
   if(g_bufDC)DeleteDC(g_bufDC);
   g_bufDC=CreateCompatibleDC(dc0);
   g_bufBmp=CreateCompatibleBitmap(dc0,rc.right,rc.bottom);
   g_bufW=rc.right;g_bufH=rc.bottom;
 }
 HDC dc=g_bufDC;HGDIOBJ ob=SelectObject(dc,g_bufBmp);
 Graphics g(dc);g.ScaleTransform(UI_SCALE,UI_SCALE);g.SetSmoothingMode(SmoothingModeAntiAlias);
 g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
 // partial repaint: clip to the invalid region, keep hit list from last full paint
 long long paintArea=(long long)(ps.rcPaint.right-ps.rcPaint.left)*(ps.rcPaint.bottom-ps.rcPaint.top);
 g_partialPaint=paintArea<(long long)rc.right*rc.bottom*9/10;
 if(g_partialPaint)g.SetClip(RectF(ps.rcPaint.left/UI_SCALE,ps.rcPaint.top/UI_SCALE,
   (ps.rcPaint.right-ps.rcPaint.left)/UI_SCALE,(ps.rcPaint.bottom-ps.rcPaint.top)/UI_SCALE));
 else g_hits.clear();
 // ---- GTA VI MENA palette: exact F4 panel / original build colors ----
 Color INK=C(4,8,15),CORAL=C(168,230,184),TEAL=C(159,232,176),WT=C(232,238,246),
       ML=C(138,155,179),DL=C(105,122,148),GLASS=C(10,19,32,218),GLINE=C(28,44,66,235);
 float pageA=ease(min(1.f,(GetTickCount()-g_pageT)/380.0f));
 float rise=(1-pageA)*26;
 // clean solid/gradient background in panel/build colors (no GTA photo),
 // rendered once per window size and blitted (no per-frame gradient cost)
 if(!g_bgCache||g_bgCacheW!=W||g_bgCacheH!=H){
   if(g_bgCache)delete g_bgCache;
   g_bgCache=new Bitmap(W,H,PixelFormat32bppARGB);g_bgCacheW=W;g_bgCacheH=H;
   Graphics bg(g_bgCache);bg.SetSmoothingMode(SmoothingModeAntiAlias);
   LinearGradientBrush bgGrad(PointF(0,0),PointF((float)W,(float)H),C(4,8,15),C(10,19,32));
   bg.FillRectangle(&bgGrad,0,0,W,H);
   SolidBrush glowP(C(168,230,184,12));bg.FillEllipse(&glowP,W*0.58f,-H*0.35f,W*0.62f,H*0.85f);
   SolidBrush glowC(C(28,58,96,16));bg.FillEllipse(&glowC,-W*0.25f,H*0.45f,W*0.55f,H*0.8f);
   {PointF q[4]={{W*0.375f,0},{W*0.425f,0},{W*0.345f,(float)H},{W*0.295f,(float)H}};
    SolidBrush b(CORAL);bg.FillPolygon(&b,q,4);}
   {PointF q[4]={{W*0.425f,0},{W*0.44f,0},{W*0.36f,(float)H},{W*0.345f,(float)H}};
    SolidBrush b(TEAL);bg.FillPolygon(&b,q,4);}
 }
 g.DrawImage(g_bgCache,0,0,W,H);
 // brand
 rr(g,44,36,64,64,18,CORAL,C(0,0,0,0));
 tx(g,60,52,"VI",32,C(6,18,12),true);
 tx(g,124,42,"GTA VI",27,WT,true);
 tx(g,124,76,"M E N A",17,TEAL,true);
 // top floating nav pill
 const char*nav[]={"PLAY","WARM-UP","MODS","SETTINGS","RUNTIMES"};
 float navW=770,navX=W-navW-330,navY=30;
 rr(g,navX,navY,navW,56,28,GLASS,GLINE);
 for(int i=0;i<5;i++){
   float x=navX+14+i*150,hv=hov(100+i);
   if(g_page==i)rr(g,x,navY+9,138,38,19,CORAL,C(0,0,0,0));
   else if(hv>0.02f)rr(g,x,navY+9,138,38,19,C(255,255,255,(int)(26*hv)),C(0,0,0,0));
   tx(g,x+(138-tw(g,nav[i],15.5f,true))/2,navY+18,nav[i],15.5f,g_page==i?C(6,18,12):WT,true);
   hit((int)x,(int)navY+9,138,38,100+i);
 }
 if(g_updAvail){
   float uw=250;float ux=W-290-uw-16;
   rr(g,ux,navY,uw,56,28,CORAL,C(0,0,0,0));
   string ul="NEW UPDATE  "+g_updTag;
   tx(g,ux+(uw-tw(g,ul,15,true))/2,navY+18,ul,15,C(6,18,12),true);
   hit((int)ux,(int)navY,(int)uw,56,600);
 }
 bool pathsOk=pathsOkCached();
 rr(g,W-290,navY,246,56,28,GLASS,GLINE);
 dot(g,W-258,navY+28,5,pathsOk?C(168,230,184):AMBER);
 tx(g,W-240,navY+18,pathsOk?"ENGINE READY":"SETUP NEEDED",15,pathsOk?C(168,230,184):C(232,163,61),true);
 float dockY=H-138;
 if(g_page==0&&g_tab==0){
   // hero
   tx(g,54,168+rise,"VICE CITY",66,WT,true);
   tx(g,54,240+rise,"YOUR WAY.",66,CORAL,true);
   tx(g,56,330+rise,"One launcher. Your settings,",21,ML);
   tx(g,56,360+rise,"your panel, your speedometer.",21,ML);
   // profile cards (Performance first = signature order)
   struct PC{const char*n;const char*d;int id;Color c;};
   PC pcs[2]={{"PERFORMANCE","27 FPS  -  DLSS  -  FG",221,TEAL},
              {"QUALITY","Ray tracing  -  Ultra",220,CORAL}};
   for(int i=0;i<2;i++){
     float y=440+i*104+rise,hv=hov(pcs[i].id);
     bool sel=(i==0&&g_profile==1)||(i==1&&g_profile==0);
     rr(g,54,y,430,86,22,mixc(C(10,19,32,235),C(14,27,44,240),hv),sel?TEAL:GLINE);
     dot(g,98,y+43,20,pcs[i].c);
     icon(g,90,y+35,i==0?9:6,INK,1.0f);
     tx(g,140,y+16,pcs[i].n,20,WT,true);
     tx(g,140,y+48,pcs[i].d,16,ML);
     if(sel)tx(g,400,y+16,"ON",14,TEAL,true);
     hit(54,(int)y,430,86,pcs[i].id);
   }
   // overview / tune switch
   rr(g,54,dockY-58,300,44,22,GLASS,GLINE);
   {float ta=ease(min(1.f,(GetTickCount()-g_tabT)/320.0f));
    float px2=60+(g_tabFrom==1?(1-ta)*150:0);
    rr(g,px2,dockY-52,140,32,16,CORAL,C(0,0,0,0));}
   tx(g,92,dockY-44,"Overview",15,C(6,18,12),true);hit(54,(int)dockY-58,150,44,210);
   tx(g,228,dockY-44,"Tune",15,ML,true);hit(204,(int)dockY-58,150,44,211);
   if(g_cats[4].rows[0].sel==0)perfOverlay(g,W-318,120);
 }
 if(g_page==0&&g_tab==1){
   // settings bottom sheet, categories as horizontal chips
   float tabA=ease(min(1.f,(GetTickCount()-g_tabT)/360.0f));
   float sx=44,sy=118+(1-tabA)*42,sw2=W-88,sh2=dockY-118-70;
   rr(g,sx,sy,sw2,sh2,28,C(10,19,32,242),GLINE);
   tx(g,sx+30,sy+22,"Tune your game",28,WT,true);
   tx(g,sx+30,sy+60,"Every setting stays yours. Search, restore or pick a preset.",15,ML);
   // search
   float qx=sx+sw2-760;
   rr(g,qx,sy+22,330,44,22,C(255,255,255,16),g_searchFocus?CORAL:GLINE);
   icon(g,qx+16,sy+36,4,DL);
   tx(g,qx+42,sy+33,g_query.empty()?"Search settings":g_query,15,g_query.empty()?DL:WT);
   if(g_searchFocus&&(GetTickCount()/530)%2==0)rr(g,qx+44+tw(g,g_query,15),sy+32,1.6f,22,0,WT,C(0,0,0,0));
   hit((int)qx,(int)sy+22,330,44,130);
   btn(g,qx+346,sy+22,130,44,"Restore",212,19);
   btn(g,qx+488,sy+22,142,44,"Presets",213,-1);
   icon(g,qx+596,sy+36,18,WT);
   // overview switch back
   rr(g,sx+sw2-196,sy+74,166,38,19,C(255,255,255,16),GLINE);
   tx(g,sx+sw2-168,sy+83,"< Overview",15,ML,true);hit((int)sx+sw2-196,(int)sy+74,166,38,210);
   char cb[96];sprintf(cb,"%d changes from recommendation",changedCount());
   tx(g,sx+30,sy+86,cb,14,C(232,163,61),true);
   // category chips (two rows)
   float cx=sx+30,cy2=sy+124;
   for(size_t i=0;i<g_cats.size();i++){
     string nm=i==1?"Upscaling & FG":g_cats[i].name;
     float cw=tw(g,nm,14.5f,true)+58;
     if(cx+cw>sx+sw2-30){cx=sx+30;cy2+=52;}
     bool sel=(int)i==g_cat&&g_query.empty();float hv=hov(230+(int)i);
     rr(g,cx,cy2,cw,42,21,sel?CORAL:mixc(C(255,255,255,14),C(255,255,255,34),hv),sel?C(0,0,0,0):GLINE);
     icon(g,cx+16,cy2+13,g_cats[i].icon,sel?C(6,18,12):TEAL);
     tx(g,cx+42,cy2+11,nm,14.5f,sel?C(6,18,12):WT,sel);
     hit((int)cx,(int)cy2,(int)cw,42,230+(int)i);
     cx+=cw+12;
   }
   float py=cy2+62,ph3=sy+sh2-py-18;
   float px=sx+18,pw=sw2-36;
   g_panelX=px;g_panelY=py;g_panelW=pw;g_panelH=ph3;
   rr(g,px,py,pw,ph3,20,C(255,255,255,10),GLINE);
   if(!g_query.empty()){
     tx(g,px+26,py+16,"Search results",19,WT,true);
     vector<pair<int,int>> rows;
     for(size_t c=0;c<g_cats.size();c++)for(size_t r=0;r<g_cats[c].rows.size();r++)
       if(containsCI(g_cats[c].rows[r].name,g_query)||containsCI(g_cats[c].name,g_query))rows.push_back({(int)c,(int)r});
     if(rows.empty())tx(g,px+26,py+64,"No settings match your search.",15,ML);
     else{if(rows.size()>5)rows.resize(5);drawRows(g,px,py+60,pw,rows,0);}
   }else if(g_cat==8){
     tx(g,px+26,py+16,"About",19,WT,true);
     tx(g,px+26,py+52,"GTA VI MENA Launcher",16.5f,WT,true);
     tx(g,px+26,py+78,"Standalone launcher. Your game, saves, shader cache and mods stay untouched.",14,ML);
     struct P{const char*n;string*v;int id;};
     P paths[4]={{"Core folder",&g_runtimeDir,360},{"Game folder",&g_gameDir,361},
                 {"Data directory",&g_dataDir,362},{"Shader cache",&g_cacheDir,363}};
     float yy=py+116;
     for(auto&p:paths){
       bool ok=existsCached(*p.v);
       dot(g,px+34,yy+9,4,ok?C(168,230,184):AMBER);
       tx(g,px+50,yy,p.n,15.5f,WT,true);
       tx(g,px+50,yy+24,masked(*p.v),13,ML);
       if(p.id==360||p.id==363){tx(g,px+pw-140,yy+8,"Built-in",14,C(168,230,184),true);}else btn(g,px+pw-180,yy,154,38,"Change",p.id,16);
       yy+=72;
     }
   }else{
     tx(g,px+26,py+16,g_cats[g_cat].name,19,WT,true);
     vector<pair<int,int>> rows;
     for(size_t r=0;r<g_cats[g_cat].rows.size();r++)rows.push_back({g_cat,(int)r});
     float advCount=(g_cat<(int)g_adv.size())?(float)g_adv[g_cat].size():0;
     float contentH=rows.size()*68+48+(g_advOpen?advCount*68+14:0)+16;
     float viewY=py+52,viewH=ph3-68;
     g_panelMaxScroll=max(0.f,contentH-viewH);
     g_panelScroll=max(0.f,min(g_panelScroll,g_panelMaxScroll));
     size_t hitsBefore=g_hits.size();
     Region oldClip;g.GetClip(&oldClip);
     GraphicsPath clipP;rpath(clipP,px+2,viewY,pw-4,viewH,10);g.SetClip(&clipP);
     float top=viewY+6-g_panelScroll;
     drawRows(g,px,top,pw,rows,0);
     float ay=top+rows.size()*68+8;
     rr(g,px+26,ay-8,pw-52,1,0,C(255,255,255,28),C(0,0,0,0));
     float hvA=hov(240);
     if(hvA>0.02f)rr(g,px+12,ay-2,pw-24,40,10,C(255,255,255,(int)(22*hvA)),C(0,0,0,0));
     tx(g,px+26,ay+8,"Advanced",15,WT,true);
     char ab[8];sprintf(ab,"%d",(int)advCount);
     rr(g,px+116,ay+8,24,18,6,C(58,42,20),C(0,0,0,0));tx(g,px+123,ay+10,ab,12,AMBER,true);
     if(g_advOpen){Pen cp(ML,1.7f);g.DrawLine(&cp,px+pw-44,ay+22,px+pw-36,ay+14);g.DrawLine(&cp,px+pw-36,ay+14,px+pw-28,ay+22);}
     else icon(g,px+pw-44,ay+10,18,ML);
     hit((int)px+12,(int)ay-2,(int)pw-24,40,240);
     if(g_advOpen&&advCount>0){
       float ry=ay+48;
       for(size_t r=0;r<g_adv[g_cat].size();r++){
         Row&row=g_adv[g_cat][r];
         tx(g,px+26,ry,row.name,15.5f,WT,true);
         if(!row.desc.empty())tx(g,px+26,ry+23,row.desc,13,ML);
         float sw3=segW(g,row.opts);
         seg(g,px+pw-sw3-26,ry-2,row.opts,row.sel,2000+g_cat*100+(int)r*10,100+g_cat*10+(int)r);
         ry+=68;
         rr(g,px+26,ry-14,pw-52,1,0,C(255,255,255,28),C(0,0,0,0));
       }
     }
     g.SetClip(&oldClip);
     vector<Hit> kept;
     for(size_t hi=0;hi<g_hits.size();hi++){
       if(hi<hitsBefore){kept.push_back(g_hits[hi]);continue;}
       Hit&hh=g_hits[hi];
       if(hh.y+hh.h>viewY&&hh.y<viewY+viewH)kept.push_back(hh);
     }
     g_hits=kept;
     if(g_panelMaxScroll>0){
       float trackH=viewH-12,thumbH=max(44.f,trackH*viewH/contentH);
       float thumbY=viewY+6+(trackH-thumbH)*(g_panelScroll/g_panelMaxScroll);
       rr(g,px+pw-12,viewY+6,4,trackH,2,C(255,255,255,30),C(0,0,0,0));
       rr(g,px+pw-12,thumbY,4,thumbH,2,TEAL,C(0,0,0,0));
     }
   }
   if(tabA<1){ // fade-in veil over sheet (light: one rect)
     rr(g,sx,sy,sw2,sh2,28,C(4,8,15,(int)(190*(1-tabA))),C(0,0,0,0));
   }
   if(g_presetsOpen){
     float dx=sx+sw2-268,dy=sy+74,dw=238;
     float a=ease(min(1.f,(GetTickCount()-g_pageT)/250.0f));
     rr(g,dx,dy,dw,4*46*a+12,16,C(10,19,32,252),GLINE);
     const char*pn[]={"Performance","Quality","Balanced","Cinematic"};
     const char*pd[]={"Most frames","Best picture","Middle ground","Max everything"};
     for(int i=0;i<4;i++){
       float yy=dy+6+i*46,hv2=hov(400+i);
       if(hv2>0.02f)rr(g,dx+6,yy,dw-12,42,9,C(255,255,255,(int)(24*hv2)),C(0,0,0,0));
       icon(g,dx+18,yy+13,i==0?9:(i==3?6:7),CORAL);
       tx(g,dx+44,yy+5,pn[i],15,WT,true);
       tx(g,dx+44,yy+25,pd[i],12,ML);
       hit((int)dx+6,(int)yy,(int)dw-12,42,400+i);
     }
   }
 }
 if(g_page==1){
   float sx=W*0.42f,sy=150,sw2=W-sx-54;
   tx(g,54,190+rise,"WARM",62,WT,true);tx(g,54,260+rise,"UP.",62,TEAL,true);
   tx(g,56,350+rise,"Prepare shaders before you play,",20,ML);
   tx(g,56,380+rise,"so the city loads smooth.",20,ML);
   rr(g,sx,sy,sw2,520,28,C(10,19,32,238),GLINE);
   struct Step{const char*n;const char*d;};
   Step steps[3]={{"Shader cache","Reuses your existing cache - no rebuild from scratch."},
                  {"Pipelines","Compiles the pipelines the game needs most."},
                  {"Ready to play","Jump straight in with fewer stutters."}};
   float prog=g_warmT?min(1.f,(GetTickCount()-g_warmT)/9000.0f):0;
   for(int i=0;i<3;i++){
     float yy=sy+36+i*104;
     bool done=prog>=(i+1)/3.0f;
     rr(g,sx+30,yy,56,56,16,done?C(40,70,55):C(255,255,255,16),GLINE);
     icon(g,sx+50,yy+20,done?15:1,done?C(168,230,184):ML,1.1f);
     tx(g,sx+112,yy+4,steps[i].n,19,WT,true);
     tx(g,sx+112,yy+34,steps[i].d,14.5f,ML);
   }
   float barY=sy+380;
   rr(g,sx+30,barY,sw2-320,12,6,C(255,255,255,24),C(0,0,0,0));
   if(prog>0)rrGrad(g,sx+30,barY,(sw2-320)*prog,12,6,TEAL,C(168,230,184),C(0,0,0,0));
   char b[64];sprintf(b,g_warmT?"%.0f%%":"Ready",prog*100);
   tx(g,sx+30,barY-32,b,15,TEAL,true);
   btn(g,sx+sw2-262,barY-26,232,58,g_warmT&&prog<1?"Warming up...":"Warm up now",203,1,true);
   tx(g,sx+30,sy+440,"Shader cache",16,WT,true);
   tx(g,sx+30,sy+468,masked(g_cacheDir),13.5f,ML);
   dot(g,sx+36,sy+502,4,existsCached(g_cacheDir)?C(168,230,184):AMBER);
   tx(g,sx+48,sy+494,existsCached(g_cacheDir)?"Cache found - will be reused":"Cache folder not found yet",13.5f,ML);
 }
 if(g_page==2){
   tx(g,54,190+rise,"YOUR",62,WT,true);tx(g,54,260+rise,"MODS.",62,CORAL,true);
   tx(g,56,350+rise,"Installed mods stay exactly as they are.",20,ML);
   bool arabic=existsCached(engineDir()+"\\winmm.dll")||existsCached(g_runtimeDir+"\\winmm.dll");
   struct Mod{string n,d;bool on;int id;bool detected;};
   vector<Mod> mods={
     {"Arabic translation","Full Arabic menus, phone and subtitles.",arabic,500,arabic},
     {"Performance panel","FPS, frame time, CPU / GPU / RAM / VRAM.  F4",g_cats[4].rows[0].sel==0,501,true},
     {"Frame generation","Extra generated frames for a smoother picture.",g_cats[1].rows[2].sel==0,502,true},
     {"Speedometer","Real vehicle speed in game.  F5",g_measure!=0,503,true}};
   float gx=W*0.40f,gy=150,gw=(W-gx-54-22)/2;
   for(size_t i=0;i<mods.size();i++){
     float x=gx+(i%2)*(gw+22),y=gy+(i/2)*240,hv2=hov(510+(int)i);
     rr(g,x,y,gw,218,26,mixc(C(10,19,32,238),C(14,27,44,242),hv2),GLINE);
     // Distinct dark/mint icon tiles per mod card (no yellow/orange):
     // Arabic = deep teal, Performance = deep navy-blue,
     // Frame generation = dark indigo, Speedometer = dark emerald.
     Color tileA[4]={C(18,59,46),C(16,42,68),C(27,35,64),C(18,53,36)};
     Color tileB[4]={C(30,107,79),C(27,79,114),C(46,58,107),C(31,122,77)};
     Color tileI[4]={C(168,230,184),C(143,216,232),C(184,198,255),C(124,242,176)};
     rrGrad(g,x+26,y+26,58,58,16,tileA[i],tileB[i],mixc(tileB[i],tileI[i],0.45f));
     icon(g,x+47,y+47,i==0?10:(i==1?13:(i==2?9:7)),tileI[i],1.15f);
     tx(g,x+26,y+108,mods[i].n,20,WT,true);
     tx(g,x+26,y+140,mods[i].d,14,ML);
     if(mods[i].detected){rr(g,x+26,y+172,96,22,7,C(40,70,55),C(0,0,0,0));tx(g,x+40,y+175,"INSTALLED",11,C(168,230,184),true);}
     toggle(g,x+gw-76,y+32,mods[i].on,mods[i].id);
   }
   tx(g,gx,gy+500,"Toggles are saved in the launcher. The Arabic translation itself is never touched.",13.5f,DL);
 }
 if(g_page==3){
   tx(g,54,190+rise,"FOLDERS",56,WT,true);tx(g,54,256+rise,"& PATHS.",56,TEAL,true);
   tx(g,56,340+rise,"Paths are reused so saves and",20,ML);
   tx(g,56,370+rise,"shaders stay exactly where they are.",20,ML);
   struct P{const char*n;const char*d;string*v;int id;};
   P paths[4]={{"Core folder","Built-in engine, beside the launcher.",&g_runtimeDir,360},
               {"Game folder","Contains the game files.",&g_gameDir,361},
               {"Data directory","Saves and settings.",&g_dataDir,362},
               {"Shader cache","Compiled shaders and pipeline cache.",&g_cacheDir,363}};
   float sx=W*0.40f,yy=150,sw2=W-sx-54;
   for(auto&p:paths){
     bool ok=existsCached(*p.v);
     rr(g,sx,yy,sw2,104,24,C(10,19,32,238),GLINE);
     rr(g,sx+24,yy+26,52,52,14,C(255,255,255,16),GLINE);
     icon(g,sx+42,yy+44,16,CORAL,1.15f);
     dot(g,sx+100,yy+34,4.5f,ok?C(168,230,184):AMBER);
     tx(g,sx+116,yy+22,p.n,18,WT,true);
     tx(g,sx+116,yy+50,p.d,13.5f,ML);
     string mp=masked(*p.v);if(mp.size()>72)mp="..."+mp.substr(mp.size()-69);
     tx(g,sx+116,yy+74,mp,12.5f,DL);
     if(p.id==360||p.id==363){rr(g,sx+sw2-196,yy+30,172,44,12,C(40,70,55),C(0,0,0,0));tx(g,sx+sw2-140,yy+42,"Built-in",15,C(168,230,184),true);}else btn(g,sx+sw2-196,yy+30,172,44,"Change folder",p.id,16);
     yy+=122;
   }
   btn(g,sx,yy+6,210,48,"Reset settings",223,19);
   btn(g,sx+228,yy+6,220,48,"Open data folder",370,16);
   // Updates section: manual check + status
   float uy=yy+74;
   rr(g,sx,uy,sw2,86,24,C(10,19,32,238),GLINE);
   tx(g,sx+24,uy+16,"Updates",18,WT,true);
   char vb[64];sprintf(vb,"Current version  %s",appVersionStr().c_str());
   tx(g,sx+24,uy+46,vb,13.5f,ML);
   {
     tx(g,sx+300,uy+30,g_updChecking?"Checking...":g_updStatus,14.5f,g_updAvail?C(168,230,184):ML,true);
     if(g_updAvail)btn(g,sx+sw2-424,uy+19,180,48,"View update",600,-1,true);
     btn(g,sx+sw2-232,uy+19,208,48,g_updChecking?"Checking...":"Check for updates",601,1,!g_updChecking);
   }
 }

 if(g_page==4){
   tx(g,54,190+rise,"RUNTIME",56,WT,true);tx(g,54,256+rise,"FILES.",56,TEAL,true);
   tx(g,56,340+rise,"Downloaded from official sources,",20,ML);
   tx(g,56,370+rise,"hash-verified, installed beside",20,ML);
   tx(g,56,400+rise,"the engine. Like Vodka.",20,ML);
   btn(g,56,448,300,54,g_rtBusy?"Downloading...":"Download all missing",720,12,true);
   btn(g,56,518,300,48,"Check installed",721,19);
   tx(g,56,596,"INT8 / MFG are for RTX 20/30/40.",13.5f,DL);
   tx(g,56,620,"Your RTX 50 does not need them.",13.5f,DL);
   auto pkgs=rtPackages();
   float gx=W*0.34f,gy=132,gw=(W-gx-54-18)/2,gh=150;
   for(int i=0;i<(int)pkgs.size();i++){
     float x=gx+(i%2)*(gw+18),y=gy+(i/2)*(gh+14),hv2=hov(730+i);
     rr(g,x,y,gw,gh,22,mixc(C(10,19,32,238),C(14,27,44,242),hv2),GLINE);
     tx(g,x+22,y+16,pkgs[i].title,16.5f,WT,true);
     tx(g,x+22,y+44,pkgs[i].detail,13,ML);
     string fold=string("engine\\")+(pkgs[i].folder[0]?pkgs[i].folder:".");
     tx(g,x+22,y+68,fold,12.5f,DL);
     int st=g_rt[i].state;string msg;
     EnterCriticalSection(&g_rtLock);msg=g_rt[i].msg;LeaveCriticalSection(&g_rtLock);
     const char*badge=st==1?"INSTALLED":st==2?"MISSING":st==3?"WORKING":st==4?"ERROR":"CHECKING";
     Color bc=st==1?C(168,230,184):st==4?C(255,150,150):AMBER;
     rr(g,x+22,y+96,118,24,7,st==1?C(40,70,55):C(58,42,20),C(0,0,0,0));
     tx(g,x+22+(118-tw(g,badge,11.5f,true))/2,y+100,badge,11.5f,bc,true);
     if(st==3&&g_rt[i].pct>=0){
       rr(g,x+152,y+104,gw-152-22,8,4,C(255,255,255,24),C(0,0,0,0));
       rr(g,x+152,y+104,(gw-152-22)*max(0,min(100,(int)g_rt[i].pct))/100.0f,8,4,TEAL,C(0,0,0,0));
       tx(g,x+152,y+82,msg,12.5f,ML);
     }else if(!msg.empty()&&st==4){
       string m=msg;if(m.size()>44)m=m.substr(0,44);
       tx(g,x+152,y+100,m,12.5f,C(255,150,150));
     }else{
       btn(g,x+gw-176,y+92,154,40,st==1?"Reinstall":"Download",700+i,12,st!=1);
     }
   }
 }
 // bottom dock: big circular PLAY + action chips
 rr(g,44,dockY,W-88,104,34,C(10,19,32,228),GLINE);
 float hvP=hov(200),pr=(g_press==200)?2.f:0;
 int glowA=(int)(40+60*hvP);
 dot(g,118,dockY+52,58,g_running?C(110,245,160,glowA):C(246,168,182,glowA));
 dot(g,118,dockY+52,54-pr,g_running?C(120,220,150):CORAL);
 if(g_running){
   DWORD el=g_runStart?GetTickCount()-g_runStart:0;
   if(el<12000){ // launching: spinner only until game is up
     Pen sp(C(6,18,12),3.2f);float ang=(GetTickCount()/3)%360;
     g.DrawArc(&sp,104.0f,dockY+38,28.0f,28.0f,ang,270.0f);
   }else{ // game confirmed running: Stop square icon, no spinning
     SolidBrush stop(C(6,18,12));
     g.FillRectangle(&stop,104.0f,dockY+38,28.0f,28.0f);
   }
 }else tri(g,104,dockY+32,26,40,C(6,18,12));
 tx(g,196,dockY+20,g_running?"RUNNING":"PLAY",34,WT,true);
 if(g_running){
   // Elapsed play timer under RUNNING (clicking still stops the game).
   DWORD el=g_runStart?(GetTickCount()-g_runStart)/1000:0;
   char tb[32];snprintf(tb,sizeof(tb),"%02lu:%02lu:%02lu",
     (unsigned long)(el/3600),(unsigned long)((el/60)%60),(unsigned long)(el%60));
   tx(g,198,dockY+66,tb,17,C(168,230,184),true);
 }else tx(g,198,dockY+66,"Series S  -  Borderless 1080p",15,ML);
 hit(54,(int)dockY+6,360,92,200);
 struct Chip{const char*n;const char*d;int id;};
 Chip chips[4]={{"BENCHMARK","Last 27.3 FPS",201},{"WARM UP","Shaders ready",203},
                {"PANEL  F4","Live performance",131},{"SPEED  F5","Real MPH",132}};
 float chipX=560,chipW=(W-68-chipX-3*18)/4; // chips end inside dock with right margin, no clipping
 for(int i=0;i<4;i++){
   float x=chipX+i*(chipW+18),hv=hov(chips[i].id);
   rr(g,x,dockY+24,chipW,56,18,mixc(C(255,255,255,14),C(255,255,255,34),hv),GLINE);
   tx(g,x+20,dockY+34,chips[i].n,15.5f,WT,true);
   tx(g,x+20,dockY+58,chips[i].d,13.5f,ML);
   hit((int)x,(int)dockY+24,(int)chipW,56,chips[i].id);
 }
 // Update announcement card (announcement only, no in-app download):
 // clicking it opens the GitHub release page.
 if(g_updAvail){
   float uw2=560,ux2=(W-uw2)/2,uy2=dockY-92;
   shadow(g,ux2,uy2,uw2,78,22);
   rr(g,ux2,uy2,uw2,78,22,C(10,19,32,246),C(168,230,184,120));
   dot(g,ux2+34,uy2+39,7,C(168,230,184));
   tx(g,ux2+54,uy2+14,"New update available  "+g_updTag,17,WT,true);
   tx(g,ux2+54,uy2+44,"Click to open the download page",13.5f,ML);
   string vt="View update";
   tx(g,ux2+uw2-24-tw(g,vt,15,true),uy2+28,vt,15,C(168,230,184),true);
   hit((int)ux2,(int)uy2,(int)uw2,78,600);
 }
 // toast
 if(g_toastT&&GetTickCount()-g_toastT<3400){
   float t=(GetTickCount()-g_toastT)/3400.0f;
   float a=t<0.12f?ease(t/0.12f):(t>0.8f?1-(t-0.8f)/0.2f:1);
   float twd=tw(g,g_toast,14.5f,true)+64;
   float txp=W-twd-28,typ=(g_updAvail?dockY-162:dockY-70)+(1-a)*24;
   rr(g,txp,typ,twd,48,14,C(10,19,32,(int)(245*a)),C(255,255,255,(int)(70*a)));
   icon(g,txp+18,typ+16,15,TEAL);
   tx(g,txp+44,typ+14,g_toast,14.5f,C(255,255,255,(int)(255*a)),true);
 }
 BitBlt(dc0,ps.rcPaint.left,ps.rcPaint.top,ps.rcPaint.right-ps.rcPaint.left,ps.rcPaint.bottom-ps.rcPaint.top,dc,ps.rcPaint.left,ps.rcPaint.top,SRCCOPY); g_partialPaint=false;
 SelectObject(dc,ob);EndPaint(hwnd,&ps);g_dirty=false;
}
static void setPage(int p){if(p!=g_page){g_page=p;g_pageT=GetTickCount();save();}}
static void click(int x,int y){
 for(int hi=(int)g_hits.size()-1;hi>=0;hi--){auto&h=g_hits[hi];if(x>=h.x&&x<h.x+h.w&&y>=h.y&&y<h.y+h.h){
   int id=h.id;g_press=id;
   if(id>=100&&id<105){setPage(id-100);if(id==104&&!g_rtScanned)rtScan();}
   else if(id==120)toast("One game library - GTA VI is ready");
   else if(id==130){g_searchFocus=true;if(g_page!=0)setPage(0);}
   else if(id==131||id==132)toast("Nothing new right now");
   else if(id==200)play();
   else if(id==201){toast("Benchmark uses your current settings");play();}
   else if(id==202||id==203)warmup();
   else if(id==204){g_measure=!g_measure;g_cats[4].rows[3].sel=g_measure?0:1;save();toast(g_measure?"Measuring on":"Measuring off");}
   else if(id==210){if(g_tab!=0){g_tabFrom=g_tab;g_tab=0;g_tabT=GetTickCount();g_pageT=GetTickCount();}}
   else if(id==211){if(g_tab!=1){g_tabFrom=g_tab;g_tab=1;g_tabT=GetTickCount();g_pageT=GetTickCount();}}
   else if(id==212||id==223){buildCats();g_profile=1;g_changed=0;save();toast("Settings restored");}
   else if(id==213){g_presetsOpen=!g_presetsOpen;g_pageT=GetTickCount();}
   else if(id==220){g_profile=0;save();toast("Quality profile");}
   else if(id==221||id==222){g_profile=1;save();toast("Performance profile");}
   else if(id==240){g_advOpen=!g_advOpen;if(g_advOpen)g_panelScroll=1e9f;g_dirty=true;}
   else if(id>=230&&id<239){g_cat=id-230;g_query.clear();g_panelScroll=0;g_pageT=GetTickCount();save();}
   else if(id==361||id==362){
     string*dst=id==360?&g_runtimeDir:(id==361?&g_gameDir:(id==362?&g_dataDir:&g_cacheDir));
     string d=pickFolder("Select folder");if(!d.empty()){*dst=d;save();toast("Folder saved");}
   }
   else if(id>=700&&id<709)rtInstall(id-700);
   else if(id==720)rtInstall(-1);
   else if(id==721){rtScan();toast("Checking runtimes...");}
   else if(id==600)openUpdatePage();
   else if(id==601){checkUpdates();toast("Checking for updates...");}
   else if(id==370){ShellExecuteA(NULL,"open",g_dataDir.c_str(),NULL,NULL,SW_SHOW);}
   else if(id>=400&&id<404){applyPreset(id-400);g_presetsOpen=false;}
   else if(id==500)toast("Arabic translation is managed by its installer - untouched");
   else if(id==501){g_cats[4].rows[0].sel=g_cats[4].rows[0].sel==0?1:0;save();toast("Panel setting saved");}
   else if(id==502){g_cats[1].rows[2].sel=g_cats[1].rows[2].sel==0?1:0;save();toast("Frame generation setting saved");}
   else if(id==503){g_measure=!g_measure;g_cats[4].rows[3].sel=g_measure?0:1;save();}
   else if(id>=2000){
     int c=(id-2000)/100,r=((id-2000)%100)/10,o=(id-2000)%10;
     if(c<(int)g_adv.size()&&r<(int)g_adv[c].size()&&o<(int)g_adv[c][r].opts.size()){
       g_adv[c][r].sel=o;g_changed=min(14,g_changed+1);if(c==4&&r==0)g_ovScale=0;save();
     }
   }
   else if(id>=1000){
     int c=(id-1000)/100,r=((id-1000)%100)/10,o=(id-1000)%10;
     if(c<(int)g_cats.size()&&r<(int)g_cats[c].rows.size()&&o<(int)g_cats[c].rows[r].opts.size()){
       g_cats[c].rows[r].sel=o;g_changed=min(14,g_changed+1);save();
       if(c==4&&r==3)g_measure=(o==0);
     }
   }
   if(id!=213&&!(id>=400&&id<404))g_presetsOpen=false;
   InvalidateRect(g_h,NULL,FALSE);return;
 }}
 g_searchFocus=false;g_presetsOpen=false;InvalidateRect(g_h,NULL,FALSE);
}
static LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
  case WM_PAINT: draw(h); return 0;
  case WM_ERASEBKGND: return 1;
  case WM_MOUSEMOVE:{
    int mx=(int)(LOWORD(l)/UI_SCALE),my=(int)(HIWORD(l)/UI_SCALE),nh=-1;
    for(int hi=(int)g_hits.size()-1;hi>=0;hi--){auto&hh=g_hits[hi];if(mx>=hh.x&&mx<hh.x+hh.w&&my>=hh.y&&my<hh.y+hh.h){nh=hh.id;break;}}
    if(nh!=g_hover){g_hover=nh;g_dirty=true;SetCursor(LoadCursor(NULL,nh>=0?IDC_HAND:IDC_ARROW));
      TRACKMOUSEEVENT tme{sizeof(tme),TME_LEAVE,h,0};TrackMouseEvent(&tme);}
    return 0;}
  case WM_MOUSELEAVE: g_hover=-1;g_dirty=true; return 0;
  case WM_MOUSEWHEEL:{
    POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(h,&pt);
    int mx=(int)(pt.x/UI_SCALE),my=(int)(pt.y/UI_SCALE);
    if(g_page==0&&g_tab==1&&g_query.empty()&&mx>=g_panelX&&mx<g_panelX+g_panelW&&my>=g_panelY&&my<g_panelY+g_panelH){
      int delta=GET_WHEEL_DELTA_WPARAM(w);
      g_panelScroll=max(0.f,min(g_panelMaxScroll,g_panelScroll-delta*0.45f));
      g_dirty=true;InvalidateRect(h,NULL,FALSE);
    }
    return 0;}
  case WM_LBUTTONDOWN: click((int)(LOWORD(l)/UI_SCALE),(int)(HIWORD(l)/UI_SCALE)); return 0;
  case WM_LBUTTONUP: g_press=-1;g_dirty=true;InvalidateRect(h,NULL,FALSE); return 0;
  case WM_SIZE: g_dirty=true;InvalidateRect(h,NULL,FALSE); return 0;
  case WM_CHAR:
    if(g_searchFocus){
      if(w==8){if(!g_query.empty())g_query.pop_back();}
      else if(w==27){g_query.clear();g_searchFocus=false;}
      else if(w>=32&&w<127&&g_query.size()<40)g_query+=(char)w;
      InvalidateRect(h,NULL,FALSE);
    }
    return 0;
  case WM_KEYDOWN:
    if((GetKeyState(VK_CONTROL)&0x8000)&&(w=='K'||w=='F')){
      g_searchFocus=true;if(g_page!=0)setPage(0);InvalidateRect(h,NULL,FALSE);
    }
    if(w==VK_ESCAPE){g_query.clear();g_searchFocus=false;g_presetsOpen=false;InvalidateRect(h,NULL,FALSE);}
    return 0;
  case WM_ENTERSIZEMOVE: g_sizing=true; return 0;
  case WM_EXITSIZEMOVE: g_sizing=false; g_dirty=true; InvalidateRect(h,NULL,FALSE); return 0;
  case WM_TIMER:{
    // light/fast: repaint only what changed; nothing while dragging the window
    bool full=false; RECT part{0,0,0,0}; bool hasPart=false;
    auto addPart=[&](float x,float y,float w,float hh){
      RECT r{(LONG)(x*UI_SCALE),(LONG)(y*UI_SCALE),(LONG)((x+w)*UI_SCALE),(LONG)((y+hh)*UI_SCALE)};
      if(!hasPart){part=r;hasPart=true;}else UnionRect(&part,&part,&r);};
    for(auto&kv:g_hov){float tgt=(kv.first==g_hover?1.f:0.f);
      if(fabsf(tgt-kv.second)>0.02f){kv.second+=(tgt-kv.second)*0.4f;full=true;}
      else kv.second=tgt;}
    if(g_hover>=0&&g_hov[g_hover]<0.98f){g_hov[g_hover]+=(1-g_hov[g_hover])*0.4f;full=true;}
    DWORD now=GetTickCount(); RECT crc;GetClientRect(h,&crc);
    int Wd=(int)(crc.right/UI_SCALE),Hd=(int)(crc.bottom/UI_SCALE);
    if(now-g_pageT<460||now-g_tabT<460)full=true;                       // page/row transitions
    if(g_toastT&&now-g_toastT<3400)addPart(Wd-560,Hd-280,560,190); // toast only
    if(g_running)addPart(40,Hd-150,430,130);            // RUNNING timer / launching spinner
    if(g_warmT&&(now-g_warmT)<9000&&g_page==1)full=true;
    if(g_searchFocus)full=true;                         // caret blink
    if(g_page==0&&g_tab==0&&g_cats.size()>4&&g_cats[4].rows[0].sel==0){
      // live panel preview at ~15fps, repainting only the panel rect
      static DWORD lastHeavy=0;
      if(now-g_lastSample>=66){g_lastSample=now;bool hv=now-lastHeavy>=500;if(hv)lastHeavy=now;
        sampleStats(hv);addPart(Wd-330,110,300,200);}
    }
    if(g_running&&g_proc&&WaitForSingleObject(g_proc,0)==WAIT_OBJECT_0){
      CloseHandle(g_proc);g_proc=NULL;g_running=false;g_runStart=0;hideOverlay();toast("Game closed");full=true;}
    if(!g_sizing){
      if(full||g_dirty)InvalidateRect(h,NULL,FALSE);
      else if(hasPart)InvalidateRect(h,&part,FALSE);
    }
    return 0;}
  case WM_GETMINMAXINFO:{
    MINMAXINFO*mm=(MINMAXINFO*)l;mm->ptMinTrackSize.x=1400;mm->ptMinTrackSize.y=930;return 0;}
  case WM_APP+41: toggleOverlay(); return 0;
  case WM_APP+42: toggleSpeedo(); return 0;
  case WM_DESTROY: g_ovRunFwd=false; PostQuitMessage(0); return 0;
 }
 return DefWindowProcA(h,m,w,l);
}
static Image* loadBanner(HINSTANCE hi){
 HRSRC r=FindResourceA(hi,MAKEINTRESOURCEA(101),MAKEINTRESOURCEA(10));
 if(!r)return NULL;
 DWORD sz=SizeofResource(hi,r);
 HGLOBAL hg=LoadResource(hi,r);void*data=LockResource(hg);
 HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,sz);
 void*dst=GlobalLock(mem);memcpy(dst,data,sz);GlobalUnlock(mem);
 IStream*st=NULL;
 if(CreateStreamOnHGlobal(mem,TRUE,&st)!=S_OK)return NULL;
 Image*img=Image::FromStream(st);
 return img;
}

// ---------- F4 in-game Overview panel ----------
static HWND g_ov=NULL; static bool g_ovOn=false; 
static float g_cpuHist[60]={0},g_gpuHist[60]={0};
static void sampleStats(bool heavy){
 static ULARGE_INTEGER pi, pk, pu; FILETIME i,k,u;
 if(heavy){
 if(GetSystemTimes(&i,&k,&u)){
   ULARGE_INTEGER ci,ck,cu; ci.LowPart=i.dwLowDateTime;ci.HighPart=i.dwHighDateTime;
   ck.LowPart=k.dwLowDateTime;ck.HighPart=k.dwHighDateTime;cu.LowPart=u.dwLowDateTime;cu.HighPart=u.dwHighDateTime;
   if(pi.QuadPart){ULONGLONG tot=(ck.QuadPart-pk.QuadPart)+(cu.QuadPart-pu.QuadPart);
     if(tot){float v=100.f*(1.f-(float)(ci.QuadPart-pi.QuadPart)/tot);
       v=max(0.f,min(100.f,v));
       g_cpuPct=g_cpuPct<0?v:g_cpuPct*0.4f+v*0.6f;}}
   pi=ci;pk=ck;pu=cu;
 }
 MEMORYSTATUSEX ms{};ms.dwLength=sizeof(ms);
 if(GlobalMemoryStatusEx(&ms)&&ms.ullTotalPhys){
   g_ramTot=ms.ullTotalPhys/1073741824.0;
   g_ramGB=(ms.ullTotalPhys-ms.ullAvailPhys)/1073741824.0;
   g_ramPct=100.f*(float)(g_ramGB/g_ramTot);}
 // VRAM capacity via DXGI (largest dedicated adapter). Usage itself comes
 // from PDH below: QueryVideoMemoryInfo only reports THIS process, so it
 // must never be shown as system VRAM.
 static bool tried=false;
 if(!tried){tried=true;IDXGIFactory1* f=NULL;
   if(SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1),(void**)&f))&&f){
     IDXGIAdapter1* a1=NULL;SIZE_T best=0;
     for(UINT i=0;f->EnumAdapters1(i,&a1)!=DXGI_ERROR_NOT_FOUND;i++){
       DXGI_ADAPTER_DESC1 d{};a1->GetDesc1(&d);
       if(!(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)&&d.DedicatedVideoMemory>best){
         best=d.DedicatedVideoMemory;g_vramTot=best/1073741824.0;}
       a1->Release();}
     f->Release();}}
 // GPU % + system VRAM usage via PDH (same counters Task Manager uses):
 //  GPU %   = per engine-type sum across processes, max over engine types
 //  VRAM    = \GPU Adapter Memory(*)\Dedicated Usage, busiest adapter
 static PDH_HQUERY q=NULL; static PDH_HCOUNTER cEng=NULL,cMem=NULL;
 static bool pdhTried=false;
 if(!pdhTried){pdhTried=true;
   if(PdhOpenQueryA(NULL,0,&q)==ERROR_SUCCESS){
     PdhAddEnglishCounterA(q,"\\GPU Engine(*)\\Utilization Percentage",0,&cEng);
     PdhAddEnglishCounterA(q,"\\GPU Adapter Memory(*)\\Dedicated Usage",0,&cMem);
     PdhCollectQueryData(q);}} // prime rate counters
 if(q&&PdhCollectQueryData(q)==ERROR_SUCCESS){
   if(cEng){
     DWORD sz=0,cnt=0;PdhGetFormattedCounterArrayA(cEng,PDH_FMT_DOUBLE,&sz,&cnt,NULL);
     if(sz){vector<char> buf(sz);
       if(PdhGetFormattedCounterArrayA(cEng,PDH_FMT_DOUBLE,&sz,&cnt,(PDH_FMT_COUNTERVALUE_ITEM_A*)buf.data())==ERROR_SUCCESS){
         map<string,double> byType;
         auto* items=(PDH_FMT_COUNTERVALUE_ITEM_A*)buf.data();
         for(DWORD i=0;i<cnt;i++){
           if(items[i].FmtValue.CStatus!=ERROR_SUCCESS||!items[i].szName)continue;
           string nm=items[i].szName; size_t tp=nm.rfind("engtype_");
           string type=tp==string::npos?"?":nm.substr(tp+8);
           byType[type]+=items[i].FmtValue.doubleValue;}
         double mx=0; for(auto&kv:byType)mx=max(mx,kv.second);
         float v=(float)min(100.0,mx);
         g_gpuPct=g_gpuPct<0?v:g_gpuPct*0.4f+v*0.6f;}}}
   if(cMem){
     DWORD sz=0,cnt=0;PdhGetFormattedCounterArrayA(cMem,PDH_FMT_LARGE,&sz,&cnt,NULL);
     if(sz){vector<char> buf(sz);
       if(PdhGetFormattedCounterArrayA(cMem,PDH_FMT_LARGE,&sz,&cnt,(PDH_FMT_COUNTERVALUE_ITEM_A*)buf.data())==ERROR_SUCCESS){
         LONGLONG mx=0;auto* items=(PDH_FMT_COUNTERVALUE_ITEM_A*)buf.data();
         for(DWORD i=0;i<cnt;i++)
           if(items[i].FmtValue.CStatus==ERROR_SUCCESS)
             mx=max(mx,(LONGLONG)items[i].FmtValue.largeValue);
         if(g_vramTot>0){g_vramGB=mx/1073741824.0;
           g_vramPct=100.f*(float)(g_vramGB/g_vramTot);}}}}
 }
 }
 // Real FPS only. The runtime writes its REAL rendered rate (not the
 // frame-generation shown rate) in two places:
 //   window title: "... | larp 27 fps 37.7 ms/frame 1234 draws/frame"
 //   log line:     "27.3 fps, 37.7 ms/frame (...)"
 // Old parser grabbed the number AFTER "fps" = the ms/frame value, so the
 // panel showed ~39 "FPS" when the game ran at 27 fps / 39 ms. Parse the
 // number BEFORE "fps" plus the ms after it; never any other fps mention.
 g_liveFps=-1; g_liveMs=-1;
 if(g_running){
   struct TitleCtx{float fps,ms;};
   TitleCtx tc{-1,-1};
   EnumWindows([](HWND hw,LPARAM lp)->BOOL{
     char t[512]; int n=GetWindowTextA(hw,t,sizeof(t));
     if(n<=0) return TRUE;
     string low(t); for(auto&ch:low)ch=tolower((unsigned char)ch);
     size_t pos=low.rfind("larp ");
     if(pos==string::npos) return TRUE;
     double fps=0,ms=0;
     if(sscanf(low.c_str()+pos,"larp %lf fps %lf ms/frame",&fps,&ms)==2
        &&fps>=1&&fps<=1000&&ms>0&&ms<1000){
       auto*c=(TitleCtx*)lp; c->fps=(float)fps; c->ms=(float)ms; return FALSE;}
     return TRUE;
   },(LPARAM)&tc);
   if(tc.fps>0){g_liveFps=tc.fps;g_liveMs=tc.ms;}
 }
 static DWORD lastLog=0;
 if(!g_running)g_fgOn=-1;
 if(g_running&&GetTickCount()-lastLog>=1000){lastLog=GetTickCount();
   // Frame generation real state from the engine log (last verdict wins)
   string lp=exeDir()+"\\gta-vi-mena.log";
   HANDLE fh=CreateFileA(lp.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
   if(fh!=INVALID_HANDLE_VALUE){
     LARGE_INTEGER sz{};GetFileSizeEx(fh,&sz);
     LONGLONG want=min<LONGLONG>(sz.QuadPart,262144);
     if(want>0){LARGE_INTEGER off;off.QuadPart=sz.QuadPart-want;
       SetFilePointerEx(fh,off,NULL,FILE_BEGIN);
       string tail((size_t)want,' ');DWORD rd=0;
       if(ReadFile(fh,&tail[0],(DWORD)want,&rd,NULL)&&rd){tail.resize(rd);
         string low=tail;for(auto&ch:low)ch=tolower((unsigned char)ch);
         size_t on=low.rfind("streamline: on; dlss frame generation");
         size_t off2=low.rfind("no dlss frame generation");
         size_t xon=low.rfind("xess frame generation is on");
         if(on!=string::npos||xon!=string::npos){
           size_t best=max(on==string::npos?0:on,xon==string::npos?0:xon);
           g_fgOn=(off2==string::npos||best>off2)?1:0;
         }else if(off2!=string::npos)g_fgOn=0;
       }}
     CloseHandle(fh);
   }
 }
 if(g_running&&g_liveFps<0){
   string lp=exeDir()+"\\gta-vi-mena.log";
   HANDLE fh=CreateFileA(lp.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
   if(fh!=INVALID_HANDLE_VALUE){
     FILETIME ft{}; GetFileTime(fh,NULL,NULL,&ft);
     ULARGE_INTEGER mt; mt.LowPart=ft.dwLowDateTime; mt.HighPart=ft.dwHighDateTime;
     FILETIME nowFt; GetSystemTimeAsFileTime(&nowFt);
     ULARGE_INTEGER nt; nt.LowPart=nowFt.dwLowDateTime; nt.HighPart=nowFt.dwHighDateTime;
     double ageSec=(double)(nt.QuadPart-mt.QuadPart)/10000000.0;
     LARGE_INTEGER sz{}; GetFileSizeEx(fh,&sz);
     if(ageSec<6.0 && sz.QuadPart>0){
       LONGLONG want=min<LONGLONG>(sz.QuadPart,65536);
       LARGE_INTEGER off; off.QuadPart=sz.QuadPart-want;
       SetFilePointerEx(fh,off,NULL,FILE_BEGIN);
       string tail((size_t)want,' '); DWORD rd=0;
       if(ReadFile(fh,&tail[0],(DWORD)want,&rd,NULL)&&rd){
         tail.resize(rd);
         string low=tail; for(auto&ch:low)ch=tolower((unsigned char)ch);
         // last strict "<fps> fps, <ms> ms/frame" occurrence only
         size_t from=0;
         while(true){
           size_t f=low.find(" fps, ",from); if(f==string::npos)break; from=f+6;
           size_t j=f; while(j>0&&(isdigit((unsigned char)low[j-1])||low[j-1]=='.'))j--;
           if(j==f)continue;
           double fps=atof(low.substr(j,f-j).c_str());
           double ms=atof(low.c_str()+f+6);
           if(fps>=1&&fps<=1000&&ms>0&&ms<1000){
             // verify " ms/frame" follows the ms number
             size_t k=f+6; while(k<low.size()&&(isdigit((unsigned char)low[k])||low[k]=='.'))k++;
             if(low.compare(k,9," ms/frame")==0){g_liveFps=(float)fps;g_liveMs=(float)ms;}
           }
         }
       }
     }
     CloseHandle(fh);
   }
 }
 float msNow=g_liveMs>0?g_liveMs:(g_liveFps>0?1000.f/g_liveFps:0);
 memmove(g_msHist,g_msHist+1,sizeof(float)*239);
 g_msHist[239]=msNow; g_lastPush=GetTickCount();
 memmove(g_cpuHist,g_cpuHist+1,sizeof(float)*59);g_cpuHist[59]=max(0.f,g_cpuPct);
 memmove(g_gpuHist,g_gpuHist+1,sizeof(float)*59);g_gpuHist[59]=max(0.f,g_gpuPct);
}
static string optOf(int c,int r){if(c<(int)g_cats.size()&&r<(int)g_cats[c].rows.size())return g_cats[c].rows[r].opts[g_cats[c].rows[r].sel];return "-";}
static void drawOverlay(){
 if(!g_ov)return;
 int szSel=g_adv.size()>4&&!g_adv[4].empty()?g_adv[4][0].sel:1;
 float sc=g_ovScale>0?g_ovScale:(szSel==0?0.72f:(szSel==2?0.98f:0.82f)); // custom wheel/corner size wins over preset
 int W=(int)(300*sc),H=(int)(192*sc);
 int pos=g_cats.size()>4?g_cats[4].rows[1].sel:0;
 RECT wa{};SystemParametersInfoA(SPI_GETWORKAREA,0,&wa,0);
 int x=pos==1?wa.right-W-18:wa.left+18;
 int y=pos==2?wa.bottom-H-18:wa.top+18;
 if(g_ovPosX>-90000&&g_ovPosY>-90000){x=g_ovPosX;y=g_ovPosY;}
 x=max((int)wa.left,min(x,(int)wa.right-W));
 y=max((int)wa.top,min(y,(int)wa.bottom-H));
 Bitmap bmp(W*2,H*2,PixelFormat32bppARGB);Graphics g(&bmp);
 g.SetSmoothingMode(SmoothingModeHighQuality);
 g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 g.Clear(C(0,0,0,0));
 drawPanel(g,0,0,sc*2,150); // semi-transparent, rendered 2x for sharp text
 { // resize grip, bottom-right corner (drag it, or mouse-wheel on panel)
   Pen gp(C(200,215,235,150),2.4f); gp.SetStartCap(LineCapRound); gp.SetEndCap(LineCapRound);
   float gx=W*2-10,gy=H*2-10;
   for(int i=0;i<3;i++){float o=i*9;g.DrawLine(&gp,gx-o,gy,gx,gy-o);} }
 HDC dc=GetDC(NULL);HDC mdc=CreateCompatibleDC(dc);
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;
 bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 void* bits=NULL;HBITMAP hb=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,NULL,0);
 BitmapData bd;Rect rc2(0,0,W*2,H*2);
 if(hb&&bmp.LockBits(&rc2,ImageLockModeRead,PixelFormat32bppARGB,&bd)==Ok){
   // box-downsample 2x -> 1x and premultiply alpha (UpdateLayeredWindow
   // ULW_ALPHA expects premultiplied; raw copy fringed the rounded
   // corners and washed the text out)
   for(int yy2=0;yy2<H;yy2++)for(int xx2=0;xx2<W;xx2++){
     unsigned acc[4]={0,0,0,0};
     for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
       unsigned char*px=(unsigned char*)bd.Scan0+(yy2*2+dy)*bd.Stride+(xx2*2+dx)*4;
       unsigned a=px[3];
       acc[0]+=px[0]*a/255;acc[1]+=px[1]*a/255;acc[2]+=px[2]*a/255;acc[3]+=a;}
     unsigned char*out=(unsigned char*)bits+yy2*W*4+xx2*4;
     out[0]=acc[0]/4;out[1]=acc[1]/4;out[2]=acc[2]/4;out[3]=acc[3]/4;}
   bmp.UnlockBits(&bd);
   HBITMAP ob=(HBITMAP)SelectObject(mdc,hb);
   POINT pt{x,y},src{0,0};SIZE sz{W,H};
   BLENDFUNCTION bf{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
   UpdateLayeredWindow(g_ov,dc,&pt,&sz,mdc,&src,0,&bf,ULW_ALPHA);
   SelectObject(mdc,ob);}
 if(hb)DeleteObject(hb);DeleteDC(mdc);ReleaseDC(NULL,dc);
}
static LRESULT CALLBACK ovProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_TIMER&&g_ovOn&&!g_ovDrag&&!g_ovResize){
   static DWORD lastHeavy=0; DWORD now=GetTickCount();
   bool hv=now-lastHeavy>=500; if(hv)lastHeavy=now;
   sampleStats(hv);drawOverlay();return 0;}
 if(m==WM_MOUSEWHEEL){ // wheel on panel: resize, remembered
   int d=GET_WHEEL_DELTA_WPARAM(w);
   float cur=g_ovScale>0?g_ovScale:(g_adv.size()>4&&!g_adv[4].empty()?(g_adv[4][0].sel==0?0.72f:(g_adv[4][0].sel==2?0.98f:0.82f)):0.82f);
   g_ovScale=max(0.45f,min(1.6f,cur*(d>0?1.07f:0.935f)));
   save();drawOverlay();return 0;}
 if(m==WM_LBUTTONDOWN){ // bottom-right corner = resize, elsewhere = drag
   POINT pt;GetCursorPos(&pt);RECT rc;GetWindowRect(h,&rc);
   if(pt.x>=rc.right-30&&pt.y>=rc.bottom-30){g_ovResize=true;SetCapture(h);return 0;}
   g_dragDX=pt.x-rc.left;g_dragDY=pt.y-rc.top;g_ovDrag=true;
   SetCapture(h);return 0;}
 if(m==WM_MOUSEMOVE&&g_ovResize){
   POINT pt;GetCursorPos(&pt);RECT rc;GetWindowRect(h,&rc);
   g_ovScale=max(0.45f,min(1.6f,(pt.x-rc.left)/300.f));
   drawOverlay();return 0;}
 if(m==WM_MOUSEMOVE&&g_ovDrag){
   POINT pt;GetCursorPos(&pt);
   g_ovPosX=pt.x-g_dragDX;g_ovPosY=pt.y-g_dragDY;
   SetWindowPos(h,HWND_TOPMOST,g_ovPosX,g_ovPosY,0,0,
     SWP_NOSIZE|SWP_NOACTIVATE);return 0;}
 if(m==WM_LBUTTONUP&&(g_ovDrag||g_ovResize)){
   g_ovDrag=false;g_ovResize=false;ReleaseCapture();save(); // remember position + size
   drawOverlay();return 0;}
 if(m==WM_LBUTTONDBLCLK){ // double-click: back to the chosen corner
   g_ovPosX=-99999;g_ovPosY=-99999;save();drawOverlay();return 0;}
 if(m==WM_SETCURSOR){POINT pt;GetCursorPos(&pt);RECT rc;GetWindowRect(h,&rc);
   SetCursor(LoadCursor(NULL,(pt.x>=rc.right-30&&pt.y>=rc.bottom-30)?IDC_SIZENWSE:IDC_SIZEALL));return TRUE;}
 return DefWindowProcA(h,m,w,l);}
static void hideOverlay(){ // game closed/stopped -> panels close with it
 hideSpeedo();
 if(!g_ovOn)return; g_ovOn=false;g_ovDrag=false;g_ovResize=false;
 if(g_ov){KillTimer(g_ov,7);ShowWindow(g_ov,SW_HIDE);}
 if(g_h)InvalidateRect(g_h,NULL,FALSE);}
static void toggleOverlay(){
 g_ovOn=!g_ovOn;
 if(g_ovOn){sampleStats();drawOverlay();
   ShowWindow(g_ov,SW_SHOWNOACTIVATE);
   SetWindowPos(g_ov,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
   SetTimer(g_ov,7,33,NULL);toast("Overview panel on (F4)");}
 else{KillTimer(g_ov,7);ShowWindow(g_ov,SW_HIDE);toast("Overview panel off");}
 if(g_h)InvalidateRect(g_h,NULL,FALSE);
}
static DWORD WINAPI f4Thread(LPVOID){
 bool was=false,was5=false;
 while(!g_ovRunFwd){bool down=(GetAsyncKeyState(VK_F4)&0x8000)!=0;
   if(down&&!was&&g_h)PostMessageA(g_h,WM_APP+41,0,0);
   was=down;
   bool d5=(GetAsyncKeyState(VK_F5)&0x8000)!=0;
   if(d5&&!was5&&g_h)PostMessageA(g_h,WM_APP+42,0,0);
   was5=d5;Sleep(35);}
 return 0;}
static void initOverlay(HINSTANCE hi){
 WNDCLASSA wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=ovProc;wc.hInstance=hi;wc.lpszClassName="GTAVIMENA_OV";wc.hCursor=LoadCursor(NULL,IDC_SIZEALL);
 RegisterClassA(&wc);
 g_ov=CreateWindowExA(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
   "GTAVIMENA_OV","",WS_POPUP,18,18,300,192,NULL,NULL,hi,NULL);
 CreateThread(NULL,0,f4Thread,NULL,0,NULL);
}

// ---------- F5 speedometer (screenshot design) ----------
// Real speed only: the runtime/title/log expose no vehicle speed today
// (checked: title carries fps/ms/draws, log carries fps/ms). We parse
// strict "<n> mph" / "speed=<n> mph|kmh" if a future build/mod writes it;
// otherwise every value shows -- . Nothing is invented. 0-60 timing and
// G are derived from consecutive real speed samples only.
static HWND g_sp=NULL; static bool g_spOn=false,g_spDrag=false,g_spResize=false;
static float g_mph=-1,g_mphDisp=-1,g_gCur=-1,g_gMax60=-1,g_060=-1; static bool g_060run=false;
static void sampleSpeed(){
 static DWORD last=0,lastT=0; static float prev=-1;
 static float gHist[1800]; static DWORD gTime[1800]; static int gN=0;
 static DWORD runStart=0; static bool armed=false;
 DWORD now=GetTickCount(); if(now-last<100)return; last=now;
 float mph=-1;
 if(g_running){
  // In-game companion (mena_speed.luau via VISE): real ENTITY speed
  // written to scripts/.data/mena_speed.json + vise.log MENA_SPEED lines.
  for(string lp:{engineDir()+"\\scripts\\.data\\mena_speed.json",engineDir()+"\\vise.log",g_runtimeDir+"\\scripts\\.data\\mena_speed.json",g_runtimeDir+"\\vise.log"}){
   if(mph>=0)break;
   HANDLE fh=CreateFileA(lp.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
   if(fh==INVALID_HANDLE_VALUE)continue;
   FILETIME ft{};GetFileTime(fh,NULL,NULL,&ft);
   ULARGE_INTEGER mt,nt;mt.LowPart=ft.dwLowDateTime;mt.HighPart=ft.dwHighDateTime;
   FILETIME nf;GetSystemTimeAsFileTime(&nf);nt.LowPart=nf.dwLowDateTime;nt.HighPart=nf.dwHighDateTime;
   LARGE_INTEGER sz{};GetFileSizeEx(fh,&sz);
   if((double)(nt.QuadPart-mt.QuadPart)/1e7<3.0&&sz.QuadPart>0){
    LONGLONG want=min<LONGLONG>(sz.QuadPart,262144);
    LARGE_INTEGER off;off.QuadPart=sz.QuadPart-want;
    SetFilePointerEx(fh,off,NULL,FILE_BEGIN);
    string tail((size_t)want,' ');DWORD rd=0;
    if(ReadFile(fh,&tail[0],(DWORD)want,&rd,NULL)&&rd){tail.resize(rd);
     string low=tail;for(auto&ch:low)ch=tolower((unsigned char)ch);
     size_t from=0;
     while(true){size_t f=low.find("mena_speed",from);if(f==string::npos)break;from=f+10;
      size_t e=low.find(" mph",f);if(e==string::npos||e-f>60)continue;
      size_t j=e;while(j>f&&(isdigit((unsigned char)low[j-1])||low[j-1]=='.'))j--;
      if(j<e){double v=atof(low.substr(j,e-j).c_str());
       if(v>=0&&v<=400)mph=(float)v;}}
     if(mph<0){size_t f=low.rfind("\"mph\"");
      if(f!=string::npos){size_t c=low.find(':',f);
       if(c!=string::npos){double v=atof(low.c_str()+c+1);
        if(v>=0&&v<=400)mph=(float)v;}}}
    }}
   CloseHandle(fh);}

  if(mph<0)EnumWindows([](HWND hw,LPARAM lp)->BOOL{
    char t[512];int n=GetWindowTextA(hw,t,sizeof(t)); if(n<=0)return TRUE;
    string low(t);for(auto&ch:low)ch=tolower((unsigned char)ch);
    size_t f=low.rfind(" mph"); if(f==string::npos)return TRUE;
    size_t j=f;while(j>0&&(isdigit((unsigned char)low[j-1])||low[j-1]=='.'))j--;
    if(j<f){double v=atof(low.substr(j,f-j).c_str());
      if(v>=0&&v<=400){*(float*)lp=(float)v;return FALSE;}}
    return TRUE;},(LPARAM)&mph);
  if(mph<0){ // fresh log tail, strict patterns only
   string lp=exeDir()+"\\gta-vi-mena.log";
   HANDLE fh=CreateFileA(lp.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
   if(fh!=INVALID_HANDLE_VALUE){
    FILETIME ft{};GetFileTime(fh,NULL,NULL,&ft);
    ULARGE_INTEGER mt,nt;mt.LowPart=ft.dwLowDateTime;mt.HighPart=ft.dwHighDateTime;
    FILETIME nf;GetSystemTimeAsFileTime(&nf);nt.LowPart=nf.dwLowDateTime;nt.HighPart=nf.dwHighDateTime;
    LARGE_INTEGER sz{};GetFileSizeEx(fh,&sz);
    if((double)(nt.QuadPart-mt.QuadPart)/1e7<6.0&&sz.QuadPart>0){
     LONGLONG want=min<LONGLONG>(sz.QuadPart,65536);
     LARGE_INTEGER off;off.QuadPart=sz.QuadPart-want;
     SetFilePointerEx(fh,off,NULL,FILE_BEGIN);
     string tail((size_t)want,' ');DWORD rd=0;
     if(ReadFile(fh,&tail[0],(DWORD)want,&rd,NULL)&&rd){tail.resize(rd);
      string low=tail;for(auto&ch:low)ch=tolower((unsigned char)ch);
      size_t from=0;
      while(true){size_t f=low.find(" mph",from);if(f==string::npos)break;from=f+4;
       size_t j=f;while(j>0&&(isdigit((unsigned char)low[j-1])||low[j-1]=='.'))j--;
       if(j<f){double v=atof(low.substr(j,f-j).c_str());
        if(v>=0&&v<=400)mph=(float)v;}}
     }}
    CloseHandle(fh);}}
 }
 g_mph=mph;
 if(mph<0){prev=-1;g_gCur=-1;g_060run=false;armed=false;return;}
 if(prev>=0&&lastT&&now>lastT){
   float dt=(now-lastT)/1000.f;
   if(dt>0.02f&&dt<2.f){
     float g=fabsf((mph-prev)*0.44704f/dt)/9.81f;
     g_gCur=g_gCur<0?g:g_gCur*0.5f+g*0.5f;
     memmove(gHist,gHist+1,sizeof(float)*1799);memmove(gTime,gTime+1,sizeof(DWORD)*1799);
     gHist[1799]=g_gCur;gTime[1799]=now;if(gN<1800)gN++;
     g_gMax60=-1;
     for(int i=1800-gN;i<1800;i++)if(now-gTime[i]<=60000)g_gMax60=max(g_gMax60,gHist[i]);
   }}
 prev=mph;lastT=now;
 if(mph<1.f){armed=true;g_060run=false;}
 else if(armed&&!g_060run){g_060run=true;runStart=now;armed=false;}
 if(g_060run){g_060=(now-runStart)/1000.f;if(mph>=60.f)g_060run=false;}
}
static void drawSpeedo(Graphics&g,float sc){
 GraphicsState st=g.Save();g.ScaleTransform(sc,sc);
 auto ptx=[&](float px,float py,const string&t,float sz,Color c,bool bold=true){
   tx(g,px+1,py+1,t,sz,C(0,0,0,200),bold);tx(g,px,py,t,sz,c,bold);};
 float cx=92,cy=92,r=76;
 Pen track(C(120,200,230,70),3.f);track.SetStartCap(LineCapRound);track.SetEndCap(LineCapRound);
 g.DrawArc(&track,cx-r,cy-r,r*2,r*2,150,240);
 // Smooth numbers: ease the displayed speed toward the real sample so
 // digits/needle glide instead of jumping every 100 ms sample.
 if(g_mph>=0){if(g_mphDisp<0)g_mphDisp=g_mph;else g_mphDisp+=(g_mph-g_mphDisp)*0.35f;
   if(fabsf(g_mph-g_mphDisp)<0.05f)g_mphDisp=g_mph;}else g_mphDisp=-1;
 float frac=g_mphDisp>=0?max(0.f,min(1.f,g_mphDisp/160.f)):0;
 Pen arc(C(110,225,255),3.5f);arc.SetStartCap(LineCapRound);arc.SetEndCap(LineCapRound);
 if(g_mphDisp>=0)g.DrawArc(&arc,cx-r,cy-r,r*2,r*2,150,240*frac);
 if(g_mphDisp>=0){double a=(150+240*frac)*3.14159265/180.0;
   Pen nd(OV_PINK,2.5f);
   g.DrawLine(&nd,(float)(cx+cos(a)*(r-12)),(float)(cy+sin(a)*(r-12)),
                  (float)(cx+cos(a)*(r-2)),(float)(cy+sin(a)*(r-2)));}
 char b[64];
 if(g_mphDisp>=0)sprintf(b,"%.0f",g_mphDisp);else strcpy(b,"--");
 ptx(cx-tw(g,b,52,true)/2,cy-38,b,52,C(255,255,255));
 ptx(cx-tw(g,"MPH",13,true)/2,cy+22,"MPH",13,C(205,218,238));
 ptx(186,42,"0-60 MPH",12,OV_PINK);
 if(g_060>=0)sprintf(b,"%.2f s",g_060);else strcpy(b,"-- s");
 ptx(186,60,b,28,C(255,255,255));
 ptx(186,100,"TIMING",11,C(172,188,214));
 ptx(28,182,"CURRENT",11,C(205,218,238));
 ptx(150,182,"MAX / 60 SEC",11,C(205,218,238));
 if(g_gCur>=0)sprintf(b,"%.2f G",g_gCur);else strcpy(b,"-- G");
 ptx(28,198,b,22,OV_GREEN);
 if(g_gMax60>=0)sprintf(b,"%.2f G",g_gMax60);else strcpy(b,"-- G");
 ptx(150,198,b,22,C(255,255,255));
 g.Restore(st);
}
static void drawSpeedoWin(){
 if(!g_sp)return;
 int W=(int)(392*g_spScale),H=(int)(238*g_spScale);
 RECT wa{};SystemParametersInfoA(SPI_GETWORKAREA,0,&wa,0);
 int x=g_spPosX>-90000?g_spPosX:wa.left+18;
 int y=g_spPosY>-90000?g_spPosY:wa.bottom-H-18;
 x=max((int)wa.left,min(x,(int)wa.right-W));
 y=max((int)wa.top,min(y,(int)wa.bottom-H));
 Bitmap bmp(W*2,H*2,PixelFormat32bppARGB);Graphics g(&bmp);
 g.SetSmoothingMode(SmoothingModeHighQuality);
 g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
 g.Clear(C(0,0,0,0));
 drawSpeedo(g,g_spScale*2);
 Pen gp(C(200,215,235,150),2.4f);gp.SetStartCap(LineCapRound);gp.SetEndCap(LineCapRound);
 float gx=W*2-10,gy=H*2-10;
 for(int i=0;i<3;i++){float o=i*9;g.DrawLine(&gp,gx-o,gy,gx,gy-o);}
 HDC dc=GetDC(NULL);HDC mdc=CreateCompatibleDC(dc);
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
 bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;
 bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 void*bits=NULL;HBITMAP hb=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&bits,NULL,0);
 BitmapData bd;Rect rc2(0,0,W*2,H*2);
 if(hb&&bmp.LockBits(&rc2,ImageLockModeRead,PixelFormat32bppARGB,&bd)==Ok){
  for(int yy=0;yy<H;yy++)for(int xx=0;xx<W;xx++){
   unsigned acc[4]={0,0,0,0};
   for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
    unsigned char*px=(unsigned char*)bd.Scan0+(yy*2+dy)*bd.Stride+(xx*2+dx)*4;
    unsigned a=px[3];acc[0]+=px[0]*a/255;acc[1]+=px[1]*a/255;acc[2]+=px[2]*a/255;acc[3]+=a;}
   unsigned char*out=(unsigned char*)bits+yy*W*4+xx*4;
   out[0]=acc[0]/4;out[1]=acc[1]/4;out[2]=acc[2]/4;out[3]=acc[3]/4;}
  bmp.UnlockBits(&bd);
  HBITMAP ob=(HBITMAP)SelectObject(mdc,hb);
  POINT pt{x,y},src{0,0};SIZE sz{W,H};
  BLENDFUNCTION bf{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
  UpdateLayeredWindow(g_sp,dc,&pt,&sz,mdc,&src,0,&bf,ULW_ALPHA);
  SelectObject(mdc,ob);}
 if(hb)DeleteObject(hb);DeleteDC(mdc);ReleaseDC(NULL,dc);
}
static LRESULT CALLBACK spProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_TIMER&&g_spOn&&!g_spDrag&&!g_spResize){sampleSpeed();drawSpeedoWin();return 0;}
 if(m==WM_MOUSEWHEEL){int d=GET_WHEEL_DELTA_WPARAM(w);
   g_spScale=max(0.45f,min(1.8f,g_spScale*(d>0?1.07f:0.935f)));save();drawSpeedoWin();return 0;}
 if(m==WM_LBUTTONDOWN){POINT pt;GetCursorPos(&pt);RECT rc;GetWindowRect(h,&rc);
   if(pt.x>=rc.right-30&&pt.y>=rc.bottom-30){g_spResize=true;SetCapture(h);return 0;}
   g_dragDX=pt.x-rc.left;g_dragDY=pt.y-rc.top;g_spDrag=true;SetCapture(h);return 0;}
 if(m==WM_MOUSEMOVE&&g_spResize){POINT pt;GetCursorPos(&pt);RECT rc;GetWindowRect(h,&rc);
   g_spScale=max(0.45f,min(1.8f,(pt.x-rc.left)/392.f));drawSpeedoWin();return 0;}
 if(m==WM_MOUSEMOVE&&g_spDrag){POINT pt;GetCursorPos(&pt);
   g_spPosX=pt.x-g_dragDX;g_spPosY=pt.y-g_dragDY;
   RECT wa{};SystemParametersInfoA(SPI_GETWORKAREA,0,&wa,0);
   int W=(int)(392*g_spScale),H=(int)(238*g_spScale);
   g_spPosX=max((int)wa.left,min(g_spPosX,(int)wa.right-W));
   g_spPosY=max((int)wa.top,min(g_spPosY,(int)wa.bottom-H));
   SetWindowPos(h,HWND_TOPMOST,g_spPosX,g_spPosY,0,0,SWP_NOSIZE|SWP_NOACTIVATE);return 0;}
 if(m==WM_LBUTTONUP&&(g_spDrag||g_spResize)){g_spDrag=false;g_spResize=false;ReleaseCapture();save();drawSpeedoWin();return 0;}
 if(m==WM_LBUTTONDBLCLK){g_spPosX=-99999;g_spPosY=-99999;save();drawSpeedoWin();return 0;}
 if(m==WM_SETCURSOR){POINT pt;GetCursorPos(&pt);RECT rc;GetWindowRect(h,&rc);
   SetCursor(LoadCursor(NULL,(pt.x>=rc.right-30&&pt.y>=rc.bottom-30)?IDC_SIZENWSE:IDC_SIZEALL));return TRUE;}
 return DefWindowProcA(h,m,w,l);}
static void hideSpeedo(){
 if(!g_spOn)return;g_spOn=false;g_spDrag=false;g_spResize=false;
 if(g_sp){KillTimer(g_sp,8);ShowWindow(g_sp,SW_HIDE);}}
static void toggleSpeedo(){
 g_spOn=!g_spOn;
 if(g_spOn){sampleSpeed();drawSpeedoWin();
   ShowWindow(g_sp,SW_SHOWNOACTIVATE);
   SetWindowPos(g_sp,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
   SetTimer(g_sp,8,100,NULL);toast("Speedometer on (F5)");}
 else{KillTimer(g_sp,8);ShowWindow(g_sp,SW_HIDE);toast("Speedometer off");}
 if(g_h)InvalidateRect(g_h,NULL,FALSE);
}
static void initSpeedo(HINSTANCE hi){
 WNDCLASSA wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=spProc;wc.hInstance=hi;
 wc.lpszClassName="GTAVIMENA_SP";wc.hCursor=LoadCursor(NULL,IDC_SIZEALL);
 RegisterClassA(&wc);
 g_sp=CreateWindowExA(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
   "GTAVIMENA_SP","",WS_POPUP,18,18,392,238,NULL,NULL,hi,NULL);
}


int WINAPI WinMain(HINSTANCE hi,HINSTANCE,LPSTR,int){
 CoInitialize(NULL);
 GdiplusStartupInput gsi;ULONG_PTR tok;
 GdiplusStartup(&tok,&gsi,NULL);
 load();g_t0=GetTickCount();g_pageT=g_t0;
 for(int i=0;i<240;i++)g_msHist[i]=0;
 g_banner=loadBanner(hi);
 WNDCLASSA wc{};wc.lpfnWndProc=wndproc;wc.hInstance=hi;wc.lpszClassName="GTAVIMENA7";
 wc.hCursor=LoadCursor(NULL,IDC_ARROW);
 wc.hIcon=LoadIconA(hi,MAKEINTRESOURCEA(1));
 wc.hbrBackground=CreateSolidBrush(RGB(6,10,18));
 RegisterClassA(&wc);
 g_h=CreateWindowA("GTAVIMENA7","GTA VI MENA",WS_OVERLAPPEDWINDOW,
   CW_USEDEFAULT,CW_USEDEFAULT,1600,1000,NULL,NULL,hi,NULL);
 // Dark navy title bar matching the UI (Windows 11 DWM attributes,
 // with dark-mode fallback for Windows 10 1809+).
 {
   BOOL dark=TRUE;
   DwmSetWindowAttribute(g_h,20,&dark,sizeof(dark)); // USE_IMMERSIVE_DARK_MODE
   DwmSetWindowAttribute(g_h,19,&dark,sizeof(dark)); // pre-20H1 value
   COLORREF caption=RGB(4,8,15);      // #04080F background
   COLORREF text=RGB(232,240,250);    // light title text
   COLORREF border=RGB(10,19,32);     // #0A1320 panel
   DwmSetWindowAttribute(g_h,35,&caption,sizeof(caption)); // CAPTION_COLOR
   DwmSetWindowAttribute(g_h,36,&text,sizeof(text));       // TEXT_COLOR
   DwmSetWindowAttribute(g_h,34,&border,sizeof(border));   // BORDER_COLOR
 }
 ShowWindow(g_h,SW_SHOW);UpdateWindow(g_h);checkUpdates();
 SetTimer(g_h,1,33,NULL);
 initOverlay(hi);initSpeedo(hi);
 MSG msg;while(GetMessage(&msg,NULL,0,0)){TranslateMessage(&msg);DispatchMessage(&msg);}
 if(g_banner)delete g_banner;
 GdiplusShutdown(tok);
 return 0;
}
