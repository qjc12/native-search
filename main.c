#define COBJMACROS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <winhttp.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <knownfolders.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <wchar.h>
#include <wctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define APPCLASS L"JieH.NativeSearch.Window.1"
#define QUERY_LIMIT 2048
#define TRANSCAP 8192
#define PATH_LIMIT 2049
#define MAX_ROWS 52
#define MAX_APPS 600
#define FILE_LIMIT 24
#define ROW_HEIGHT 44
#define DEFAULT_MAIN_HEIGHT (82+ROW_HEIGHT*10)
#define DEFAULT_FILE_HEIGHT 530
#define DEFAULT_TRANS_HEIGHT 430
#define TIMER_QUERY 100
#define TIMER_LOCAL_PREVIEW 101
#define TIMER_LOCAL_INPUT 102
#define MSG_LIVE (WM_APP+4)
#define MSG_RESULTS (WM_APP+1)
#define MSG_TRAY (WM_APP+2)
#define MSG_OPEN (WM_APP+3)
#define HK_PASTE 10
#define HK_EMPTY 11
enum Kind {K_LINK,K_GOOGLE,K_BING,K_XHS,K_TRANSLATE,K_LOCAL,K_APP,K_SETTINGS,K_FILE,K_FOLDER,K_INFO,K_GOOGLE_LIVE};
typedef struct { int kind; wchar_t title[260]; wchar_t sub[360]; wchar_t target[PATH_LIMIT]; HICON icon; } Row;
typedef struct {wchar_t name[260], target[PATH_LIMIT];} App;
typedef struct {const wchar_t *name,*aliases,*uri;} Setting;
static const Setting settings[]={
 {L"Windows 设置",L"settings 设置 shezhi sz 系统设置",L"ms-settings:"},
 {L"显示",L"display screen 分辨率 屏幕 亮度 xianshi xs",L"ms-settings:display"},
 {L"声音",L"sound audio 音量 扬声器 麦克风 shengyin sy",L"ms-settings:sound"},
 {L"蓝牙和设备",L"bluetooth 蓝牙 设备 lanya ly",L"ms-settings:bluetooth"},
 {L"Wi-Fi",L"wifi wireless 无线 网络 wfi",L"ms-settings:network-wifi"},
 {L"网络和 Internet",L"network 网络 互联网 wangluo wl",L"ms-settings:network"},
 {L"代理",L"proxy daili dl 网络代理",L"ms-settings:network-proxy"},
 {L"VPN",L"vpn",L"ms-settings:network-vpn"},
 {L"已安装的应用",L"apps 软件 程序 卸载 安装 yingyong yy",L"ms-settings:appsfeatures"},
 {L"默认应用",L"default apps 默认程序 文件关联 moren",L"ms-settings:defaultapps"},
 {L"启动应用",L"startup 自启动 开机 qidong",L"ms-settings:startupapps"},
 {L"电源和电池",L"power battery 电源 电池 省电 dianyuan dc",L"ms-settings:powersleep"},
 {L"存储",L"storage 磁盘 硬盘 空间 cunchu cc",L"ms-settings:storagesense"},
 {L"个性化",L"personalization 主题 桌面 壁纸 gexinghua",L"ms-settings:personalization"},
 {L"背景",L"background wallpaper 壁纸 beijing",L"ms-settings:personalization-background"},
 {L"颜色",L"colors dark 深色 暗色模式 浅色模式 yanse",L"ms-settings:colors"},
 {L"任务栏",L"taskbar renwulan rwl",L"ms-settings:taskbar"},
 {L"锁屏界面",L"lock screen 锁屏 suoping",L"ms-settings:lockscreen"},
 {L"通知",L"notification 通知 tongzhi",L"ms-settings:notifications"},
 {L"鼠标",L"mouse 鼠标 shubiao sb",L"ms-settings:mousetouchpad"},
 {L"触摸板",L"touchpad 触控板 chumo",L"ms-settings:devices-touchpad"},
 {L"打印机和扫描仪",L"printer scanner 打印机 dayinji",L"ms-settings:printers"},
 {L"时间和语言",L"time language 时间 语言",L"ms-settings:timeandlanguage"},
 {L"日期和时间",L"date time 日期 时区 riqu shijian",L"ms-settings:dateandtime"},
 {L"语言和区域",L"language region 语言 地区 输入法",L"ms-settings:regionlanguage"},
 {L"账户",L"account 帐户 用户 zhanghu",L"ms-settings:yourinfo"},
 {L"Windows 更新",L"windows update 更新 gengxin gx",L"ms-settings:windowsupdate"},
 {L"关于本机",L"about 电脑 配置 内存 系统版本",L"ms-settings:about"},
 {L"辅助功能",L"accessibility 无障碍 fuzhu",L"ms-settings:easeofaccess"},
 {L"剪贴板",L"clipboard 复制 粘贴 jiantieban",L"ms-settings:clipboard"},
 {L"隐私和安全性",L"privacy security 隐私 安全",L"ms-settings:privacy"},
 {L"游戏",L"gaming game 游戏 youxi",L"ms-settings:gaming-gamebar"},
 {L"文件资源管理器",L"explorer 文件管理器 wenjian",L"shell:MyComputerFolder"},
 {L"控制面板",L"control panel 控制面板 kongzhimianban",L"shell:::{26EE0668-A00A-44D7-9371-BEB064C98683}"}
};
static HWND win,edit,list,translationEdit,sourceEdit,pinBtn,runBtn,pasteBtn,backBtn,copyBtn,speakBtn,favoriteBtn;
static HINSTANCE inst;
static HFONT fQuery,fTitle,fSub,fBadge;
static HBRUSH bgBrush,editBrush;
static COLORREF bg,field,fg,muted,border,sel,accent;
static UINT dpi=96;
/* Separate preferred sizes for main, file and translation windows, in DIPs.
   Main page grows to content up to its saved height limit. */
static DWORD panelWidths[3]={610,610,610},panelHeights[3]={DEFAULT_MAIN_HEIGHT,DEFAULT_FILE_HEIGHT,DEFAULT_TRANS_HEIGHT};
static BOOL inSizeMove=FALSE,sizeChanged=FALSE,centerDefault=TRUE;static RECT dragStart;
static HICON appIcon;
static BOOL visualTest=FALSE,selectionTouched=FALSE,imeComposing=FALSE;static int wheelRemainder=0,pressedKind=-1,pressedWordAction=0;static wchar_t pressedTarget[PATH_LIMIT];static BOOL dark,localOnly,shown=FALSE,clipTruncated=FALSE,translationMode=FALSE;
static int usePrimary=0, registeredPaste=0, registeredEmpty=0;
static wchar_t current[QUERY_LIMIT+1],exeDir[MAX_PATH], statusText[160];
static Row rows[MAX_ROWS]; static int rowCount;
static App apps[MAX_APPS]; static int appCount;
static ULONGLONG appsUpdated;
static HANDLE workEvent,workerThread,stopEvent;
static CRITICAL_SECTION workCS;
static struct { wchar_t query[QUERY_LIMIT+1]; LONG generation; BOOL local,translate; } job;
static volatile LONG uiGeneration;
static NOTIFYICONDATAW nid;
static BOOL liveDetail=FALSE,pinned=FALSE,sourceUpdating=FALSE,translationPending=FALSE;static unsigned translationRequests=0,googleRequests=0;static wchar_t baseQuery[QUERY_LIMIT+1];static BOOL searchUpdating=FALSE;static DWORD usage[6];
static HANDLE liveEvent,liveThread;
static struct {wchar_t query[QUERY_LIMIT+1]; LONG generation; BOOL preview;} liveJob;
static HMODULE esDll;
typedef void (WINAPI *FN_SEARCH)(LPCWSTR);
typedef void (WINAPI *FN_DWORD)(DWORD);
typedef BOOL (WINAPI *FN_QUERY)(BOOL);
typedef DWORD (WINAPI *FN_COUNT)(void);
typedef DWORD (WINAPI *FN_FULL)(DWORD,LPWSTR,DWORD);
typedef BOOL (WINAPI *FN_BOOL)(DWORD);
typedef BOOL (WINAPI *FN_READY)(void);
static FN_SEARCH esSearch;static FN_DWORD esMax,esFlags;static FN_QUERY esQuery;
static FN_COUNT esCount;static FN_FULL esFull;static FN_BOOL esFolder;static FN_READY esReady;
static wchar_t *copyw(wchar_t *dst,size_t cap,const wchar_t *src){ if(!src)src=L""; if(cap){wcsncpy(dst,src,cap-1);dst[cap-1]=0;} return dst; }
static int px(int n){return MulDiv(n,(int)dpi,96);}
static void moduleDir(void){GetModuleFileNameW(NULL,exeDir,MAX_PATH);wchar_t *p=wcsrchr(exeDir,L'\\');if(p)*p=0;}
static void trim(wchar_t *s){size_t l=wcslen(s),i=0;while(i<l&&iswspace(s[i]))i++;while(l>i&&iswspace(s[l-1]))l--;if(i)memmove(s,s+i,(l-i)*sizeof(wchar_t));s[l-i]=0;}
static int contains(const wchar_t *hay,const wchar_t *needle){
 if(!*needle)return 1;size_t n=wcslen(needle);for(;*hay;hay++)if(_wcsnicmp(hay,needle,n)==0)return 1;return 0;
}
static BOOL englishLetter(wchar_t c){return (c>=L'A'&&c<=L'Z')||(c>=L'a'&&c<=L'z');}
static BOOL validWord(const wchar_t *q){size_t n=wcslen(q);if(!n||n>80||!englishLetter(q[0])||!englishLetter(q[n-1]))return FALSE;for(size_t i=0;i<n;i++)if(!englishLetter(q[i])&&!((q[i]==L'-'||q[i]==L'\'')&&i&&i+1<n&&englishLetter(q[i-1])&&englishLetter(q[i+1])))return FALSE;return TRUE;}
static BOOL launchWordTool(int action,const wchar_t *q){
 if(action!=3&&!validWord(q)){MessageBoxW(win,L"请选择一个英文单词。",L"查词",MB_OK|MB_ICONINFORMATION);return FALSE;}
 wchar_t path[MAX_PATH+36],cmd[MAX_PATH+160];swprintf(path,MAX_PATH+36,L"%ls\\WordTools.exe",exeDir);
 if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES){MessageBoxW(win,L"缺少 WordTools.exe，请重新安装完整发布包。",L"查词",MB_OK|MB_ICONINFORMATION);return FALSE;}
 swprintf(cmd,MAX_PATH+160,L"\"%ls\" %ls \"%ls\"",path,action==1?L"--speak":action==2?L"--favorite":L"--configure",action==3?L"":q);
 STARTUPINFOW si={sizeof(si)};PROCESS_INFORMATION pi={0};BOOL ok=CreateProcessW(path,cmd,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,exeDir,&si,&pi);
 if(ok){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}else MessageBoxW(win,L"无法启动查词组件。",L"查词",MB_OK|MB_ICONINFORMATION);
 SecureZeroMemory(cmd,sizeof(cmd));return ok;
}
static void translationWordAction(int action){
 wchar_t q[QUERY_LIMIT+1];GetWindowTextW(sourceEdit,q,QUERY_LIMIT+1);trim(q);
 if(!validWord(q)){DWORD a=0,b=0;SendMessageW(translationEdit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);if(b>a&&b-a<=80){wchar_t t[TRANSCAP];GetWindowTextW(translationEdit,t,TRANSCAP);if(b<wcslen(t)+1){wmemcpy(q,t+a,b-a);q[b-a]=0;trim(q);}SecureZeroMemory(t,sizeof(t));}}
 launchWordTool(action,q);SecureZeroMemory(q,sizeof(q));
}
static BOOL isLink(const wchar_t *s,wchar_t *out,size_t cap){
 if(!s||!*s)return FALSE;for(const wchar_t *p=s;*p;p++)if(iswspace(*p)||iswcntrl(*p))return FALSE;
 const wchar_t *host=s;
 if(_wcsnicmp(s,L"https://",8)==0)host=s+8;
 else if(_wcsnicmp(s,L"http://",7)==0)host=s+7;
 else if(_wcsnicmp(s,L"www.",4)==0){if(wcslen(s)+8>=cap)return FALSE;swprintf(out,cap,L"https://%ls",s);host=s;}
 else return FALSE;
 if(!*host||*host==L'/'||*host==L'?'||*host==L'#')return FALSE;
 const wchar_t *end=host;while(*end&&*end!=L'/'&&*end!=L'?'&&*end!=L'#')end++;
 if((end-host)<=1)return FALSE;
 for(const wchar_t *p=host;p<end;p++)if(*p==L'@'||*p==L'\\')return FALSE;
 if(host!=s||_wcsnicmp(s,L"www.",4)!=0)copyw(out,cap,s);
 return TRUE;
}
static void addRow(Row *arr,int *n,int k,const wchar_t *title,const wchar_t *sub,const wchar_t *target){
 if(*n>=MAX_ROWS)return;
 Row *r=&arr[(*n)++];ZeroMemory(r,sizeof(*r));r->kind=k;
 copyw(r->title,260,title);copyw(r->sub,360,sub);copyw(r->target,PATH_LIMIT,target);
}
static void releaseRows(Row *arr,int n){for(int i=0;i<n;i++)if(arr[i].icon){DestroyIcon(arr[i].icon);arr[i].icon=NULL;}}
static struct {wchar_t target[PATH_LIMIT];HICON icon;ULONGLONG stamp;} iconCache[32];
static ULONGLONG iconClock;
static void clearIconCache(void){for(int i=0;i<32;i++){if(iconCache[i].icon)DestroyIcon(iconCache[i].icon);ZeroMemory(&iconCache[i],sizeof(iconCache[i]));}}
static HICON appResultIcon(const wchar_t *target){
 int slot=0;for(int i=0;i<32;i++){if(iconCache[i].icon&&!_wcsicmp(target,iconCache[i].target)){iconCache[i].stamp=++iconClock;return CopyIcon(iconCache[i].icon);}if(!iconCache[i].icon||iconCache[i].stamp<iconCache[slot].stamp)slot=i;}
 PIDLIST_ABSOLUTE pidl=NULL;SHFILEINFOW info={0};
 if(SUCCEEDED(SHParseDisplayName(target,NULL,&pidl,0,NULL))&&pidl){
  SHGetFileInfoW((LPCWSTR)pidl,0,&info,sizeof(info),SHGFI_PIDL|SHGFI_ICON|SHGFI_LARGEICON);CoTaskMemFree(pidl);
 }if(info.hIcon){if(iconCache[slot].icon)DestroyIcon(iconCache[slot].icon);iconCache[slot].icon=info.hIcon;copyw(iconCache[slot].target,PATH_LIMIT,target);iconCache[slot].stamp=++iconClock;return CopyIcon(info.hIcon);}return NULL;
}
static wchar_t *encodeUrl(const wchar_t *input){
 int bytes=WideCharToMultiByte(CP_UTF8,0,input,-1,NULL,0,NULL,NULL);if(bytes<=0)return NULL;
 char *utf=malloc((size_t)bytes);wchar_t *out=malloc(((size_t)bytes*3+1)*sizeof(wchar_t));if(!utf||!out){free(utf);free(out);return NULL;}
 WideCharToMultiByte(CP_UTF8,0,input,-1,utf,bytes,NULL,NULL);wchar_t *d=out;const wchar_t *hex=L"0123456789ABCDEF";
 for(unsigned char *p=(unsigned char*)utf;*p;p++){
 unsigned char c=*p;if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')*d++=c;
 else{*d++=L'%';*d++=hex[c>>4];*d++=hex[c&15];}
 }*d=0;free(utf);return out;
}
static const wchar_t *prefix(int k,const wchar_t *q){(void)q;
 switch(k){case K_GOOGLE:return L"https://www.google.com/search?q=";case K_BING:return L"https://www.bing.com/search?q=";case K_XHS:return L"https://www.xiaohongshu.com/search_result?keyword=";default:return L"";}}
