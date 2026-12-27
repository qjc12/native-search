/* WordTools: small on-demand Windows SAPI/Eudic bridge. No service or background task.
 * Explicit word-only requests. One DPAPI credential for both apps. MIT.
 */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <shellapi.h>
#include <initguid.h>
#include <sapi.h>
#include <string>
#include <vector>
#include <cwctype>
#include <cstdio>
#include <algorithm>
static HINSTANCE inst;
static constexpr wchar_t service[]=L"api.frdic.com";
static constexpr wchar_t authPage[]=L"https://my.eudic.net/OpenAPI/Authorization";
static std::wstring trim(std::wstring s){while(!s.empty()&&iswspace(s.front()))s.erase(s.begin());while(!s.empty()&&iswspace(s.back()))s.pop_back();return s;}
static bool letter(wchar_t c){return (c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z');}
static bool wordValid(const std::wstring&w){if(w.empty()||w.size()>80||!letter(w.front())||!letter(w.back()))return false;for(size_t i=0;i<w.size();i++)if(!letter(w[i])&& !((w[i]==L'-'||w[i]==L'\'')&&i>0&&i+1<w.size()&&letter(w[i-1])&&letter(w[i+1])))return false;return true;}
static bool tokenValid(const std::wstring&s){if(s.size()<12||s.size()>4096||s.compare(0,4,L"NIS ")!=0)return false;for(size_t i=4;i<s.size();i++)if(s[i]<33||s[i]>126)return false;return true;}
static void zap(std::wstring&s){if(!s.empty())SecureZeroMemory(s.data(),s.size()*sizeof(wchar_t));s.clear();}
static std::wstring tokenPath(bool create=false){
 wchar_t base[32768];DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,32768);if(!n||n>=32768)return {};
 std::wstring dir=std::wstring(base)+L"\\JieH";if(create)CreateDirectoryW(dir.c_str(),nullptr);dir+=L"\\WordTools";if(create)CreateDirectoryW(dir.c_str(),nullptr);return dir+L"\\authorization.bin";
}
static std::wstring loadToken(){
 std::wstring path=tokenPath();HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(f==INVALID_HANDLE_VALUE)return {};
 DWORD size=GetFileSize(f,nullptr);if(!size||size>32768){CloseHandle(f);return {};}std::vector<BYTE> data(size);DWORD got=0;BOOL ok=ReadFile(f,data.data(),size,&got,nullptr);CloseHandle(f);if(!ok||got!=size)return {};
 DATA_BLOB in{size,data.data()},out{};std::wstring token;
 if(CryptUnprotectData(&in,nullptr,nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out)){
  if(out.cbData%sizeof(wchar_t)==0&&out.cbData<=8192){token.assign((wchar_t*)out.pbData,out.cbData/sizeof(wchar_t));}
  if(out.pbData){SecureZeroMemory(out.pbData,out.cbData);LocalFree(out.pbData);}
 }
 if(!tokenValid(token))zap(token);return token;
}
static bool saveToken(const std::wstring&s){
 if(!tokenValid(s))return false;auto path=tokenPath(true);if(path.empty())return false;
 DATA_BLOB in{DWORD(s.size()*sizeof(wchar_t)),(BYTE*)s.data()},out{};
 if(!CryptProtectData(&in,L"WordTools Eudic authorization",nullptr,nullptr,nullptr,CRYPTPROTECT_UI_FORBIDDEN,&out))return false;
 auto temp=path+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 DWORD wrote=0;bool ok=f!=INVALID_HANDLE_VALUE&&WriteFile(f,out.pbData,out.cbData,&wrote,nullptr)&&wrote==out.cbData;if(f!=INVALID_HANDLE_VALUE){FlushFileBuffers(f);CloseHandle(f);}LocalFree(out.pbData);
 if(ok)ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;if(!ok)DeleteFileW(temp.c_str());return ok;
}
static DWORD request(const std::wstring&token,bool save,const std::wstring&word){
 if(!tokenValid(token)||(save&&!wordValid(word)))return 0;
 HINTERNET session=WinHttpOpen(L"WordTools/1.0",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);if(!session)return 0;
 WinHttpSetTimeouts(session,4000,4000,4000,6000);
 HINTERNET conn=WinHttpConnect(session,service,INTERNET_DEFAULT_HTTPS_PORT,0);
 HINTERNET req=conn?WinHttpOpenRequest(conn,save?L"POST":L"GET",save?L"/api/open/v1/studylist/words":L"/api/open/v1/studylist/category?language=en",nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE):nullptr;
 DWORD status=0;
 if(req){
  DWORD never=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;bool secure=WinHttpSetOption(req,WINHTTP_OPTION_REDIRECT_POLICY,&never,sizeof(never))!=0;
  std::wstring headers=L"Authorization: "+token+L"\r\nContent-Type: application/json\r\n";
  // Official compatibility words array preserves existing ratings rather than resetting them.
  std::string body;if(save){body="{\"language\":\"en\",\"category_id\":\"0\",\"words\":[\"";for(wchar_t c:word)body.push_back((char)c);body+="\"]}";}
  if(secure&&WinHttpSendRequest(req,headers.c_str(),(DWORD)headers.size(),body.empty()?WINHTTP_NO_REQUEST_DATA:body.data(),(DWORD)body.size(),(DWORD)body.size(),0)&&WinHttpReceiveResponse(req,nullptr)){
   DWORD size=sizeof(status);if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&size,WINHTTP_NO_HEADER_INDEX))status=0;
  }
  zap(headers);WinHttpCloseHandle(req);
 }
 if(conn)WinHttpCloseHandle(conn);WinHttpCloseHandle(session);return status;
}
static const wchar_t* errorText(DWORD code){switch(code){case 401:case 403:return L"欧路授权无效或已过期，请重新配置。";case 429:return L"请求过于频繁，请稍后再试。";case 400:return L"欧路拒绝了该请求（400），未确认收藏。";case 500:return L"欧路服务返回错误，未确认收藏，请稍后在生词本核实。";default:return L"无法确认请求成功。请检查网络或欧路服务。";}}
static std::wstring toastText;
static LRESULT CALLBACK toastProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_TIMER||m==WM_LBUTTONUP){DestroyWindow(h);return 0;}if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
 if(m==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);HBRUSH br=CreateSolidBrush(RGB(32,43,58));FillRect(dc,&r,br);DeleteObject(br);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(245,249,255));HFONT f=CreateFontW(-16,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");HGDIOBJ old=SelectObject(dc,f);InflateRect(&r,-12,-4);DrawTextW(dc,toastText.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);SelectObject(dc,old);DeleteObject(f);EndPaint(h,&ps);return 0;}return DefWindowProcW(h,m,w,l);
}
static void toast(const std::wstring&s){
 toastText=s;WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=toastProc;wc.lpszClassName=L"JieH.WordTools.Toast";RegisterClassW(&wc);
 POINT cursor{};GetCursorPos(&cursor);MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(MonitorFromPoint(cursor,MONITOR_DEFAULTTONEAREST),&mi);
 HWND h=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,mi.rcWork.right-330,mi.rcWork.bottom-75,310,54,nullptr,nullptr,inst,nullptr);
 if(!h)return;SetTimer(h,1,1900,nullptr);ShowWindow(h,SW_SHOWNOACTIVATE);MSG m;while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}zap(toastText);
}
static HWND tokenEdit,statusLabel;static bool configured=false;
static LRESULT CALLBACK setupProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CREATE){
  HFONT font=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
  auto control=[&](const wchar_t*cls,const wchar_t*text,DWORD style,int x,int y,int width,int height,int id){HWND c=CreateWindowW(cls,text,WS_CHILD|WS_VISIBLE|style,x,y,width,height,h,(HMENU)(INT_PTR)id,inst,nullptr);SendMessageW(c,WM_SETFONT,(WPARAM)font,TRUE);return c;};
  control(L"STATIC",L"在欧路授权页面登录，复制完整授权值（NIS 开头）。",0,20,19,450,30,0);
  control(L"BUTTON",L"打开欧路授权页面",BS_PUSHBUTTON,20,60,170,32,100);
  control(L"STATIC",L"授权信息（仅保存在本机，两个软件共用）：",0,20,105,450,22,0);
  tokenEdit=control(L"EDIT",L"",WS_BORDER|ES_PASSWORD|ES_AUTOHSCROLL|WS_TABSTOP,20,132,450,31,101);SendMessageW(tokenEdit,EM_SETLIMITTEXT,4096,0);
  statusLabel=control(L"STATIC",L"点击保存将只验证英语生词本授权，不添加单词。",0,20,176,450,40,102);
  control(L"BUTTON",L"保存并验证",BS_DEFPUSHBUTTON|WS_TABSTOP,250,229,112,34,103);control(L"BUTTON",L"取消",BS_PUSHBUTTON|WS_TABSTOP,372,229,98,34,104);
  SetFocus(tokenEdit);return 0;
 }
 if(m==WM_COMMAND){switch(LOWORD(w)){case 100:ShellExecuteW(h,L"open",authPage,nullptr,nullptr,SW_SHOWNORMAL);return 0;
 case 103:{wchar_t buf[4097]{};GetWindowTextW(tokenEdit,buf,4097);std::wstring t=trim(buf);SecureZeroMemory(buf,sizeof(buf));
  if(!tokenValid(t)){SetWindowTextW(statusLabel,L"请粘贴完整的 NIS 授权信息，不要发送到聊天中。");zap(t);return 0;}
  SetWindowTextW(statusLabel,L"正在验证…");UpdateWindow(statusLabel);DWORD status=request(t,false,L"");if(status==200&&saveToken(t)){configured=true;zap(t);SetWindowTextW(tokenEdit,L"");SendMessageW(tokenEdit,EM_EMPTYUNDOBUFFER,0,0);DestroyWindow(h);return 0;}
  SetWindowTextW(statusLabel,status==200?L"授权有效，但本机加密保存失败。":errorText(status));zap(t);return 0;}
 case 104:DestroyWindow(h);return 0;}}
 if(m==WM_DESTROY){if(IsWindow(tokenEdit)){SetWindowTextW(tokenEdit,L"");SendMessageW(tokenEdit,EM_EMPTYUNDOBUFFER,0,0);}PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,m,w,l);
}
static bool configure(){
 configured=false;WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=setupProc;wc.lpszClassName=L"JieH.WordTools.Setup";wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
 HWND h=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,wc.lpszClassName,L"欧路生词本授权",WS_CAPTION|WS_SYSMENU|WS_POPUP,CW_USEDEFAULT,CW_USEDEFAULT,510,320,nullptr,nullptr,inst,nullptr);
 if(!h)return false;ShowWindow(h,SW_SHOWNORMAL);SetForegroundWindow(h);MSG m;while(GetMessageW(&m,nullptr,0,0)>0){if(!IsDialogMessageW(h,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}return configured;
}
static bool speak(const std::wstring&word,bool voiceOnly=false){
 if(!wordValid(word))return false;HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(init))return false;ISpVoice*voice=nullptr;ISpObjectTokenCategory*cat=nullptr;IEnumSpObjectTokens*list=nullptr;ISpObjectToken*token=nullptr;bool ok=false;
 if(SUCCEEDED(CoCreateInstance(CLSID_SpVoice,nullptr,CLSCTX_INPROC_SERVER,IID_ISpVoice,(void**)&voice))&&SUCCEEDED(CoCreateInstance(CLSID_SpObjectTokenCategory,nullptr,CLSCTX_INPROC_SERVER,IID_ISpObjectTokenCategory,(void**)&cat))&&SUCCEEDED(cat->SetId(SPCAT_VOICES,FALSE))){
  for(const wchar_t*lang:{L"Language=409",L"Language=809"})if(SUCCEEDED(cat->EnumTokens(lang,nullptr,&list))){ULONG fetched=0;if(list->Next(1,&token,&fetched)==S_OK&&fetched==1&&SUCCEEDED(voice->SetVoice(token))){ok=voiceOnly||SUCCEEDED(voice->Speak(word.c_str(),SPF_IS_NOT_XML,nullptr));}if(token){token->Release();token=nullptr;}list->Release();list=nullptr;if(ok)break;}
 }
 if(cat)cat->Release();if(voice)voice->Release();CoUninitialize();return ok;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int){
 inst=h;int n=0;LPWSTR*args=CommandLineToArgvW(GetCommandLineW(),&n);if(!args)return 2;std::wstring action=n>1?args[1]:L"",word=n>2?trim(args[2]):L"";LocalFree(args);
 if(action==L"--self-test"){return wordValid(L"recrystallization")&&wordValid(L"high-temperature")&&!wordValid(L"two words")&&!wordValid(L"https://example.com")&&!tokenValid(L"NIS abc\r\n")&&tokenValid(L"NIS 123456789")&&speak(L"hello",true)?0:1;}
 if(action==L"--configure"){if(configure()){toast(L"欧路授权已连接");return 0;}return 1;}
 if(!wordValid(word)){MessageBoxW(nullptr,L"请选择一个英文单词（支持连字符和撇号），不发送句子。",L"查词",MB_OK|MB_ICONINFORMATION);return 2;}
 if(action==L"--speak"){if(speak(word))return 0;MessageBoxW(nullptr,L"未找到可用英文语音，请在 Windows 语言设置中安装英语语音。",L"单词发音",MB_OK|MB_ICONINFORMATION);return 3;}
 if(action!=L"--favorite"&&action!=L"--favorite-confirm")return 2;
 if(action==L"--favorite-confirm"){std::wstring msg=L"将单词「"+word+L"」添加到欧路默认英语生词本？仅发送该词。";if(MessageBoxW(nullptr,msg.c_str(),L"收藏到欧路",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2|MB_TOPMOST)!=IDYES)return 1;}
 auto t=loadToken();if(t.empty()){if(!configure())return 1;t=loadToken();}if(t.empty())return 1;
 DWORD status=request(t,true,word);zap(t);if(status==201){toast(L"已收藏到欧路 · "+word);return 0;}
 MessageBoxW(nullptr,errorText(status),L"收藏到欧路",MB_OK|MB_ICONINFORMATION);return 4;
}