static BOOL loadEverything(void){
 if(esDll)return esSearch&&esMax&&esFlags&&esQuery&&esCount&&esFull&&esFolder&&esReady;
 wchar_t dll[MAX_PATH+40];swprintf(dll,MAX_PATH+40,L"%ls\\Everything.dll",exeDir);
 esDll=LoadLibraryExW(dll,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!esDll)return FALSE;
 #define GET(v,t,n) v=(t)GetProcAddress(esDll,n)
 GET(esSearch,FN_SEARCH,"Everything_SetSearchW");GET(esMax,FN_DWORD,"Everything_SetMax");GET(esFlags,FN_DWORD,"Everything_SetRequestFlags");
 GET(esQuery,FN_QUERY,"Everything_QueryW");GET(esCount,FN_COUNT,"Everything_GetNumResults");
 GET(esFull,FN_FULL,"Everything_GetResultFullPathNameW");GET(esFolder,FN_BOOL,"Everything_IsFolderResult");GET(esReady,FN_READY,"Everything_IsDBLoaded");
 #undef GET
 return esSearch&&esMax&&esFlags&&esQuery&&esCount&&esFull&&esFolder&&esReady;
}
static DWORD queryFiles(const wchar_t *q,Row *out,int *n){
 if(!loadEverything()||!esReady())return 0;
 esSearch(q);esMax(FILE_LIMIT);esFlags(1|2);if(!esQuery(TRUE))return 0;
 DWORD count=esCount();if(count>FILE_LIMIT)count=FILE_LIMIT;
 for(DWORD i=0;i<count&&*n<MAX_ROWS;i++){
 wchar_t path[PATH_LIMIT];DWORD length=esFull(i,path,PATH_LIMIT);if(!length||length>=PATH_LIMIT)continue;path[PATH_LIMIT-1]=0;
 const wchar_t *filename=wcsrchr(path,L'\\');filename=filename?filename+1:path;
 if(!*filename)filename=path;addRow(out,n,esFolder(i)?K_FOLDER:K_FILE,filename,path,path);
 }return count;
}
static void loadAppSnapshot(void){
 wchar_t path[MAX_PATH+64];swprintf(path,MAX_PATH+64,L"%ls\\apps.tsv",exeDir);
 FILE *f=_wfopen(path,L"rt, ccs=UTF-8");if(!f)return;
 wchar_t line[PATH_LIMIT+300];
 while(appCount<MAX_APPS&&fgetws(line,PATH_LIMIT+300,f)){
  wchar_t *tab=wcschr(line,L'\t');if(!tab)continue;*tab++=0;trim(tab);trim(line);
  if(*line&&*tab){copyw(apps[appCount].name,260,line);swprintf(apps[appCount].target,PATH_LIMIT,L"shell:AppsFolder\\%ls",tab);appCount++;}
 }fclose(f);
}
static void refreshApps(void){
 if(appsUpdated&&GetTickCount64()-appsUpdated<120000)return;
 appsUpdated=GetTickCount64();appCount=0;clearIconCache();
 IShellItem *folder=NULL;IEnumShellItems *enumerator=NULL;
 HRESULT h=SHGetKnownFolderItem(&FOLDERID_AppsFolder,0,NULL,&IID_IShellItem,(void**)&folder);
 if(SUCCEEDED(h)&&folder){
  h=IShellItem_BindToHandler(folder,NULL,&BHID_EnumItems,&IID_IEnumShellItems,(void**)&enumerator);
  if(SUCCEEDED(h)&&enumerator){
   IShellItem *item=NULL;ULONG fetched;
   while(appCount<MAX_APPS&&IEnumShellItems_Next(enumerator,1,&item,&fetched)==S_OK&&fetched){
    PWSTR name=NULL,id=NULL;
    if(SUCCEEDED(IShellItem_GetDisplayName(item,SIGDN_NORMALDISPLAY,&name))&&SUCCEEDED(IShellItem_GetDisplayName(item,SIGDN_PARENTRELATIVEPARSING,&id))&&name&&id&&*name&&*id){
     copyw(apps[appCount].name,260,name);swprintf(apps[appCount].target,PATH_LIMIT,L"shell:AppsFolder\\%ls",id);appCount++;
    }
    CoTaskMemFree(name);CoTaskMemFree(id);IShellItem_Release(item);
   }IEnumShellItems_Release(enumerator);
  }IShellItem_Release(folder);
 }
 if(!appCount)loadAppSnapshot();
}
static const wchar_t *aliasFor(const wchar_t *s){
 if(contains(s,L"微信")||contains(s,L"WeChat"))return L"wx weixin wechat";
 if(contains(s,L"QQ音乐"))return L"qqmusic qqyy yinyue";
 if(contains(s,L"设置"))return L"sz shezhi settings";
 if(contains(s,L"资源管理器"))return L"explorer ziyuanguanliqi";
 if(contains(s,L"计算器"))return L"jisuanqi jsq calculator";
 if(contains(s,L"记事本"))return L"jishiben jsb notepad";
 if(contains(s,L"任务管理器"))return L"taskmgr rwglq";
 return L"";
}
static BOOL aliasExact(const wchar_t *aliases,const wchar_t *q){size_t n=wcslen(q);if(!n)return FALSE;for(const wchar_t *p=aliases;*p;){while(*p==L' ')p++;const wchar_t *end=p;while(*end&&*end!=L' ')end++;if((size_t)(end-p)==n&&!_wcsnicmp(p,q,n))return TRUE;p=end;}return FALSE;}
static BOOL preciseRow(const Row *r,const wchar_t *q){
 if(r->kind==K_APP)return !_wcsicmp(r->title,q)||aliasExact(aliasFor(r->title),q);
 if(r->kind==K_SETTINGS){for(size_t i=0;i<sizeof(settings)/sizeof(settings[0]);i++)if(!_wcsicmp(r->target,settings[i].uri))return !_wcsicmp(r->title,q)||aliasExact(settings[i].aliases,q);}
 return FALSE;
}
#include "google_live.h"
#include "native_dictionary.h"
#define CACHE_SLOTS 12
static SRWLOCK cacheLock=SRWLOCK_INIT;static ULONGLONG cacheClock;static volatile LONG cacheHits,dictHits,modelLaunches;
static struct {wchar_t q[QUERY_LIMIT+1],value[TRANSCAP];BOOL google;ULONGLONG stamp,born;} transCache[CACHE_SLOTS];
static BOOL cacheGet(BOOL google,const wchar_t *q,wchar_t *out){BOOL ok=FALSE;AcquireSRWLockExclusive(&cacheLock);for(int i=0;i<CACHE_SLOTS;i++)if(transCache[i].stamp&&transCache[i].google==google&&!wcscmp(q,transCache[i].q)&&(!google||GetTickCount64()-transCache[i].born<900000)){copyw(out,TRANSCAP,transCache[i].value);transCache[i].stamp=++cacheClock;ok=TRUE;break;}ReleaseSRWLockExclusive(&cacheLock);if(ok)InterlockedIncrement(&cacheHits);return ok;}
static void cachePut(BOOL google,const wchar_t *q,const wchar_t *out){if(!*q||!*out)return;AcquireSRWLockExclusive(&cacheLock);int slot=0;for(int i=0;i<CACHE_SLOTS;i++){if(transCache[i].stamp&&transCache[i].google==google&&!wcscmp(transCache[i].q,q)){slot=i;break;}if(transCache[i].stamp<transCache[slot].stamp)slot=i;}copyw(transCache[slot].q,QUERY_LIMIT+1,q);copyw(transCache[slot].value,TRANSCAP,out);transCache[slot].google=google;transCache[slot].stamp=++cacheClock;transCache[slot].born=GetTickCount64();ReleaseSRWLockExclusive(&cacheLock);}
static BOOL googleCached(const wchar_t *q,wchar_t *out,LONG gen){if(gen!=InterlockedCompareExchange(&uiGeneration,0,0))return FALSE;if(cacheGet(TRUE,q,out))return TRUE;BOOL ok=googleTranslate(q,out,gen);if(ok&&gen==InterlockedCompareExchange(&uiGeneration,0,0))cachePut(TRUE,q,out);return ok;}

static wchar_t previewText[TRANSCAP];static int previewState; /* 0 none, 1 pending, 2 ready */
static void translateOffline(const wchar_t *,LONG,wchar_t *);
static BOOL localPreviewEligible(const wchar_t *q){size_t n=wcslen(q);if(n<1||n>QUERY_LIMIT||contains(q,L"://")||contains(q,L"www.")||contains(q,L"\\")||contains(q,L"@")||contains(q,L".pdf")||contains(q,L".docx")||contains(q,L".exe")||contains(q,L".xlsx"))return FALSE;int letters=0;for(;*q;q++){if((*q>=L'A'&&*q<=L'Z')||(*q>=L'a'&&*q<=L'z')||(*q>=0x3400&&*q<=0x9fff)||(*q>=0x3040&&*q<=0x30ff)||(*q>=0xac00&&*q<=0xd7af))letters++;}return letters>=1&&letters*2>=(int)n;}
static void previewLabel(wchar_t *out,size_t cap){const wchar_t *p=previewText;while(*p&&iswspace(*p))p++;const wchar_t *e=p;while(*e&&*e!=L'\r'&&*e!=L'\n')e++;if((size_t)(e-p)==wcslen(current)&&!_wcsnicmp(p,current,e-p)){p=e;while(*p&&iswspace(*p))p++;}if(!*p)p=previewText;size_t i=0;while(*p&&i+1<cap){wchar_t c=*p++;out[i++]=(c==L'\r'||c==L'\n')?L' ':c;}out[i]=0;trim(out);if(!*out)copyw(out,cap,L"本地翻译");}
typedef struct {LONG generation;BOOL ok,preview;wchar_t text[TRANSCAP];} LivePacket;
static void freeLive(LivePacket *p){if(p){SecureZeroMemory(p,sizeof(*p));free(p);}}
static DWORD WINAPI liveWorker(LPVOID unused){(void)unused;HANDLE events[]={stopEvent,liveEvent};LONG last=-1;
 for(;;){if(WaitForMultipleObjects(2,events,FALSE,INFINITE)!=WAIT_OBJECT_0+1)break;wchar_t q[QUERY_LIMIT+1];LONG gen;BOOL preview;
 EnterCriticalSection(&workCS);copyw(q,QUERY_LIMIT+1,liveJob.query);gen=liveJob.generation;preview=liveJob.preview;SecureZeroMemory(liveJob.query,sizeof(liveJob.query));LeaveCriticalSection(&workCS);
 if(gen!=last&&gen==InterlockedCompareExchange(&uiGeneration,0,0)&&*q){last=gen;LivePacket *p=calloc(1,sizeof(*p));if(p){p->generation=gen;p->preview=preview;if(preview){translateOffline(q,gen,p->text);p->ok=*p->text&&!contains(p->text,L"翻译失败")&&!contains(p->text,L"翻译已取消");}else p->ok=googleCached(q,p->text,gen); if(gen!=InterlockedCompareExchange(&uiGeneration,0,0)||!PostMessageW(win,MSG_LIVE,0,(LPARAM)p))freeLive(p);}}
 SecureZeroMemory(q,sizeof(q));}return 0;}

typedef struct{LONG generation;int count;BOOL translation;wchar_t translated[TRANSCAP];Row item[MAX_ROWS];} Packet;
static void freePacket(Packet *p){if(p){releaseRows(p->item,p->count);SecureZeroMemory(p,sizeof(*p));free(p);}}
static void translateOfflineProcess(const wchar_t *q,LONG gen,wchar_t *out,BOOL skipDict){
 copyw(out,TRANSCAP,L"离线翻译失败，请稍后重试。");
 wchar_t root[MAX_PATH+80],py[MAX_PATH+120],script[MAX_PATH+120],cmd[2*MAX_PATH+300];
 swprintf(root,MAX_PATH+80,L"%ls\\..\\..\\离线翻译",exeDir);
 swprintf(py,MAX_PATH+120,L"%ls\\runtime\\Scripts\\python.exe",root);
 swprintf(script,MAX_PATH+120,L"%ls\\translate.py",root);
 swprintf(cmd,2*MAX_PATH+300,L"\"%ls\" -I \"%ls\"%ls",py,script,skipDict?L" --skip-dictionary":L"");
 SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};
 HANDLE inR=NULL,inW=NULL,outR=NULL,outW=NULL,nul=NULL,processJob=NULL;BOOL jobAssigned=FALSE;
 PROCESS_INFORMATION pi={0}; STARTUPINFOW si={sizeof(si)};
 char input[QUERY_LIMIT*4+4],output[TRANSCAP*4+16];DWORD written=0,used=0;
 if(!CreatePipe(&inR,&inW,&sa,sizeof(input))||!CreatePipe(&outR,&outW,&sa,65536))goto done;
 SetHandleInformation(inW,HANDLE_FLAG_INHERIT,0);SetHandleInformation(outR,HANDLE_FLAG_INHERIT,0);
 nul=CreateFileW(L"NUL",GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,0,NULL);
 if(nul==INVALID_HANDLE_VALUE)goto done;
 si.dwFlags=STARTF_USESTDHANDLES;si.hStdInput=inR;si.hStdOutput=outW;si.hStdError=nul;
 if(!CreateProcessW(py,cmd,NULL,NULL,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,NULL,NULL,&si,&pi))goto done;InterlockedIncrement(&modelLaunches);
 processJob=CreateJobObjectW(NULL,NULL);if(processJob){JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits={0};limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;if(SetInformationJobObject(processJob,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))jobAssigned=AssignProcessToJobObject(processJob,pi.hProcess);}
 if(ResumeThread(pi.hThread)==(DWORD)-1){TerminateProcess(pi.hProcess,1);goto done;}
 CloseHandle(inR);inR=NULL;CloseHandle(outW);outW=NULL;
 int bytes=WideCharToMultiByte(CP_UTF8,0,q,-1,input,sizeof(input),NULL,NULL);
 if(bytes>1)WriteFile(inW,input,bytes-1,&written,NULL);
 CloseHandle(inW);inW=NULL;
 ULONGLONG start=GetTickCount64();
 for(;;){
  if(gen!=InterlockedCompareExchange(&uiGeneration,0,0)||WaitForSingleObject(stopEvent,0)==WAIT_OBJECT_0||GetTickCount64()-start>30000){
   if(jobAssigned)TerminateJobObject(processJob,1);else TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,1000);copyw(out,TRANSCAP,L"翻译已取消或超时。");break;
  }
  DWORD available=0;
  if(PeekNamedPipe(outR,NULL,0,NULL,&available,NULL)&&available&&used<sizeof(output)-1){
   DWORD take=available,got=0;if(take>sizeof(output)-1-used)take=sizeof(output)-1-used;
   if(ReadFile(outR,output+used,take,&got,NULL))used+=got;
  }
  if(WaitForSingleObject(pi.hProcess,20)==WAIT_OBJECT_0){
   DWORD a=0;if(PeekNamedPipe(outR,NULL,0,NULL,&a,NULL)&&a&&used<sizeof(output)-1)continue;
   output[used]=0;
   if(used>3&&!memcmp(output,"OK\n",3)){
    if(!MultiByteToWideChar(CP_UTF8,0,output+3,-1,out,TRANSCAP))copyw(out,TRANSCAP,L"译文过长。");
   }
   break;
  }
 }
 done:
 if(inR)CloseHandle(inR);if(inW)CloseHandle(inW);if(outR)CloseHandle(outR);if(outW)CloseHandle(outW);
 if(processJob)CloseHandle(processJob);if(nul&&nul!=INVALID_HANDLE_VALUE)CloseHandle(nul);if(pi.hThread)CloseHandle(pi.hThread);if(pi.hProcess)CloseHandle(pi.hProcess);
 SecureZeroMemory(input,sizeof(input));SecureZeroMemory(output,sizeof(output));
}
static void translateOffline(const wchar_t *q,LONG gen,wchar_t *out){
 if(gen!=InterlockedCompareExchange(&uiGeneration,0,0)||WaitForSingleObject(stopEvent,0)==WAIT_OBJECT_0){copyw(out,TRANSCAP,L"翻译已取消或超时。");return;}
 if(cacheGet(FALSE,q,out))return;int found=nativeDictionary(q,out,TRANSCAP);if(found==1){InterlockedIncrement(&dictHits);if(gen==InterlockedCompareExchange(&uiGeneration,0,0))cachePut(FALSE,q,out);return;}
 translateOfflineProcess(q,gen,out,found==0);
 if(gen==InterlockedCompareExchange(&uiGeneration,0,0)&&*out&&!contains(out,L"翻译失败")&&!contains(out,L"翻译已取消")&&!contains(out,L"译文过长"))cachePut(FALSE,q,out);
}
static DWORD WINAPI worker(LPVOID unused){
 (void)unused;CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 HANDLE events[]={stopEvent,workEvent};LONG lastGen=-1;
 for(;;){
  DWORD k=WaitForMultipleObjects(2,events,FALSE,INFINITE);if(k!=WAIT_OBJECT_0+1)break;
  wchar_t q[QUERY_LIMIT+1];LONG gen;BOOL local,translate;
  EnterCriticalSection(&workCS);copyw(q,QUERY_LIMIT+1,job.query);gen=job.generation;local=job.local;translate=job.translate;SecureZeroMemory(job.query,sizeof(job.query));LeaveCriticalSection(&workCS);
  if(gen==lastGen||gen!=InterlockedCompareExchange(&uiGeneration,0,0)){SecureZeroMemory(q,sizeof(q));continue;}lastGen=gen;
  Packet *p=calloc(1,sizeof(*p));if(!p){SecureZeroMemory(q,sizeof(q));continue;}p->generation=gen;
  if(translate){p->translation=TRUE;translateOffline(q,gen,p->translated);}
  else if(*q){
   if(!local&&wcslen(q)<=96){
    refreshApps();int used=0;
    for(int pass=0;pass<2&&used<5;pass++)for(int i=0;i<appCount&&used<5&&gen==InterlockedCompareExchange(&uiGeneration,0,0);i++){
     BOOL exact=_wcsicmp(apps[i].name,q)==0||aliasExact(aliasFor(apps[i].name),q);
     BOOL match=contains(apps[i].name,q)||contains(aliasFor(apps[i].name),q);
     if(match&&((pass==0&&exact)||(pass==1&&!exact))){addRow(p->item,&p->count,K_APP,apps[i].name,L"应用程序",apps[i].target);p->item[p->count-1].icon=appResultIcon(apps[i].target);used++;}
    }
    used=0;
    for(size_t i=0;i<sizeof(settings)/sizeof(settings[0])&&used<5;i++) if(contains(settings[i].name,q)||contains(settings[i].aliases,q)){
     addRow(p->item,&p->count,K_SETTINGS,settings[i].name,L"Windows 系统设置",settings[i].uri);used++;}
   }
   wchar_t link[PATH_LIMIT];BOOL url=isLink(q,link,PATH_LIMIT);
   if((local||(!url&&wcslen(q)<=160))&&gen==InterlockedCompareExchange(&uiGeneration,0,0)) queryFiles(q,p->item,&p->count);
  }
  SecureZeroMemory(q,sizeof(q));if(gen==InterlockedCompareExchange(&uiGeneration,0,0)){if(!PostMessageW(win,MSG_RESULTS,0,(LPARAM)p))freePacket(p);} else freePacket(p);
 }
 clearIconCache();if(esDll)FreeLibrary(esDll);CoUninitialize();return 0;
}
static COLORREF badgeColor(int k){switch(k){case K_LINK:return RGB(30,110,224);case K_GOOGLE:return RGB(255,255,255);case K_BING:return RGB(0,137,126);case K_XHS:return RGB(255,38,70);case K_TRANSLATE:return RGB(110,67,210);case K_GOOGLE_LIVE:return RGB(66,133,244);case K_SETTINGS:return RGB(96,109,129);case K_FOLDER:return RGB(240,168,38);case K_FILE:return RGB(85,132,192);case K_APP:return RGB(100,108,163);case K_LOCAL:return RGB(40,108,215);default:return RGB(100,115,138);}}
static void shape(HDC dc,COLORREF color,int l,int t,int r,int b,int round){HBRUSH br=CreateSolidBrush(color);HGDIOBJ old=SelectObject(dc,br),pen=SelectObject(dc,GetStockObject(NULL_PEN));RoundRect(dc,l,t,r,b,round,round);SelectObject(dc,pen);SelectObject(dc,old);DeleteObject(br);}
static void line(HDC dc,COLORREF c,int width,int x,int y,int x2,int y2){HPEN p=CreatePen(PS_SOLID,width,c);HGDIOBJ old=SelectObject(dc,p);MoveToEx(dc,x,y,NULL);LineTo(dc,x2,y2);SelectObject(dc,old);DeleteObject(p);}
static void ellipseLine(HDC dc,COLORREF c,int width,int l,int t,int r,int b){HPEN p=CreatePen(PS_SOLID,width,c);HGDIOBJ old=SelectObject(dc,p),br=SelectObject(dc,GetStockObject(NULL_BRUSH));Ellipse(dc,l,t,r,b);SelectObject(dc,br);SelectObject(dc,old);DeleteObject(p);}
static void label(HDC dc,const wchar_t *str,int size,int weight,COLORREF c,int l,int t,int r,int b){HFONT f=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");HGDIOBJ old=SelectObject(dc,f);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,c);RECT rc={l,t,r,b};DrawTextW(dc,str,-1,&rc,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);SelectObject(dc,old);DeleteObject(f);}
static void arcLine(HDC dc,COLORREF c,int width,int sx,int sy,int ex,int ey){HPEN p=CreatePen(PS_SOLID,width,c);HGDIOBJ old=SelectObject(dc,p);Arc(dc,19,19,77,77,sx,sy,ex,ey);SelectObject(dc,old);DeleteObject(p);}
static HICON brandIcons[2];
static HICON brandIcon(int kind,int size){
 int index=kind==K_GOOGLE?0:kind==K_BING?1:-1;if(index<0)return NULL;
 if(!brandIcons[index]){
  wchar_t path[MAX_PATH+64];swprintf(path,MAX_PATH+64,L"%ls\\assets\\%ls.ico",exeDir,index==0?L"google":L"bing");
  brandIcons[index]=(HICON)LoadImageW(NULL,path,IMAGE_ICON,0,0,LR_LOADFROMFILE|LR_DEFAULTSIZE);
 }
 return brandIcons[index];
}
static void drawBadge(HDC target,int kind,int x,int y,int size,COLORREF base){
 HICON brand=brandIcon(kind,size);if(brand){DrawIconEx(target,x,y,brand,size,size,0,NULL,DI_NORMAL);return;}
 HDC dc=CreateCompatibleDC(target);HBITMAP bitmap=CreateCompatibleBitmap(target,96,96);if(!dc||!bitmap){if(dc)DeleteDC(dc);if(bitmap)DeleteObject(bitmap);return;}HGDIOBJ old=SelectObject(dc,bitmap);
 RECT area={0,0,96,96};HBRUSH bgc=CreateSolidBrush(base);FillRect(dc,&area,bgc);DeleteObject(bgc);
 COLORREF white=RGB(255,255,255),c=badgeColor(kind);
 switch(kind){
 case K_GOOGLE:label(dc,L"G",72,FW_BOLD,RGB(66,133,244),0,0,96,96);break;
 case K_BING:label(dc,L"b",75,FW_BOLD,RGB(0,137,126),0,0,96,96);break;
 case K_XHS:shape(dc,RGB(255,38,70),4,4,92,92,24);label(dc,L"小红书",25,FW_BOLD,white,3,8,93,88);break;
 case K_TRANSLATE:
  shape(dc,dark?RGB(66,50,104):RGB(238,231,253),12,12,63,63,13);label(dc,L"A",39,FW_BOLD,dark?RGB(222,204,255):RGB(110,67,210),12,12,63,63);
  shape(dc,RGB(110,67,210),43,43,86,86,12);label(dc,L"文",30,FW_BOLD,white,43,43,86,86);break;
 case K_GOOGLE_LIVE:
  shape(dc,dark?RGB(36,59,100):RGB(225,238,255),6,9,65,67,14);
  label(dc,L"G",40,FW_BOLD,dark?RGB(155,200,255):RGB(31,99,211),7,9,65,65);
  shape(dc,RGB(49,114,230),39,38,91,89,12);
  label(dc,L"文",36,FW_NORMAL,white,39,38,91,89);break;
 case K_LINK:
  c=dark?RGB(123,183,255):RGB(36,108,208);ellipseLine(dc,c,6,11,18,53,60);ellipseLine(dc,c,6,43,36,85,78);line(dc,c,7,36,60,60,36);break;
 case K_LOCAL:
  c=dark?RGB(135,182,244):RGB(48,100,182);ellipseLine(dc,c,8,13,12,63,62);line(dc,c,9,59,57,83,82);break;
 case K_FOLDER:
  shape(dc,RGB(234,172,48),4,23,92,83,13);shape(dc,RGB(234,172,48),4,14,45,37,10);shape(dc,RGB(255,211,105),4,36,92,84,12);break;
 case K_FILE:
  shape(dc,dark?RGB(102,126,164):RGB(220,231,246),21,9,76,87,9);line(dc,dark?white:RGB(75,112,162),5,32,34,65,34);line(dc,dark?white:RGB(75,112,162),5,32,48,65,48);line(dc,dark?white:RGB(75,112,162),5,32,62,56,62);break;
 case K_SETTINGS:label(dc,L"\u2699",75,FW_NORMAL,muted,0,0,96,96);break;
 case K_APP:
  shape(dc,c,11,11,44,44,7);shape(dc,c,52,11,85,44,7);shape(dc,c,11,52,44,85,7);shape(dc,c,52,52,85,85,7);break;
 default:label(dc,L"i",65,FW_BOLD,muted,0,0,96,96);break;
 }
 int mode=SetStretchBltMode(target,HALFTONE);POINT org;SetBrushOrgEx(target,0,0,&org);StretchBlt(target,x,y,size,size,dc,0,0,96,96,SRCCOPY);SetBrushOrgEx(target,org.x,org.y,NULL);SetStretchBltMode(target,mode);
 SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
}
static void getTheme(void){
 DWORD value=1,size=sizeof(value);RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",RRF_RT_REG_DWORD,NULL,&value,&size);
 dark=!value; bg=dark?RGB(35,35,38):RGB(250,250,251);field=dark?RGB(43,43,46):RGB(241,241,244);
 fg=dark?RGB(243,243,246):RGB(28,28,32);muted=dark?RGB(167,167,174):RGB(128,128,137);
 border=dark?RGB(55,55,60):RGB(227,227,231);sel=dark?RGB(54,64,83):RGB(232,238,248);accent=dark?RGB(144,185,255):RGB(37,94,186);
 if(bgBrush)DeleteObject(bgBrush);if(editBrush)DeleteObject(editBrush);bgBrush=CreateSolidBrush(bg);editBrush=CreateSolidBrush(field);
 BOOL d=dark;DwmSetWindowAttribute(win,20,&d,sizeof(d));DWORD corner=2;DwmSetWindowAttribute(win,33,&corner,sizeof(corner));DwmSetWindowAttribute(win,34,&border,sizeof(border));
 InvalidateRect(win,NULL,TRUE);if(list)InvalidateRect(list,NULL,TRUE);
}
static HFONT font(int size,int weight){return CreateFontW(-px(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH|FF_DONTCARE,L"Microsoft YaHei UI");}
static void makeFonts(void){
 if(fQuery)DeleteObject(fQuery);if(fTitle)DeleteObject(fTitle);if(fSub)DeleteObject(fSub);if(fBadge)DeleteObject(fBadge);
 fQuery=font(24,FW_NORMAL);fTitle=font(15,FW_NORMAL);fSub=font(12,FW_NORMAL);fBadge=font(18,FW_BOLD);
 SendMessage(edit,WM_SETFONT,(WPARAM)fQuery,TRUE);if(translationEdit)SendMessage(translationEdit,WM_SETFONT,(WPARAM)fTitle,TRUE);if(sourceEdit)SendMessage(sourceEdit,WM_SETFONT,(WPARAM)fTitle,TRUE);SendMessage(list,WM_SETFONT,(WPARAM)fTitle,TRUE);SendMessage(list,LB_SETITEMHEIGHT,0,px(ROW_HEIGHT));
}
static void moveControl(HWND child,int x,int y,int w,int h,BOOL repaint){if(!child)return;RECT r;GetWindowRect(child,&r);MapWindowPoints(NULL,win,(POINT*)&r,2);if(r.left!=x||r.top!=y||r.right-r.left!=w||r.bottom-r.top!=h)MoveWindow(child,x,y,w,h,repaint);}
static int panelMode(void){return translationMode?2:localOnly?1:0;}
static int minPanelHeight(void){return translationMode?300:localOnly?204:170;}
static void loadPanelSizes(void){
 DWORD n=sizeof(panelWidths),ws[3],hs[3];const wchar_t *key=L"Software\\JieH\\NativeSearch";
 if(RegGetValueW(HKEY_CURRENT_USER,key,L"PanelWidths",RRF_RT_REG_BINARY,NULL,ws,&n)==ERROR_SUCCESS&&n==sizeof(ws))
  for(int i=0;i<3;i++)panelWidths[i]=max(420,min(1600,ws[i]));
 n=sizeof(hs);if(RegGetValueW(HKEY_CURRENT_USER,key,L"PanelHeights",RRF_RT_REG_BINARY,NULL,hs,&n)==ERROR_SUCCESS&&n==sizeof(hs))
  for(int i=0;i<3;i++)panelHeights[i]=max(i==2?300:i==1?204:170,min(1400,hs[i]));
}
static void savePanelSizes(void){if(visualTest)return;const wchar_t *key=L"Software\\JieH\\NativeSearch";
 RegSetKeyValueW(HKEY_CURRENT_USER,key,L"PanelWidths",REG_BINARY,panelWidths,sizeof(panelWidths));
 RegSetKeyValueW(HKEY_CURRENT_USER,key,L"PanelHeights",REG_BINARY,panelHeights,sizeof(panelHeights));}
static void layoutPanel(void){
 RECT r;GetClientRect(win,&r);int w=r.right,h=r.bottom;
 int n=min(rowCount,max(0,(h-px(82))/max(1,px(ROW_HEIGHT))));
 if(localOnly){moveControl(edit,px(55),px(54),w-px(80),px(39),TRUE);moveControl(list,px(10),px(105),w-px(20),max(px(44),((h-px(115))/max(1,px(ROW_HEIGHT)))*px(ROW_HEIGHT)),TRUE);}else{moveControl(edit,px(64),px(18),w-px(89),px(39),TRUE);moveControl(list,px(10),px(74),w-px(20),px(ROW_HEIGHT*n),TRUE);}
 ShowWindow(edit,translationMode?SW_HIDE:SW_SHOWNA);
 ShowWindow(list,(n||localOnly)&&!translationMode?SW_SHOWNA:SW_HIDE);
 if(translationMode){
  int sh=(h-px(145))/2;if(sh<px(60))sh=px(60);int top=px(80)+sh+px(35);
  moveControl(sourceEdit,px(25),px(80),w-px(50),sh,TRUE);
  moveControl(translationEdit,px(25),top,w-px(50),max(px(45),h-top-px(25)),TRUE);
  moveControl(backBtn,px(12),px(10),px(44),px(34),TRUE);
  moveControl(pinBtn,w-px(44),px(13),px(28),px(28),TRUE);
  moveControl(speakBtn,w-px(108),px(13),px(28),px(28),TRUE);moveControl(favoriteBtn,w-px(76),px(13),px(28),px(28),TRUE);
  moveControl(pasteBtn,w-px(173),px(49),px(70),px(26),TRUE);
  moveControl(runBtn,w-px(95),px(49),px(80),px(26),TRUE);
  moveControl(copyBtn,w-px(74),top-px(31),px(58),px(26),TRUE);
 }
 if(localOnly){moveControl(backBtn,px(12),px(10),px(44),px(34),TRUE);moveControl(pinBtn,w-px(44),px(13),px(28),px(28),TRUE);}
 HWND buttons[]={sourceEdit,translationEdit,pasteBtn,runBtn,copyBtn,speakBtn,favoriteBtn};for(int i=0;i<7;i++)if(buttons[i])ShowWindow(buttons[i],translationMode?SW_SHOWNA:SW_HIDE);ShowWindow(backBtn,(translationMode||localOnly)?SW_SHOWNA:SW_HIDE);ShowWindow(pinBtn,(translationMode||localOnly)?SW_SHOWNA:SW_HIDE);
 InvalidateRect(win,NULL,TRUE);
}
static void resizePanel(void){
 if(inSizeMove){layoutPanel();return;}
 RECT rc;GetWindowRect(win,&rc);MONITORINFO mi={sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
 int mode=panelMode(),maxH=mi.rcWork.bottom-mi.rcWork.top,maxW=mi.rcWork.right-mi.rcWork.left;
 int h=px(panelHeights[mode]);
 if(!mode)h=px(82)+min(rowCount,max(2,(h-px(82))/max(1,px(ROW_HEIGHT))))*px(ROW_HEIGHT);
 h=min(h,maxH);int w=min(px(panelWidths[mode]),maxW);
 int x,y;
 if(centerDefault){x=mi.rcWork.left+(maxW-w)/2;y=mi.rcWork.top+(maxH-h)/2;}
 else{x=max(mi.rcWork.left,min(rc.left,mi.rcWork.right-w));y=max(mi.rcWork.top,min(rc.top,mi.rcWork.bottom-h));}
 if(rc.left!=x||rc.top!=y||rc.right-rc.left!=w||rc.bottom-rc.top!=h)SetWindowPos(win,NULL,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
 layoutPanel();
}
static LRESULT hitPanel(int x,int y,int w,int h){
 int edge=px(7);BOOL l=x<edge,r=x>=w-edge,t=y<edge,b=y>=h-edge;
 if(t&&l)return HTTOPLEFT;if(t&&r)return HTTOPRIGHT;if(b&&l)return HTBOTTOMLEFT;if(b&&r)return HTBOTTOMRIGHT;
 if(l)return HTLEFT;if(r)return HTRIGHT;if(t)return HTTOP;if(b)return HTBOTTOM;
 if(translationMode||localOnly){if(y<px(46)&&x>=px(58)&&x<w-px(50))return HTCAPTION;}
 else if(y<px(65)&&(x<px(58)||y<px(18)||y>=px(57)||x>w-px(20)))return HTCAPTION;
 return HTCLIENT;
}
static void fillList(int keep){
 int old=keep?(int)SendMessage(list,LB_GETCURSEL,0,0):0;
 SendMessage(list,WM_SETREDRAW,FALSE,0);SendMessage(list,LB_RESETCONTENT,0,0);
 for(int i=0;i<rowCount;i++){int item=(int)SendMessage(list,LB_ADDSTRING,0,(LPARAM)rows[i].title);if(item>=0)SendMessage(list,LB_SETITEMDATA,item,i);}
 if(rowCount){if(old<0||old>=rowCount)old=0;SendMessage(list,LB_SETCURSEL,old,0);}
 SendMessage(list,WM_SETREDRAW,TRUE,0);resizePanel();InvalidateRect(list,NULL,TRUE);
}
static int actionIndex(int k){switch(k){case K_GOOGLE:return 0;case K_BING:return 1;case K_XHS:return 2;case K_LOCAL:return 3;case K_GOOGLE_LIVE:return 4;case K_TRANSLATE:return 5;default:return -1;}}
static void loadUsage(void){DWORD n=sizeof(usage),type=0;DWORD tmp[6]={0};if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\JieH\\NativeSearch",L"ActionCounts",RRF_RT_REG_BINARY,&type,tmp,&n)==ERROR_SUCCESS&&n==sizeof(tmp)){for(int i=0;i<6;i++)usage[i]=min(tmp[i],1000);}}
static void recordAction(int k){int i=actionIndex(k);if(i<0)return;if(usage[i]>=1000)for(int j=0;j<6;j++)usage[j]/=2;usage[i]++;if(!visualTest)RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\JieH\\NativeSearch",L"ActionCounts",REG_BINARY,usage,sizeof(usage));}
static int baseRank(const Row *r,const wchar_t *q){
 if(r->kind==K_LINK)return 1000;
 if(preciseRow(r,q))return 980;
 if(r->kind==K_FILE||r->kind==K_FOLDER){const wchar_t *base=wcsrchr(r->target,L'\\');if(base&&!_wcsicmp(base+1,q))return 940;}
 BOOL sentence=liveEligible(q);BOOL latinWord=*q!=0;for(const wchar_t *p=q;*p;p++)if(!((*p>=L'A'&&*p<=L'Z')||(*p>=L'a'&&*p<=L'z')||*p==L'-'))latinWord=FALSE;
 if(r->kind==K_APP||r->kind==K_SETTINGS)return sentence?380:(_wcsnicmp(r->title,q,wcslen(q))==0?715:600);
 if(r->kind==K_GOOGLE_LIVE)return sentence?900:latinWord?730:620;
 if(r->kind==K_TRANSLATE)return sentence?890:latinWord?720:610;
 if(r->kind==K_GOOGLE)return sentence?650:700;
 if(r->kind==K_BING)return sentence?640:690;
 if(r->kind==K_XHS)return sentence?630:680;
 if(r->kind==K_LOCAL)return sentence?590:660;
 if(r->kind==K_FILE||r->kind==K_FOLDER)return sentence?280:640;
 return 0;
}
static int rowRank(const Row *r,const wchar_t *q){int base=baseRank(r,q),i=actionIndex(r->kind);if(base>=940||i<0)return base;DWORD maxCount=1;for(int j=0;j<6;j++)if(usage[j]>maxCount)maxCount=usage[j];return base+(int)(usage[i]*60/(maxCount+4));}
static void sortRows(void){for(int i=1;i<rowCount;i++){Row temp=rows[i];int rank=rowRank(&temp,current),j=i;while(j>0&&rowRank(&rows[j-1],current)<rank){rows[j]=rows[j-1];j--;}rows[j]=temp;}}
static void immediateRows(void){
 releaseRows(rows,rowCount);rowCount=0;
 if(localOnly){addRow(rows,&rowCount,K_INFO,*current?L"搜索中…":L"输入文件名或路径",L"",L"");return;}
 wchar_t link[PATH_LIMIT];
 if(isLink(current,link,PATH_LIMIT))addRow(rows,&rowCount,K_LINK,L"打开链接",link,link);
 addRow(rows,&rowCount,K_GOOGLE_LIVE,L"谷歌翻译",L"",current);
 if(localPreviewEligible(current)){wchar_t localTitle[260];copyw(localTitle,260,L"本地翻译");if(previewState==2)previewLabel(localTitle,260);else if(previewState==1)copyw(localTitle,260,L"本地翻译 · 查询中");addRow(rows,&rowCount,K_TRANSLATE,localTitle,L"",current);}
 if(*current){
 addRow(rows,&rowCount,K_GOOGLE,L"Google",L"",current);
 addRow(rows,&rowCount,K_BING,L"Bing",L"",current);
 addRow(rows,&rowCount,K_XHS,L"小红书",L"",current);
 }
 addRow(rows,&rowCount,K_LOCAL,L"本地搜索",L"",current);
 sortRows();
}
static void scheduleQuery(void){
 if(translationMode)return;
 GetWindowTextW(edit,current,QUERY_LIMIT+1);trim(current);selectionTouched=FALSE;wheelRemainder=0;pressedKind=-1;pressedWordAction=0;InterlockedIncrement(&uiGeneration);
 KillTimer(win,TIMER_QUERY);KillTimer(win,TIMER_LOCAL_PREVIEW);previewState=0;SecureZeroMemory(previewText,sizeof(previewText));if(!localOnly&&!imeComposing&&localPreviewEligible(current)){if(cacheGet(FALSE,current,previewText))previewState=2;else if(nativeDictionary(current,previewText,TRANSCAP)==1){previewState=2;InterlockedIncrement(&dictHits);cachePut(FALSE,current,previewText);}else if(wcslen(current)>1){previewState=1;SetTimer(win,TIMER_LOCAL_PREVIEW,600,NULL);}}immediateRows();fillList(0);if(*current)SetTimer(win,TIMER_QUERY,75,NULL);
}
static void sendJob(void){
 KillTimer(win,TIMER_QUERY);
 EnterCriticalSection(&workCS);copyw(job.query,QUERY_LIMIT+1,current);job.generation=InterlockedCompareExchange(&uiGeneration,0,0);job.local=localOnly;job.translate=FALSE;LeaveCriticalSection(&workCS);SetEvent(workEvent);
}
static void clearTranslation(void){
 KillTimer(win,TIMER_LOCAL_PREVIEW);KillTimer(win,TIMER_LOCAL_INPUT);previewState=0;SecureZeroMemory(previewText,sizeof(previewText));InterlockedIncrement(&uiGeneration);translationMode=FALSE;liveDetail=FALSE;pinned=FALSE;translationPending=FALSE;
 sourceUpdating=TRUE;SetWindowTextW(sourceEdit,L"");sourceUpdating=FALSE;SetWindowTextW(translationEdit,L"");
 SendMessage(sourceEdit,EM_EMPTYUNDOBUFFER,0,0);SendMessage(translationEdit,EM_EMPTYUNDOBUFFER,0,0);
 EnterCriticalSection(&workCS);SecureZeroMemory(job.query,sizeof(job.query));SecureZeroMemory(liveJob.query,sizeof(liveJob.query));LeaveCriticalSection(&workCS);
}
static void hide(void){shown=FALSE;imeComposing=FALSE;clipTruncated=FALSE;KillTimer(win,TIMER_QUERY);clearTranslation();ShowWindow(win,SW_HIDE);SetWindowTextW(edit,L"");releaseRows(rows,rowCount);SecureZeroMemory(rows,sizeof(rows));rowCount=0;localOnly=FALSE;SecureZeroMemory(baseQuery,sizeof(baseQuery));SecureZeroMemory(current,sizeof(current));SendMessage(edit,EM_EMPTYUNDOBUFFER,0,0);SendMessage(list,LB_RESETCONTENT,0,0);}
static void returnToSearch(void){BOOL restore=localOnly;clearTranslation();localOnly=FALSE;if(restore){searchUpdating=TRUE;SetWindowTextW(edit,baseQuery);searchUpdating=FALSE;SecureZeroMemory(baseQuery,sizeof(baseQuery));}SendMessage(edit,EM_SETCUEBANNER,TRUE,(LPARAM)L"搜索或粘贴内容");SetWindowPos(win,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);scheduleQuery();SetFocus(edit);SendMessage(edit,EM_SETSEL,0,-1);}
static void escapeSearch(void){
 if(translationMode||localOnly){returnToSearch();return;}
 if(GetWindowTextLengthW(edit)>0){clipTruncated=FALSE;searchUpdating=TRUE;SetWindowTextW(edit,L"");SendMessage(edit,EM_EMPTYUNDOBUFFER,0,0);searchUpdating=FALSE;scheduleQuery();SetFocus(edit);}else hide();
}
static void submitTranslation(void){
 if(!translationMode)return;KillTimer(win,TIMER_LOCAL_INPUT);wchar_t q[QUERY_LIMIT+1];GetWindowTextW(sourceEdit,q,QUERY_LIMIT+1);trim(q);
 LONG gen=InterlockedIncrement(&uiGeneration);translationPending=FALSE;
 if(!*q){SetWindowTextW(translationEdit,L"");SecureZeroMemory(q,sizeof(q));return;}
 wchar_t cached[TRANSCAP];if(cacheGet(liveDetail,q,cached)){SetWindowTextW(translationEdit,cached);SecureZeroMemory(cached,sizeof(cached));SecureZeroMemory(q,sizeof(q));return;}translationRequests++;if(liveDetail)googleRequests++;translationPending=TRUE;SetWindowTextW(translationEdit,L"翻译中…");
 EnterCriticalSection(&workCS);
 if(liveDetail){copyw(liveJob.query,QUERY_LIMIT+1,q);liveJob.generation=gen;liveJob.preview=FALSE;}
 else{copyw(job.query,QUERY_LIMIT+1,q);job.generation=gen;job.local=FALSE;job.translate=TRUE;}
 LeaveCriticalSection(&workCS);SetEvent(liveDetail?liveEvent:workEvent);SecureZeroMemory(q,sizeof(q));
}
static BOOL clipboardText(wchar_t *out,size_t cap){
 BOOL ok=FALSE;out[0]=0;if(OpenClipboard(win)){HANDLE h=GetClipboardData(CF_UNICODETEXT);if(h){const wchar_t *v=GlobalLock(h);if(v){size_t avail=GlobalSize(h)/sizeof(wchar_t),n=wcsnlen(v,avail);if(n>0&&n<cap){memcpy(out,v,n*sizeof(wchar_t));out[n]=0;ok=TRUE;}GlobalUnlock(h);}}CloseClipboard();}return ok;
}
static void setSource(const wchar_t *q){sourceUpdating=TRUE;SetWindowTextW(sourceEdit,q);sourceUpdating=FALSE;SendMessage(sourceEdit,EM_EMPTYUNDOBUFFER,0,0);SetFocus(sourceEdit);SendMessage(sourceEdit,EM_SETSEL,0,-1);}
static void pasteTranslation(void){wchar_t q[QUERY_LIMIT+1];if(clipboardText(q,QUERY_LIMIT+1)){setSource(q);submitTranslation();}else SetWindowTextW(translationEdit,L"剪贴板无文字，或超过 2048 字符。");SecureZeroMemory(q,sizeof(q));}
static void openTranslation(BOOL google,const wchar_t *q){
 if(translationMode)return;KillTimer(win,TIMER_QUERY);KillTimer(win,TIMER_LOCAL_PREVIEW);InterlockedIncrement(&uiGeneration);translationMode=TRUE;liveDetail=google;pinned=TRUE;translationPending=FALSE;
 SetWindowTextW(pinBtn,L"取消置顶");SetWindowPos(win,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);SetWindowTextW(translationEdit,L"");resizePanel();setSource(q);if(!google&&previewState==2&&!wcscmp(q,current)){SetWindowTextW(translationEdit,previewText);}else submitTranslation();previewState=0;SecureZeroMemory(previewText,sizeof(previewText));
}
static void openLocalSearch(void){
 if(localOnly)return;copyw(baseQuery,QUERY_LIMIT+1,current);localOnly=TRUE;pinned=TRUE;SetWindowTextW(pinBtn,L"取消置顶");SetWindowPos(win,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
 SendMessage(edit,EM_SETCUEBANNER,TRUE,(LPARAM)L"搜索文件或文件夹");scheduleQuery();SetFocus(edit);SendMessage(edit,EM_SETSEL,0,-1);
}
static void openResult(void){
 if(translationMode)return;
 int idx=(int)SendMessage(list,LB_GETCURSEL,0,0);if(idx<0||idx>=rowCount)return;
 Row r=rows[idx];if(r.kind==K_INFO)return;recordAction(r.kind);
 if(r.kind==K_LOCAL){openLocalSearch();return;}
 if(r.kind==K_GOOGLE_LIVE||r.kind==K_TRANSLATE){openTranslation(r.kind==K_GOOGLE_LIVE,r.target);return;}
 if(r.kind>=K_GOOGLE&&r.kind<=K_XHS){
 wchar_t *encoded=encodeUrl(r.target);
 if(encoded){const wchar_t *pr=prefix(r.kind,r.target);size_t n=wcslen(pr)+wcslen(encoded)+1;wchar_t *url=malloc(n*sizeof(wchar_t));
 if(url){swprintf(url,n,L"%ls%ls",pr,encoded);hide();ShellExecuteW(NULL,L"open",url,NULL,NULL,SW_SHOWNORMAL);free(url);}free(encoded);}return;
 }
 if(*r.target){if(!localOnly)hide();HINSTANCE result=ShellExecuteW(NULL,L"open",r.target,NULL,NULL,SW_SHOWNORMAL);if((INT_PTR)result<=32)MessageBoxW(NULL,L"无法打开。",L"NativeSearch",MB_OK|MB_ICONWARNING);}
}
static void moveSelection(int delta){
 if(!rowCount||translationMode)return;selectionTouched=TRUE;int curr=(int)SendMessage(list,LB_GETCURSEL,0,0);
 if(curr<0)curr=0;curr+=delta;if(curr<0)curr=0;if(curr>=rowCount)curr=rowCount-1;SendMessage(list,LB_SETCURSEL,curr,0);InvalidateRect(list,NULL,FALSE);
}
static LRESULT CALLBACK editProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data){
 (void)id;(void)data;
 if(msg==WM_GETDLGCODE)return DefSubclassProc(h,msg,wp,lp)|DLGC_WANTALLKEYS;
 if(msg==WM_IME_STARTCOMPOSITION){imeComposing=TRUE;KillTimer(win,TIMER_QUERY);KillTimer(win,TIMER_LOCAL_PREVIEW);InterlockedIncrement(&uiGeneration);}if(msg==WM_IME_ENDCOMPOSITION){imeComposing=FALSE;LRESULT result=DefSubclassProc(h,msg,wp,lp);if(shown)scheduleQuery();return result;}
 if(msg==WM_KEYDOWN&&!imeComposing){ if(wp==VK_DOWN){moveSelection(1);return 0;}if(wp==VK_UP){moveSelection(-1);return 0;}if(wp==VK_RETURN){openResult();return 0;}if(wp==VK_ESCAPE){if(lp&(1L<<30))return 0;escapeSearch();return 0;}if(wp==VK_TAB){moveSelection((GetKeyState(VK_SHIFT)&0x8000)?-1:1);return 0;} }
 if(msg==WM_CHAR&&!imeComposing&&(wp==VK_RETURN||wp==VK_ESCAPE||wp==VK_TAB))return 0;
 return DefSubclassProc(h,msg,wp,lp);
}
static LRESULT CALLBACK translationProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data){
 (void)id;(void)data;
 if(h==sourceEdit){if(msg==WM_IME_STARTCOMPOSITION){imeComposing=TRUE;KillTimer(win,TIMER_LOCAL_INPUT);}if(msg==WM_IME_ENDCOMPOSITION){imeComposing=FALSE;if(translationMode&&!liveDetail)SetTimer(win,TIMER_LOCAL_INPUT,600,NULL);}}
 if(msg==WM_KEYDOWN&&!imeComposing){
  if(wp==VK_ESCAPE){if(!(lp&(1L<<30)))returnToSearch();return 0;}
  if(wp=='V'&&(GetKeyState(VK_CONTROL)&0x8000)){if(translationMode)pasteTranslation();else if(localOnly){SetFocus(edit);SendMessage(edit,WM_PASTE,0,0);}return 0;}
  if(wp==VK_RETURN&&h==sourceEdit&&!(GetKeyState(VK_SHIFT)&0x8000)){submitTranslation();return 0;}
  if(wp=='A'&&(GetKeyState(VK_CONTROL)&0x8000)&&(h==sourceEdit||h==translationEdit)){SendMessage(h,EM_SETSEL,0,-1);return 0;}
 }
 if(translationMode&&msg==WM_PASTE){pasteTranslation();return 0;}
 if(msg==WM_CHAR&&!imeComposing&&(wp==VK_ESCAPE||(h==sourceEdit&&wp==VK_RETURN&&!(GetKeyState(VK_SHIFT)&0x8000))||wp==22))return 0;
 return DefSubclassProc(h,msg,wp,lp);
}
static int rowWordAction(HWND h,DWORD hit,int x){
 if(HIWORD(hit)||LOWORD(hit)>=rowCount)return 0;Row *r=&rows[LOWORD(hit)];if(r->kind!=K_TRANSLATE||!validWord(r->target))return 0;
 RECT rc;GetClientRect(h,&rc);int w=rc.right;return x>=w-px(37)&&x<w-px(8)?2:x>=w-px(69)&&x<w-px(40)?1:0;
}
static LRESULT CALLBACK listProc(HWND h,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data){
 (void)id;(void)data;
 if(msg==WM_KEYDOWN){if(wp==VK_RETURN){openResult();return 0;}if(wp==VK_ESCAPE){if(lp&(1L<<30))return 0;escapeSearch();return 0;}if(wp==VK_UP||wp==VK_DOWN||wp==VK_PRIOR||wp==VK_NEXT)selectionTouched=TRUE;}
 if(msg==WM_MOUSEWHEEL){int top=(int)SendMessage(h,LB_GETTOPINDEX,0,0);wheelRemainder+=GET_WHEEL_DELTA_WPARAM(wp);int change=wheelRemainder/WHEEL_DELTA;wheelRemainder%=WHEEL_DELTA;RECT rc;GetClientRect(h,&rc);int visible=(rc.bottom-rc.top)/px(ROW_HEIGHT);int max=rowCount-visible;if(max<0)max=0;top-=change*3;if(top<0)top=0;if(top>max)top=max;SendMessage(h,LB_SETTOPINDEX,top,0);return 0;}
 if(msg==WM_LBUTTONDOWN){DWORD hit=(DWORD)SendMessage(h,LB_ITEMFROMPOINT,0,lp);pressedKind=-1;pressedWordAction=rowWordAction(h,hit,GET_X_LPARAM(lp));selectionTouched=TRUE;if(HIWORD(hit)==0&&LOWORD(hit)<rowCount){pressedKind=rows[LOWORD(hit)].kind;copyw(pressedTarget,PATH_LIMIT,rows[LOWORD(hit)].target);}}
 if(msg==WM_LBUTTONUP){DWORD hit=(DWORD)SendMessage(h,LB_ITEMFROMPOINT,0,lp);LRESULT res=DefSubclassProc(h,msg,wp,lp);if(HIWORD(hit)==0&&LOWORD(hit)<rowCount&&pressedKind==rows[LOWORD(hit)].kind&&!wcscmp(pressedTarget,rows[LOWORD(hit)].target)){SendMessage(h,LB_SETCURSEL,LOWORD(hit),0);pressedKind=-1;int action=rowWordAction(h,hit,GET_X_LPARAM(lp));if(action&&action==pressedWordAction)launchWordTool(action,rows[LOWORD(hit)].target);else if(!action&&!pressedWordAction)openResult();}pressedKind=-1;pressedWordAction=0;return res;}
 return DefSubclassProc(h,msg,wp,lp);
}
static void drawWordAction(HDC dc,int action,int cx,int cy,COLORREF ink){
 HPEN pen=CreatePen(PS_SOLID,max(1,px(1)),ink);HGDIOBJ oldP=SelectObject(dc,pen),oldB=SelectObject(dc,GetStockObject(NULL_BRUSH));
 if(action==1){POINT p[]={{cx-px(7),cy-px(3)},{cx-px(4),cy-px(3)},{cx,cy-px(7)},{cx,cy+px(7)},{cx-px(4),cy+px(3)},{cx-px(7),cy+px(3)}};Polygon(dc,p,6);
  Arc(dc,cx-px(2),cy-px(5),cx+px(6),cy+px(5),cx+px(4),cy+px(4),cx+px(4),cy-px(4));Arc(dc,cx-px(3),cy-px(8),cx+px(10),cy+px(8),cx+px(7),cy+px(6),cx+px(7),cy-px(6));}
 else{POINT p[]={{cx,cy-px(8)},{cx+px(2),cy-px(2)},{cx+px(8),cy-px(2)},{cx+px(3),cy+px(2)},{cx+px(5),cy+px(8)},{cx,cy+px(4)},{cx-px(5),cy+px(8)},{cx-px(3),cy+px(2)},{cx-px(8),cy-px(2)},{cx-px(2),cy-px(2)}};Polygon(dc,p,10);}
 SelectObject(dc,oldB);SelectObject(dc,oldP);DeleteObject(pen);
}
static const wchar_t *kindTag(int kind){
 switch(kind){case K_GOOGLE_LIVE:return L"在线";case K_TRANSLATE:return L"本地";case K_LOCAL:return L"文件";case K_APP:return L"应用";case K_SETTINGS:return L"设置";case K_FOLDER:return L"文件夹";case K_FILE:return L"文件";default:return L"";}}
static void drawRow(DRAWITEMSTRUCT *d){
 if(d->itemID==(UINT)-1)return;int idx=(int)d->itemData;if(idx<0||idx>=rowCount)return;Row *r=&rows[idx];HDC target=d->hDC;RECT rr=d->rcItem;BOOL selected=(d->itemState&ODS_SELECTED)!=0;
 int w=rr.right-rr.left,h=rr.bottom-rr.top;HDC dc=CreateCompatibleDC(target);HBITMAP buf=CreateCompatibleBitmap(target,w,h);if(!dc||!buf){if(dc)DeleteDC(dc);if(buf)DeleteObject(buf);return;}HGDIOBJ bitmap=SelectObject(dc,buf);RECT rc={0,0,w,h};FillRect(dc,&rc,bgBrush);
 if(selected)shape(dc,sel,px(3),px(2),w-px(3),h-px(2),px(11));
 int x=px(13),y=(h-px(29))/2;COLORREF iconBg=selected?sel:bg;
 if(r->icon)DrawIconEx(dc,x,y,r->icon,px(29),px(29),0,NULL,DI_NORMAL);else drawBadge(dc,r->kind,x,y,px(29),iconBg);
 SetBkMode(dc,TRANSPARENT);HGDIOBJ old=SelectObject(dc,fTitle);SetTextColor(dc,fg);
 BOOL showpath=r->kind==K_FILE||r->kind==K_FOLDER||r->kind==K_LINK;
 RECT t={px(57),showpath?px(3):0,w-px(85),showpath?px(23):h};if(r->kind==K_TRANSLATE&&previewState==2){t.top=px(3);t.bottom=h-px(2);DrawTextW(dc,r->title,-1,&t,DT_WORDBREAK|DT_EDITCONTROL|DT_END_ELLIPSIS|DT_NOPREFIX);}else DrawTextW(dc,r->title,-1,&t,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
 SelectObject(dc,fSub);SetTextColor(dc,muted);
 if(showpath){RECT sub={t.left,px(23),w-px(90),h-px(3)};DrawTextW(dc,r->sub,-1,&sub,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);}
 if(r->kind==K_TRANSLATE&&validWord(r->target)){drawWordAction(dc,1,w-px(54),h/2,accent);drawWordAction(dc,2,w-px(22),h/2,accent);}else{const wchar_t *tag=kindTag(r->kind);RECT meta={w-px(167),0,w-px(23),showpath?px(25):h};DrawTextW(dc,tag,-1,&meta,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);}
 SelectObject(dc,old);BitBlt(target,rr.left,rr.top,w,h,dc,0,0,SRCCOPY);SelectObject(dc,bitmap);DeleteObject(buf);DeleteDC(dc);
}
static void activate(BOOL paste,const wchar_t *demo){
 if(shown&&IsWindowVisible(win)){if(translationMode){SetForegroundWindow(win);if(paste)pasteTranslation();else SetFocus(sourceEdit);return;}if(localOnly){SetForegroundWindow(win);SetFocus(edit);if(paste){wchar_t q[QUERY_LIMIT+1];if(clipboardText(q,QUERY_LIMIT+1)){searchUpdating=TRUE;SetWindowTextW(edit,q);searchUpdating=FALSE;scheduleQuery();}SecureZeroMemory(q,sizeof(q));}SendMessage(edit,EM_SETSEL,0,-1);return;}hide();return;}
 current[0]=0;localOnly=FALSE;clipTruncated=FALSE;centerDefault=TRUE;getTheme();
 POINT pt;GetCursorPos(&pt);HMONITOR m=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);MONITORINFO mi={sizeof(mi)};GetMonitorInfoW(m,&mi);
 UINT d=GetDpiForWindow(win);if(d)dpi=d;makeFonts();int width=min(px(panelWidths[0]),mi.rcWork.right-mi.rcWork.left);
 int x=mi.rcWork.left+(mi.rcWork.right-mi.rcWork.left-width)/2,y=mi.rcWork.top+(mi.rcWork.bottom-mi.rcWork.top-px(68))/2;
 SetWindowPos(win,HWND_TOPMOST,x,y,width,px(68),SWP_NOACTIVATE);
 UINT actual=GetDpiForWindow(win);if(actual&&actual!=dpi){dpi=actual;makeFonts();}width=min(px(panelWidths[0]),mi.rcWork.right-mi.rcWork.left);x=mi.rcWork.left+(mi.rcWork.right-mi.rcWork.left-width)/2;SetWindowPos(win,HWND_TOPMOST,x,y,width,px(68),SWP_NOACTIVATE);
 if(demo)copyw(current,QUERY_LIMIT+1,demo);
 else if(paste&&OpenClipboard(win)){
 HANDLE h=GetClipboardData(CF_UNICODETEXT);if(h){
 const wchar_t *clip=GlobalLock(h);if(clip){size_t avail=GlobalSize(h)/sizeof(wchar_t),cap=avail<QUERY_LIMIT+1?avail:QUERY_LIMIT+1;size_t n=wcsnlen(clip,cap);clipTruncated=n>QUERY_LIMIT;if(n>QUERY_LIMIT)n=QUERY_LIMIT;memcpy(current,clip,n*sizeof(wchar_t));current[n]=0;GlobalUnlock(h);}
 }CloseClipboard();}
 shown=TRUE;searchUpdating=TRUE;SetWindowTextW(edit,current);searchUpdating=FALSE;scheduleQuery();
 ShowWindow(win,SW_SHOWNORMAL);SetForegroundWindow(win);SetFocus(edit);SendMessage(edit,EM_SETSEL,0,-1);
}
static void drawButton(DRAWITEMSTRUCT *d){
 RECT r=d->rcItem;HDC dc=d->hDC;FillRect(dc,&r,bgBrush);wchar_t text[48];GetWindowTextW(d->hwndItem,text,48);
 BOOL pin=d->hwndItem==pinBtn;BOOL active=d->hwndItem==runBtn;COLORREF color=active?accent:pin&&pinned?sel:pin?bg:field;
 if(d->itemState&ODS_SELECTED)color=sel;shape(dc,color,r.left,r.top,r.right,r.bottom,px(9));COLORREF ink=active?(dark?RGB(26,35,50):RGB(255,255,255)):fg;
 if(pin){
 ink=pinned?accent:muted;int cx=(r.left+r.right)/2,cy=(r.top+r.bottom)/2;POINT v[]={{cx-px(4),cy-px(6)},{cx+px(4),cy-px(6)},{cx+px(3),cy-px(2)},{cx+px(5),cy+px(1)},{cx-px(5),cy+px(1)},{cx-px(3),cy-px(2)}};HPEN pen=CreatePen(PS_SOLID,max(1,px(1)),ink);HBRUSH brush=pinned?CreateSolidBrush(ink):(HBRUSH)GetStockObject(NULL_BRUSH);HGDIOBJ oldP=SelectObject(dc,pen),oldB=SelectObject(dc,brush);Polygon(dc,v,6);MoveToEx(dc,cx,cy+px(1),NULL);LineTo(dc,cx,cy+px(7));SelectObject(dc,oldB);SelectObject(dc,oldP);if(pinned)DeleteObject(brush);DeleteObject(pen);
 }else if(d->hwndItem==speakBtn||d->hwndItem==favoriteBtn)drawWordAction(dc,d->hwndItem==speakBtn?1:2,(r.left+r.right)/2,(r.top+r.bottom)/2,accent);else label(dc,text,px(13),FW_NORMAL,ink,r.left,r.top,r.right,r.bottom);
}
static void drawPanel(void){
 PAINTSTRUCT ps;HDC target=BeginPaint(win,&ps);RECT rc;GetClientRect(win,&rc);int w=rc.right,h=rc.bottom;HDC dc=CreateCompatibleDC(target);HBITMAP buf=CreateCompatibleBitmap(target,w,h);
 if(!dc||!buf){if(dc)DeleteDC(dc);if(buf)DeleteObject(buf);EndPaint(win,&ps);return;}HGDIOBJ old=SelectObject(dc,buf);FillRect(dc,&rc,bgBrush);
 if(translationMode){
  drawBadge(dc,liveDetail?K_GOOGLE_LIVE:K_TRANSLATE,px(64),px(13),px(27),bg);
  HGDIOBJ oldFont=SelectObject(dc,fTitle);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,fg);RECT title={px(98),px(8),w-px(122),px(44)};DrawTextW(dc,liveDetail?L"谷歌翻译":L"本地翻译",-1,&title,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);SelectObject(dc,oldFont);
  int sh=(h-px(145))/2;if(sh<px(60))sh=px(60);int top=px(80)+sh+px(35);
  label(dc,L"原文",px(13),FW_NORMAL,muted,px(22),px(48),px(65),px(76));
  shape(dc,field,px(14),px(75),w-px(14),px(80)+sh+px(8),px(12));
  label(dc,L"译文",px(13),FW_NORMAL,muted,px(22),top-px(32),px(65),top-px(5));
  shape(dc,field,px(14),top-px(5),w-px(14),h-px(14),px(12));
 }else if(localOnly){
 drawBadge(dc,K_LOCAL,px(64),px(13),px(27),bg);
 HGDIOBJ prev=SelectObject(dc,fTitle);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,fg);RECT title={px(98),px(8),w-px(60),px(44)};DrawTextW(dc,L"本地搜索",-1,&title,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);SelectObject(dc,prev);
 ellipseLine(dc,muted,px(2),px(21),px(60),px(39),px(78));line(dc,muted,px(2),px(36),px(76),px(44),px(84));line(dc,border,px(1),px(16),px(99),w-px(16),px(99));
 }else{
 ellipseLine(dc,muted,px(2),px(23),px(23),px(43),px(43));line(dc,muted,px(2),px(40),px(40),px(49),px(49));
 if(rowCount)line(dc,border,px(1),px(16),px(67),w-px(16),px(67));}
 /* A small grip without extra footer text. */
 COLORREF grip=border;for(int i=0;i<3;i++)line(dc,grip,max(1,px(1)),w-px(7+4*i),h-px(5),w-px(5),h-px(7+4*i));
 BitBlt(target,0,0,w,h,dc,0,0,SRCCOPY);SelectObject(dc,old);DeleteObject(buf);DeleteDC(dc);EndPaint(win,&ps);
}
static LRESULT CALLBACK wndproc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_NCCALCSIZE:if(wp)return 0;break;
 case WM_NCHITTEST:{POINT pt={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};RECT r;ScreenToClient(h,&pt);GetClientRect(h,&r);return hitPanel(pt.x,pt.y,r.right,r.bottom);}
 case WM_GETMINMAXINFO:{MINMAXINFO *info=(MINMAXINFO*)lp;MONITORINFO mi={sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi);
  int mw=mi.rcWork.right-mi.rcWork.left,mh=mi.rcWork.bottom-mi.rcWork.top;
  info->ptMinTrackSize.x=min(px(420),mw);info->ptMinTrackSize.y=min(px(minPanelHeight()),mh);
  info->ptMaxTrackSize.x=min(px(1600),mw);info->ptMaxTrackSize.y=min(px(1400),mh);return 0;}
 case WM_ENTERSIZEMOVE:inSizeMove=TRUE;sizeChanged=FALSE;GetWindowRect(h,&dragStart);return 0;
 case WM_SIZING:sizeChanged=TRUE;return TRUE;
 case WM_SIZE:if(inSizeMove&&edit&&list)layoutPanel();return 0;
 case WM_EXITSIZEMOVE:{RECT r;GetWindowRect(h,&r);inSizeMove=FALSE;
  if(r.left!=dragStart.left||r.top!=dragStart.top||sizeChanged)centerDefault=FALSE;
  if(sizeChanged){int mode=panelMode();if(r.right-r.left!=dragStart.right-dragStart.left)panelWidths[mode]=max(420,min(1600,MulDiv(r.right-r.left,96,dpi)));if(r.bottom-r.top!=dragStart.bottom-dragStart.top)panelHeights[mode]=max(minPanelHeight(),min(1400,MulDiv(r.bottom-r.top,96,dpi)));savePanelSizes();}
  sizeChanged=FALSE;resizePanel();return 0;}

 case WM_CREATE:win=h;dpi=GetDpiForWindow(h);if(!dpi)dpi=96;getTheme();
 edit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL|WS_TABSTOP,0,0,0,0,h,(HMENU)1001,inst,NULL);
 list=CreateWindowExW(0,L"LISTBOX",L"",WS_CHILD|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,0,0,0,0,h,(HMENU)1002,inst,NULL);
 translationEdit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY|WS_TABSTOP,0,0,0,0,h,(HMENU)1003,inst,NULL);
 sourceEdit=CreateWindowExW(0,L"EDIT",L"",WS_CHILD|WS_VSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_TABSTOP,0,0,0,0,h,(HMENU)1004,inst,NULL);
 backBtn=CreateWindowW(L"BUTTON",L"返回",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,0,0,h,(HMENU)1010,inst,NULL);
 pinBtn=CreateWindowW(L"BUTTON",L"取消置顶",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,0,0,h,(HMENU)1011,inst,NULL);
 pasteBtn=CreateWindowW(L"BUTTON",L"粘贴",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,0,0,h,(HMENU)1012,inst,NULL);
 runBtn=CreateWindowW(L"BUTTON",L"翻译",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,0,0,h,(HMENU)1013,inst,NULL);
 copyBtn=CreateWindowW(L"BUTTON",L"复制",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,0,0,h,(HMENU)1014,inst,NULL);
 speakBtn=CreateWindowW(L"BUTTON",L"英文发音",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,0,0,h,(HMENU)1015,inst,NULL);
 favoriteBtn=CreateWindowW(L"BUTTON",L"收藏到欧路",WS_CHILD|BS_OWNERDRAW|WS_TABSTOP,0,0,0,0,h,(HMENU)1016,inst,NULL);
 SendMessage(sourceEdit,EM_SETLIMITTEXT,QUERY_LIMIT,0);
 HWND buttons[]={sourceEdit,backBtn,pinBtn,pasteBtn,runBtn,copyBtn,speakBtn,favoriteBtn};for(int i=0;i<8;i++)SetWindowSubclass(buttons[i],translationProc,4+i,0);
 SendMessage(edit,EM_SETLIMITTEXT,QUERY_LIMIT,0);SendMessage(edit,EM_SETCUEBANNER,TRUE,(LPARAM)L"搜索或粘贴内容");
 SetWindowSubclass(edit,editProc,1,0);SetWindowSubclass(list,listProc,2,0);SetWindowSubclass(translationEdit,translationProc,3,0);makeFonts();return 0;
 case WM_PAINT:drawPanel();return 0;
 case WM_ERASEBKGND:return 1;
 case WM_CTLCOLOREDIT:{HDC dc=(HDC)wp;SetTextColor(dc,fg);BOOL src=(HWND)lp==sourceEdit;SetBkColor(dc,src?field:bg);return (LRESULT)(src?editBrush:bgBrush);}
 case WM_CTLCOLORSTATIC:if((HWND)lp==translationEdit){HDC dc=(HDC)wp;SetTextColor(dc,fg);SetBkColor(dc,field);return (LRESULT)editBrush;}break;
 case WM_CTLCOLORLISTBOX:{HDC dc=(HDC)wp;SetTextColor(dc,fg);SetBkColor(dc,bg);return (LRESULT)bgBrush;}
 case WM_MEASUREITEM:{MEASUREITEMSTRUCT *mi=(MEASUREITEMSTRUCT*)lp;mi->itemHeight=px(ROW_HEIGHT);return TRUE;}
 case WM_DRAWITEM:if(((DRAWITEMSTRUCT*)lp)->CtlType==ODT_BUTTON)drawButton((DRAWITEMSTRUCT*)lp);else drawRow((DRAWITEMSTRUCT*)lp);return TRUE;
 case WM_COMMAND:if(LOWORD(wp)==1001&&HIWORD(wp)==EN_CHANGE){if(shown&&!searchUpdating&&!imeComposing)scheduleQuery();return 0;}
 if(LOWORD(wp)==1002&&(HIWORD(wp)==LBN_DBLCLK)){return 0;}
 if(LOWORD(wp)==1004&&HIWORD(wp)==EN_CHANGE&&translationMode&&!sourceUpdating){InterlockedIncrement(&uiGeneration);translationPending=FALSE;SetWindowTextW(translationEdit,L"");KillTimer(win,TIMER_LOCAL_INPUT);if(!liveDetail&&!imeComposing){wchar_t q[QUERY_LIMIT+1],cached[TRANSCAP];GetWindowTextW(sourceEdit,q,QUERY_LIMIT+1);trim(q);BOOL ok=FALSE;if(*q){ok=cacheGet(FALSE,q,cached);if(!ok&&nativeDictionary(q,cached,TRANSCAP)==1){InterlockedIncrement(&dictHits);cachePut(FALSE,q,cached);ok=TRUE;}if(ok)SetWindowTextW(translationEdit,cached);else SetTimer(win,TIMER_LOCAL_INPUT,600,NULL);}SecureZeroMemory(q,sizeof(q));SecureZeroMemory(cached,sizeof(cached));}return 0;}
 if(LOWORD(wp)==1010){returnToSearch();return 0;}
 if(LOWORD(wp)==1011){pinned=!pinned;SetWindowTextW(pinBtn,pinned?L"取消置顶":L"置顶");SetWindowPos(win,pinned?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);InvalidateRect(pinBtn,NULL,TRUE);SetFocus(translationMode?sourceEdit:edit);return 0;}
 if(LOWORD(wp)==1012){pasteTranslation();return 0;}
 if(LOWORD(wp)==1013){submitTranslation();SetFocus(sourceEdit);return 0;}
 if(LOWORD(wp)==1014){SetFocus(translationEdit);SendMessage(translationEdit,EM_SETSEL,0,-1);SendMessage(translationEdit,WM_COPY,0,0);return 0;}
 if(LOWORD(wp)==1015||LOWORD(wp)==1016){translationWordAction(LOWORD(wp)==1015?1:2);return 0;}
 if(LOWORD(wp)==2003){launchWordTool(3,L"");return 0;}
 if(LOWORD(wp)==2001){activate(FALSE,NULL);return 0;}if(LOWORD(wp)==2002){DestroyWindow(h);return 0;}break;
 case WM_LBUTTONUP:break;
 case WM_TIMER:if(wp==TIMER_QUERY){KillTimer(win,TIMER_QUERY);if(shown&&!translationMode&&!imeComposing&&*current)sendJob();return 0;}
 if(wp==TIMER_LOCAL_INPUT){KillTimer(win,TIMER_LOCAL_INPUT);if(shown&&translationMode&&!liveDetail&&!imeComposing)submitTranslation();return 0;}
 if(wp==TIMER_LOCAL_PREVIEW){KillTimer(win,TIMER_LOCAL_PREVIEW);if(shown&&!translationMode&&!localOnly&&!imeComposing&&previewState==1&&localPreviewEligible(current)){
  BOOL precise=FALSE;for(int i=0;i<rowCount;i++)if(preciseRow(&rows[i],current)||rowRank(&rows[i],current)>=940)precise=TRUE;
  if(precise){previewState=0;for(int i=0;i<rowCount;i++)if(rows[i].kind==K_TRANSLATE){copyw(rows[i].title,260,L"本地翻译");InvalidateRect(list,NULL,FALSE);break;}return 0;}
  EnterCriticalSection(&workCS);copyw(liveJob.query,QUERY_LIMIT+1,current);liveJob.generation=InterlockedCompareExchange(&uiGeneration,0,0);liveJob.preview=TRUE;LeaveCriticalSection(&workCS);SetEvent(liveEvent);
 }return 0;}break;
 case MSG_LIVE:{LivePacket *p=(LivePacket*)lp;if(p&&shown&&p->generation==InterlockedCompareExchange(&uiGeneration,0,0)){
 if(!p->preview&&translationMode&&liveDetail){translationPending=FALSE;SetWindowTextW(translationEdit,p->ok?p->text:L"谷歌暂不可用，请重试或使用本地翻译。");}
 else if(p->preview&&!translationMode&&!localOnly&&previewState==1){previewState=p->ok?2:0;if(p->ok)copyw(previewText,TRANSCAP,p->text);for(int i=0;i<rowCount;i++)if(rows[i].kind==K_TRANSLATE){copyw(rows[i].title,260,L"本地翻译");if(p->ok)previewLabel(rows[i].title,260);int cur=(int)SendMessage(list,LB_GETCURSEL,0,0),top=(int)SendMessage(list,LB_GETTOPINDEX,0,0);SendMessage(list,WM_SETREDRAW,FALSE,0);SendMessage(list,LB_DELETESTRING,i,0);int item=(int)SendMessage(list,LB_INSERTSTRING,i,(LPARAM)rows[i].title);if(item>=0)SendMessage(list,LB_SETITEMDATA,item,i);SendMessage(list,LB_SETCURSEL,cur,0);SendMessage(list,LB_SETTOPINDEX,top,0);SendMessage(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,NULL,FALSE);break;}}
 }freeLive(p);return 0;}
 case MSG_RESULTS:{Packet *p=(Packet*)lp;if(p){if(shown&&p->generation==InterlockedCompareExchange(&uiGeneration,0,0)){
 if(p->translation){if(translationMode&&!liveDetail){translationPending=FALSE;SetWindowTextW(translationEdit,p->translated);}freePacket(p);return 0;}
 if(translationMode){freePacket(p);return 0;}
 int chosen=(int)SendMessage(list,LB_GETCURSEL,0,0);Row oldChoice={0};if(selectionTouched&&chosen>=0&&chosen<rowCount)oldChoice=rows[chosen];
 immediateRows();if(localOnly)rowCount=0;

 for(int i=0;i<p->count&&rowCount<MAX_ROWS;i++){if(p->item[i].kind<0)continue;rows[rowCount++]=p->item[i];p->item[i].icon=NULL;}
 if(localOnly&&!rowCount)addRow(rows,&rowCount,K_INFO,L"未找到文件（请确认 Everything 正在运行）",L"",L"");if(!localOnly)sortRows();
 fillList(0);if(selectionTouched&&chosen>=0){for(int i=0;i<rowCount;i++)if(rows[i].kind==oldChoice.kind&&!wcscmp(rows[i].target,oldChoice.target)){SendMessage(list,LB_SETCURSEL,i,0);break;}}InvalidateRect(list,NULL,FALSE);
 }freePacket(p);}return 0;}
 case WM_HOTKEY:if(wp==HK_PASTE)activate(TRUE,NULL);else if(wp==HK_EMPTY)activate(FALSE,NULL);return 0;
 case MSG_OPEN:if(!shown)activate(FALSE,NULL);return 0;
 case WM_ACTIVATE:if(LOWORD(wp)==WA_INACTIVE&&shown&&!visualTest&&!inSizeMove&&!((translationMode||localOnly)&&pinned))hide();return 0;
 case WM_DPICHANGED:dpi=HIWORD(wp);if(edit&&list){RECT *suggested=(RECT*)lp;SetWindowPos(h,NULL,suggested->left,suggested->top,suggested->right-suggested->left,suggested->bottom-suggested->top,SWP_NOZORDER|SWP_NOACTIVATE);makeFonts();resizePanel();}return 0;
 case WM_SETTINGCHANGE:if(shown)getTheme();return 0;
 case MSG_TRAY:if(lp==WM_LBUTTONUP){if(!shown)activate(FALSE,NULL);return 0;}if(lp==WM_RBUTTONUP){
 POINT pt;GetCursorPos(&pt);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,2001,L"打开搜索");AppendMenuW(menu,MF_STRING,2003,L"欧路生词本授权");AppendMenuW(menu,MF_STRING,2002,L"退出 NativeSearch");SetForegroundWindow(h);TrackPopupMenu(menu,TPM_RIGHTBUTTON,pt.x,pt.y,0,h,NULL);DestroyMenu(menu);PostMessage(h,WM_NULL,0,0);return 0;}break;
 case WM_CLOSE:hide();return 0;
 case WM_DESTROY:UnregisterHotKey(h,HK_PASTE);UnregisterHotKey(h,HK_EMPTY);Shell_NotifyIconW(NIM_DELETE,&nid);SetEvent(stopEvent);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,wp,lp);
}
static int liveSelftest(const wchar_t *report){FILE *f=_wfopen(report,L"wt, ccs=UTF-8");if(!f)return 2;stopEvent=CreateEventW(NULL,TRUE,FALSE,NULL);wchar_t result[TRANSCAP];
 BOOL guard=liveEligible(L"The molybdenum alloy exhibits high-temperature strength.")&&liveEligible(L"钼合金具有良好的高温强度。")&&!liveEligible(L"Microsoft Edge")&&!liveEligible(L"https://example.com/a")&&!liveEligible(L"password is this secret text")&&!liveEligible(L"C:\\Users\\private file name")&&!liveEligible(L"api_key = abcdefghijklmn");
 BOOL parse=parseGoogle(L"[[[\"第一句\\u3002\",\"one\",null,null,1],[\"第二句\\n\",\"two\"]],null,\"en\"]",result,TRANSCAP)&&!wcscmp(result,L"第一句。第二句\n")&&!parseGoogle(L"[[[\"bad\\u00\"]]]",result,TRANSCAP);
 fwprintf(f,L"GUARD=%d\nPARSER=%d\n",guard,parse);BOOL all=guard&&parse;const wchar_t *test[]={L"The molybdenum alloy exhibits high-temperature strength.",L"钼合金具有良好的高温强度。",L"Dispersed oxide particles impeded grain boundary migration during annealing. The recrystallized grains were equiaxed."};
 for(int i=0;i<3;i++){ULONGLONG t=GetTickCount64();BOOL ok=googleTranslate(test[i],result,0);BOOL semantic=ok&&(i==1?contains(result,L"molybdenum"):i==0?contains(result,L"钼"):contains(result,L"晶界"));fwprintf(f,L"GOOGLE_%d=%d %llu ms %ls\n",i,semantic,(unsigned long long)(GetTickCount64()-t),result);all&=semantic;}
 SecureZeroMemory(result,sizeof(result));CloseHandle(stopEvent);fclose(f);return all?0:1;}
static int selftest(const wchar_t *report){
 FILE *f=_wfopen(report,L"wt, ccs=UTF-8");if(!f)return 2;
 moduleDir();CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 wchar_t dest[PATH_LIMIT];int urls=isLink(L"https://example.com/a?q=1",dest,PATH_LIMIT)&&!isLink(L"普通话",dest,PATH_LIMIT);
 wchar_t *enc=encodeUrl(L"中文 A+B&");int encoded=enc&&wcscmp(enc,L"%E4%B8%AD%E6%96%87%20A%2BB%26")==0;free(enc);
 refreshApps();int icons=0;for(int i=0;i<appCount&&i<15;i++){HICON ic=appResultIcon(apps[i].target);if(ic){icons++;DestroyIcon(ic);}}Row *r=calloc(MAX_ROWS,sizeof(Row));int n=0;ULONGLONG before=GetTickCount64();DWORD matches=queryFiles(L"explorer.exe",r,&n);ULONGLONG dt=GetTickCount64()-before;free(r);
 fwprintf(f,L"URL=%d\nENCODING=%d\nAPPS=%d\nSETTINGS=%u\nAPP_ICONS=%d\nEVERYTHING_MATCHES=%u\nEVERYTHING_MS=%llu\n",urls,encoded,appCount,(unsigned)(sizeof(settings)/sizeof(settings[0])),icons,(unsigned)matches,(unsigned long long)dt);
  int aliasOK=aliasExact(L"wx weixin wechat",L"wx")&&aliasExact(L"wx weixin wechat",L"wechat")&&!aliasExact(L"wx weixin wechat",L"we");fwprintf(f,L"EXACT_ALIAS=%d\n",aliasOK);int onlineOK=validWord(L"recrystallization")&&validWord(L"high-temperature")&&!validWord(L"two words")&&!validWord(L"https://example.com");
 copyw(current,QUERY_LIMIT+1,L"hello");immediateRows();BOOL hasOffline=FALSE,hasOnline=FALSE;for(int i=0;i<rowCount;i++){hasOffline|=rows[i].kind==K_TRANSLATE;hasOnline|=rows[i].kind==K_GOOGLE_LIVE;}
 onlineOK=onlineOK&&hasOffline&&hasOnline;copyw(current,QUERY_LIMIT+1,L"");immediateRows();onlineOK=onlineOK&&rowCount==2;for(int i=0;i<rowCount;i++)onlineOK&=rows[i].kind!=K_TRANSLATE;fwprintf(f,L"ONLINE_TRANSLATION=%d\n",onlineOK);
 stopEvent=CreateEventW(NULL,TRUE,FALSE,NULL);wchar_t result[TRANSCAP];int transOK=onlineOK&&aliasOK;
 const wchar_t *test[]={L"recrystallization",L"The molybdenum alloy exhibits high-temperature strength.",L"钼合金具有良好的高温强度。"};
 for(int i=0;i<3;i++){ULONGLONG tick=GetTickCount64();translateOffline(test[i],0,result);BOOL ok=i==2?contains(result,L"molybdenum"):contains(result,i==0?L"结晶":L"钼");transOK&=ok;fwprintf(f,L"TRANSLATE_%d=%d %llu ms %ls\n",i,ok,(unsigned long long)(GetTickCount64()-tick),result);}
 LONG oldLaunch=modelLaunches,oldHit=dictHits,oldCache=cacheHits;ULONGLONG fast=GetTickCount64();translateOffline(L"Recrystallization",0,result);BOOL fastWord=contains(result,L"结晶")&&modelLaunches==oldLaunch&&dictHits>oldHit;ULONGLONG fastMs=GetTickCount64()-fast;
 fast=GetTickCount64();translateOffline(L"Recrystallization",0,result);BOOL cached=contains(result,L"结晶")&&cacheHits>oldCache&&modelLaunches==oldLaunch;ULONGLONG cacheMs=GetTickCount64()-fast;
 fwprintf(f,L"NATIVE_WORD=%d %llu ms\nCACHE_HIT=%d %llu ms\n",fastWord,(unsigned long long)fastMs,cached,(unsigned long long)cacheMs);
 BOOL nativeZh=nativeDictionary(L"再结晶",result,TRANSCAP)==1&&contains(result,L"recrystall");fwprintf(f,L"NATIVE_ZH=%d\n",nativeZh);transOK&=fastWord&&cached&&nativeZh;
 ULONGLONG cancelStart=GetTickCount64();translateOffline(L"cancel this test",1,result);BOOL cancelOK=contains(result,L"取消")||contains(result,L"超时");fwprintf(f,L"CANCEL=%d %llu ms\n",cancelOK,(unsigned long long)(GetTickCount64()-cancelStart));transOK&=cancelOK;clearIconCache();CloseHandle(stopEvent);fclose(f);if(esDll)FreeLibrary(esDll);CoUninitialize();return urls&&encoded&&appCount>0&&matches>0&&icons>0&&transOK?0:1;
}

static BOOL waitPanelResult(DWORD ms,const wchar_t *needle){
 ULONGLONG until=GetTickCount64()+ms;MSG m;while(GetTickCount64()<until){while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){if(m.message!=WM_QUIT){TranslateMessage(&m);DispatchMessageW(&m);}}
 wchar_t t[TRANSCAP];GetWindowTextW(translationEdit,t,TRANSCAP);if(!translationPending&&contains(t,needle))return TRUE;Sleep(20);}return FALSE;
}
static BOOL isPanelCentered(void){RECT r;GetWindowRect(win,&r);MONITORINFO mi={sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi);
 return abs(r.left+r.right-mi.rcWork.left-mi.rcWork.right)<=2&&abs(r.top+r.bottom-mi.rcWork.top-mi.rcWork.bottom)<=2;}
static int panelSelftest(const wchar_t *report){
 FILE *f=_wfopen(report,L"wt, ccs=UTF-8");if(!f)return 2;
 InitCommonControls();CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);InitializeCriticalSection(&workCS);
 workEvent=CreateEventW(NULL,FALSE,FALSE,NULL);stopEvent=CreateEventW(NULL,TRUE,FALSE,NULL);liveEvent=CreateEventW(NULL,FALSE,FALSE,NULL);visualTest=TRUE;
 WNDCLASSW wc={0};wc.hInstance=inst;wc.lpfnWndProc=wndproc;wc.lpszClassName=L"NativeSearch.Tests.v019";RegisterClassW(&wc);
 win=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,L"NativeSearch test",WS_POPUP|WS_THICKFRAME|WS_CLIPCHILDREN,100,100,610,430,NULL,NULL,inst,NULL);
 if(!win){fclose(f);return 3;}workerThread=CreateThread(NULL,0,worker,NULL,0,NULL);liveThread=CreateThread(NULL,0,liveWorker,NULL,0,NULL);
 shown=TRUE;SetWindowTextW(edit,L"The molybdenum alloy exhibits high-temperature strength.");scheduleQuery();
 BOOL idle=googleRequests==0&&rows[0].kind==K_GOOGLE_LIVE&&!translationMode;
 RECT wr;GetWindowRect(win,&wr);BOOL compact=wr.bottom-wr.top<=px(DEFAULT_MAIN_HEIGHT),mainCenter=isPanelCentered();
 BOOL hits=hitPanel(px(2),px(35),px(610),px(346))==HTLEFT&&hitPanel(px(25),px(32),px(610),px(346))==HTCAPTION&&hitPanel(px(300),px(33),px(610),px(346))==HTCLIENT&&hitPanel(px(607),px(343),px(610),px(346))==HTBOTTOMRIGHT;
 ULONGLONG until=GetTickCount64()+12000;MSG m;while(previewState!=2&&GetTickCount64()<until){while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}Sleep(20);}
 BOOL autoLocal=previewState==2&&contains(previewText,L"钼")&&googleRequests==0;
 openTranslation(TRUE,current);GetWindowRect(win,&wr);BOOL transCompact=wr.bottom-wr.top==px(DEFAULT_TRANS_HEIGHT),transCenter=isPanelCentered();
 SendMessageW(win,WM_ENTERSIZEMOVE,0,0);RECT sizing=wr;sizing.right=sizing.left+px(520);sizing.bottom=sizing.top+px(320);
 SendMessageW(win,WM_SIZING,WMSZ_BOTTOMRIGHT,(LPARAM)&sizing);SetWindowPos(win,NULL,0,0,px(520),px(320),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);SendMessageW(win,WM_EXITSIZEMOVE,0,0);
 GetWindowRect(win,&wr);RECT srcBounds,outBounds;GetWindowRect(sourceEdit,&srcBounds);GetWindowRect(translationEdit,&outBounds);
 BOOL transResize=panelWidths[2]==520&&panelHeights[2]==320&&wr.right-wr.left==px(520)&&wr.bottom-wr.top==px(320)&&outBounds.bottom<=wr.bottom&&srcBounds.bottom<outBounds.top;
 BOOL first=translationMode&&pinned&&waitPanelResult(12000,L"钼");wchar_t debug[TRANSCAP];GetWindowTextW(translationEdit,debug,TRANSCAP);fwprintf(f,L"GOOGLE_FIRST_TEXT=%ls\n",debug);
 setSource(L"钼合金具有良好的高温强度。");submitTranslation();BOOL second=waitPanelResult(10000,L"molybdenum")&&translationMode;unsigned gr=googleRequests;LONG ch=cacheHits;submitTranslation();GetWindowTextW(translationEdit,debug,TRANSCAP);BOOL googleCache=googleRequests==gr&&cacheHits>ch&&contains(debug,L"molybdenum");
 SendMessageW(win,WM_COMMAND,1011,0);BOOL unpin=!pinned&&translationMode;SendMessageW(win,WM_COMMAND,1011,0);BOOL repin=pinned;
 SendMessageW(sourceEdit,WM_KEYDOWN,VK_ESCAPE,0);BOOL esc1=shown&&!translationMode&&!pinned&&contains(current,L"molybdenum");
 openTranslation(FALSE,L"recrystallization");BOOL off=waitPanelResult(15000,L"结晶")&&translationMode&&pinned;
 SetWindowTextW(sourceEdit,L"The molybdenum alloy exhibits high-temperature strength.");SendMessageW(win,WM_COMMAND,MAKEWPARAM(1004,EN_CHANGE),(LPARAM)sourceEdit);BOOL off2=waitPanelResult(15000,L"钼")&&translationMode;GetWindowTextW(translationEdit,debug,TRANSCAP);fwprintf(f,L"LOCAL_REPEAT_TEXT=%ls\n",debug);
 SendMessageW(translationEdit,WM_KEYDOWN,VK_ESCAPE,0);BOOL esc2=shown&&!translationMode;
 wchar_t original[QUERY_LIMIT+1];copyw(original,QUERY_LIMIT+1,current);centerDefault=TRUE;openLocalSearch();BOOL filePin=localOnly&&pinned&&shown;GetWindowRect(win,&wr);BOOL fileCompact=wr.bottom-wr.top==px(DEFAULT_FILE_HEIGHT),fileCenter=isPanelCentered();
 SendMessageW(win,WM_ENTERSIZEMOVE,0,0);sizing=wr;sizing.bottom=sizing.top+px(280);SendMessageW(win,WM_SIZING,WMSZ_BOTTOM,(LPARAM)&sizing);SetWindowPos(win,NULL,0,0,px(610),px(280),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);SendMessageW(win,WM_EXITSIZEMOVE,0,0);
 RECT fileBounds;GetWindowRect(win,&wr);GetWindowRect(list,&fileBounds);BOOL fileResize=panelHeights[1]==280&&wr.bottom-wr.top==px(280)&&fileBounds.bottom<=wr.bottom;
 SetWindowTextW(edit,L"explorer.exe");scheduleQuery();ULONGLONG deadline=GetTickCount64()+8000;BOOL fileFirst=FALSE;
 while(GetTickCount64()<deadline&&!fileFirst){while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}for(int i=0;i<rowCount;i++)if(rows[i].kind==K_FILE&&contains(rows[i].title,L"explorer.exe"))fileFirst=TRUE;Sleep(20);}
 SetWindowTextW(edit,L"notepad.exe");scheduleQuery();deadline=GetTickCount64()+8000;BOOL fileRepeat=FALSE;
 while(GetTickCount64()<deadline&&!fileRepeat){while(PeekMessageW(&m,NULL,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}for(int i=0;i<rowCount;i++)if(rows[i].kind==K_FILE&&contains(rows[i].title,L"notepad.exe"))fileRepeat=TRUE;Sleep(20);}
 SendMessageW(edit,WM_KEYDOWN,VK_ESCAPE,0);BOOL fileBack=!localOnly&&!pinned&&shown&&!wcscmp(current,original);
 SendMessageW(edit,WM_KEYDOWN,VK_ESCAPE,0);BOOL esc3=shown&&!localOnly&&!translationMode&&!*current&&GetWindowTextLengthW(edit)==0&&rowCount==2;
 SetWindowTextW(edit,L"hello");GetWindowRect(win,&wr);SendMessageW(win,WM_ENTERSIZEMOVE,0,0);sizing=wr;sizing.right=sizing.left+px(490);sizing.bottom=sizing.top+px(214);SendMessageW(win,WM_SIZING,WMSZ_BOTTOMRIGHT,(LPARAM)&sizing);SetWindowPos(win,NULL,0,0,px(490),px(214),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);SendMessageW(win,WM_EXITSIZEMOVE,0,0);
 GetWindowRect(win,&wr);BOOL mainResize=panelWidths[0]==490&&panelHeights[0]==214&&wr.right-wr.left==px(490)&&wr.bottom-wr.top<=px(214);SendMessageW(edit,WM_KEYDOWN,VK_ESCAPE,0);
 /* After an explicit drag, input refresh must not re-center the window. */
 RECT moved;GetWindowRect(win,&moved);SendMessageW(win,WM_ENTERSIZEMOVE,0,0);SetWindowPos(win,NULL,moved.left+px(24),moved.top+px(22),0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);SendMessageW(win,WM_EXITSIZEMOVE,0,0);GetWindowRect(win,&moved);
 resizePanel();RECT afterMove;GetWindowRect(win,&afterMove);BOOL dragKept=!centerDefault&&afterMove.left==moved.left&&afterMove.top==moved.top;
 fwprintf(f,L"MAIN_CENTER=%d\nTRANS_CENTER=%d\nFILE_CENTER=%d\nDRAG_PRESERVED=%d\n",mainCenter,transCenter,fileCenter,dragKept);
 fwprintf(f,L"MAIN_COMPACT=%d\nTRANS_COMPACT=%d\nFILE_COMPACT=%d\nHIT_TEST=%d\nMAIN_RESIZE=%d\nTRANS_RESIZE=%d\nFILE_RESIZE=%d\n",compact,transCompact,fileCompact,hits,mainResize,transResize,fileResize);
 BOOL noBlankLocal=TRUE;for(int i=0;i<rowCount;i++)noBlankLocal&=rows[i].kind!=K_TRANSLATE;
 SendMessageW(edit,WM_KEYDOWN,VK_ESCAPE,1L<<30);BOOL heldEsc=shown&&!*current;
 SendMessageW(edit,WM_KEYDOWN,VK_ESCAPE,0);BOOL emptyEsc=!shown&&!*current;shown=TRUE;
 SetWindowTextW(edit,L"hello");SendMessageW(list,WM_KEYDOWN,VK_ESCAPE,0);BOOL listEsc=shown&&GetWindowTextLengthW(edit)==0&&rowCount==2;
 SendMessageW(list,WM_KEYDOWN,VK_ESCAPE,0);BOOL listHide=!shown;shown=TRUE;
 SetWindowTextW(edit,L"hello");visualTest=FALSE;SendMessageW(win,WM_ACTIVATE,WA_INACTIVE,0);BOOL outsideHide=!shown;visualTest=TRUE;
 fwprintf(f,L"ESC_CLEAR=%d\nEMPTY_ESC_HIDES=%d\nHELD_ESC_STAYS=%d\nLIST_ESC_CLEAR=%d\nLIST_ESC_HIDES=%d\nOUTSIDE_HIDE=%d\nNO_BLANK_LOCAL=%d\n",esc3,emptyEsc,heldEsc,listEsc,listHide,outsideHide,noBlankLocal);
 Row rg={0},rb={0};rg.kind=K_GOOGLE;rb.kind=K_BING;int beforeRank=rowRank(&rb,L"search");for(int i=0;i<8;i++)recordAction(K_BING);BOOL learn=rowRank(&rb,L"search")>beforeRank&&rowRank(&rb,L"search")>rowRank(&rg,L"search");
 fwprintf(f,L"FILE_PIN=%d\nFILE_FIRST=%d\nFILE_REPEAT=%d\nFILE_BACK=%d\nGOOGLE_CACHE=%d\nADAPTIVE_ORDER=%d\n",filePin,fileFirst,fileRepeat,fileBack,googleCache,learn);
 fwprintf(f,L"AUTO_LOCAL=%d\nNO_AUTO_GOOGLE=%d\nGOOGLE_FIRST=%d\nGOOGLE_REPEAT=%d\nUNPIN=%d\nREPIN=%d\nESC_BACK=%d\nLOCAL_FIRST=%d\nLOCAL_REPEAT=%d\nESC_BACK_LOCAL=%d\nESC_CLEAR_AFTER_FILE=%d\n",autoLocal,idle,first,second,unpin,repin,esc1,off,off2,esc2,esc3);
 SetEvent(stopEvent);WaitForSingleObject(workerThread,3000);WaitForSingleObject(liveThread,4000);DestroyWindow(win);fclose(f);
 return autoLocal&&idle&&first&&second&&unpin&&repin&&esc1&&off&&off2&&esc2&&esc3&&emptyEsc&&heldEsc&&listEsc&&listHide&&outsideHide&&noBlankLocal&&filePin&&fileFirst&&fileRepeat&&fileBack&&googleCache&&learn&&compact&&transCompact&&fileCompact&&hits&&mainResize&&transResize&&fileResize&&mainCenter&&transCenter&&fileCenter&&dragKept?0:1;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,LPWSTR raw,int show){
 (void)prev;(void)show;(void)raw;inst=h;moduleDir();
 int argc;LPWSTR *argv=CommandLineToArgvW(GetCommandLineW(),&argc);const wchar_t *demo=NULL;
 for(int i=1;i<argc;i++){if(wcscmp(argv[i],L"--panel-test")==0&&i+1<argc){int code=panelSelftest(argv[i+1]);LocalFree(argv);return code;}if(wcscmp(argv[i],L"--live-test")==0&&i+1<argc){int code=liveSelftest(argv[i+1]);LocalFree(argv);return code;}if(wcscmp(argv[i],L"--self-test")==0&&i+1<argc){int code=selftest(argv[i+1]);LocalFree(argv);return code;}if(wcscmp(argv[i],L"--visual-test")==0)visualTest=TRUE;if(wcscmp(argv[i],L"--primary")==0)usePrimary=1;if(wcscmp(argv[i],L"--demo")==0&&i+1<argc)demo=argv[++i];}
 HANDLE singleton=CreateMutexW(NULL,FALSE,L"Local\\JieHNativeSearch.1");if(GetLastError()==ERROR_ALREADY_EXISTS){HWND existing=FindWindowW(APPCLASS,NULL);if(existing)PostMessageW(existing,MSG_OPEN,0,0);LocalFree(argv);CloseHandle(singleton);return 0;}
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 INITCOMMONCONTROLSEX ic={sizeof(ic),ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);
 CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
 InitializeCriticalSection(&workCS);workEvent=CreateEventW(NULL,FALSE,FALSE,NULL);stopEvent=CreateEventW(NULL,TRUE,FALSE,NULL);liveEvent=CreateEventW(NULL,FALSE,FALSE,NULL);loadUsage();loadPanelSizes();
 appIcon=LoadIconW(NULL,IDI_APPLICATION);
 WNDCLASSEXW wc={sizeof(wc)};wc.lpfnWndProc=wndproc;wc.hInstance=h;wc.hCursor=LoadCursorW(NULL,IDC_ARROW);wc.hIcon=appIcon;wc.lpszClassName=APPCLASS;
 if(!RegisterClassExW(&wc))return 2;
 win=CreateWindowExW((visualTest?WS_EX_APPWINDOW:WS_EX_TOOLWINDOW)|WS_EX_TOPMOST,APPCLASS,L"NativeSearch",WS_POPUP|WS_THICKFRAME|WS_CLIPCHILDREN,100,100,640,110,NULL,NULL,h,NULL);
 if(!win)return 3;
 UINT mods=usePrimary?MOD_ALT:(MOD_ALT|MOD_CONTROL);
 registeredPaste=RegisterHotKey(win,HK_PASTE,mods|MOD_NOREPEAT,VK_SPACE);
 registeredEmpty=RegisterHotKey(win,HK_EMPTY,mods|MOD_SHIFT|MOD_NOREPEAT,VK_SPACE);
 if(!registeredPaste||!registeredEmpty){
  if(registeredPaste)UnregisterHotKey(win,HK_PASTE);if(registeredEmpty)UnregisterHotKey(win,HK_EMPTY);
  MessageBoxW(NULL,L"搜索快捷键被其他程序占用。请退出冲突的程序后重新启动。",L"NativeSearch",MB_OK|MB_ICONWARNING);DestroyWindow(win);LocalFree(argv);CloseHandle(singleton);return 4;
 }
 ZeroMemory(&nid,sizeof(nid));nid.cbSize=sizeof(nid);nid.hWnd=win;nid.uID=1;nid.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;nid.uCallbackMessage=MSG_TRAY;nid.hIcon=appIcon;
 copyw(nid.szTip,128,usePrimary?L"NativeSearch · Alt+Space":L"NativeSearch 预览 · Ctrl+Alt+Space");Shell_NotifyIconW(NIM_ADD,&nid);
 workerThread=CreateThread(NULL,0,worker,NULL,0,NULL);liveThread=CreateThread(NULL,0,liveWorker,NULL,0,NULL);
 if(demo)activate(FALSE,demo);
 LocalFree(argv);
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 SetEvent(stopEvent);if(workerThread){DWORD wait=WaitForSingleObject(workerThread,2500);CloseHandle(workerThread);if(wait!=WAIT_OBJECT_0){return 0;}}
 if(liveThread){DWORD wait=WaitForSingleObject(liveThread,4500);CloseHandle(liveThread);if(wait!=WAIT_OBJECT_0)return 0;}CloseHandle(liveEvent);CloseHandle(workEvent);CloseHandle(stopEvent);DeleteCriticalSection(&workCS);CloseHandle(singleton);CoUninitialize();return 0;
}
