/* Google live translation: native WinHTTP, no browser or background service.
 * Opt-in only. HTTPS POST mirrors Madify's Google web endpoint.
 * This is not the official Google Cloud Translate API.
 */
static BOOL liveEligible(const wchar_t *q){
 size_t n=wcslen(q); if(n<6||n>QUERY_LIMIT)return FALSE;
 if(contains(q,L"://")||contains(q,L"www.")||contains(q,L"@")||contains(q,L"\\")||
    contains(q,L"password")||contains(q,L"passwd")||contains(q,L"api key")||
    contains(q,L"api_key")||contains(q,L"token=")||contains(q,L"secret")||
    contains(q,L"密码")||contains(q,L"密钥")||contains(q,L"验证码")||
    contains(q,L"authorization:")||contains(q,L"bearer ")||contains(q,L"sk-")||
    contains(q,L"doi:")||contains(q,L".pdf")||contains(q,L".docx")||contains(q,L".xlsx")||contains(q,L".exe")||(contains(q,L"10.")&&contains(q,L"/")))return FALSE;
 int letters=0,cjk=0,words=0,digits=0,run=0,other=0;BOOL inWord=FALSE;
 for(const wchar_t *p=q;*p;p++){
  wchar_t c=*p;
  if(iswcntrl(c)&&c!=L'\r'&&c!=L'\n'&&c!=L'\t')return FALSE;
  BOOL latin=(c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z');
  BOOL asia=(c>=0x3400&&c<=0x9fff)||(c>=0x3040&&c<=0x30ff)||(c>=0xac00&&c<=0xd7af);
  if(latin){letters++;if(!inWord)words++;inWord=TRUE;}else inWord=FALSE;
  if(asia)cjk++;if(c>=L'0'&&c<=L'9')digits++;
  if(c==L'{'||c==L'}'||c==L'='||c==L'|'||c==L'<'||c==L'>')other++;
  if(latin||(c>=L'0'&&c<=L'9')||c==L'_'||c==L'-'){if(++run>36)return FALSE;}else run=0;
 }
 return other==0&&digits*3<(int)n&&((words>=4||(words>=3&&(contains(q,L".")||contains(q,L"?")||contains(q,L"!"))))&&letters>=8||cjk>=8);
}
static const wchar_t *liveTarget(const wchar_t *q){
 int han=0,other=0,latin=0;for(;*q;q++){if(*q>=0x3400&&*q<=0x9fff)han++;
 else if((*q>=0x3040&&*q<=0x30ff)||(*q>=0xac00&&*q<=0xd7af))other++;
 else if((*q>=L'A'&&*q<=L'Z')||(*q>=L'a'&&*q<=L'z'))latin++;}
 return han&&han*2>=latin&&!other?L"en":L"zh-CN";
}
/* Bounded JSON parser for the first field of each translated segment.
 * Decode JSON escapes including UTF-16 surrogate pairs; reject malformed data.
 */
static const wchar_t *jws(const wchar_t *p){while(*p&&iswspace(*p))p++;return p;}
static int jhex(wchar_t c){if(c>=L'0'&&c<=L'9')return c-L'0';if(c>=L'a'&&c<=L'f')return c-L'a'+10;if(c>=L'A'&&c<=L'F')return c-L'A'+10;return -1;}
static const wchar_t *jstr(const wchar_t *p,wchar_t *out,size_t cap,size_t *used){
 if(*p++!=L'"')return NULL;
 while(*p&&*p!=L'"'){
  wchar_t c=*p++;if(c<32)return NULL;
  if(c==L'\\'){
   c=*p++;if(!c)return NULL;
   if(c==L'u'){int v=0;for(int i=0;i<4;i++){int x=jhex(*p);if(x<0)return NULL;p++;v=v*16+x;}c=(wchar_t)v;if(!c)return NULL;}
   else if(c==L'n')c=L'\n';else if(c==L'r')c=L'\r';else if(c==L't')c=L'\t';else if(c==L'b')c=L'\b';else if(c==L'f')c=L'\f';
   else if(c!=L'"'&&c!=L'\\'&&c!=L'/')return NULL;
  }
  if(out){if(*used+1>=cap)return NULL;out[(*used)++]=c;out[*used]=0;}
 }
 return *p==L'"'?p+1:NULL;
}
static const wchar_t *jskip(const wchar_t *p,int depth){
 p=jws(p);if(depth>16||!*p)return NULL;
 if(*p==L'"')return jstr(p,NULL,0,NULL);
 if(*p==L'['||*p==L'{'){
  BOOL obj=*p==L'{';wchar_t end=obj?L'}':L']';p=jws(p+1);if(*p==end)return p+1;
  for(;;){if(obj){p=jstr(p,NULL,0,NULL);if(!p)return NULL;p=jws(p);if(*p++!=L':')return NULL;}
   p=jskip(p,depth+1);if(!p)return NULL;p=jws(p);if(*p==end)return p+1;if(*p++!=L',')return NULL;p=jws(p);}
 }
 const wchar_t *start=p;while(*p&&*p!=L','&&*p!=L']'&&*p!=L'}'&&!iswspace(*p))p++;return p==start?NULL:p;
}
static BOOL parseGoogle(const wchar_t *json,wchar_t *out,size_t cap){
 size_t used=0;out[0]=0;const wchar_t *p=jws(json);if(*p++!=L'[')return FALSE;
 p=jws(p);if(*p++!=L'[')return FALSE;p=jws(p);
 while(*p==L'['){
  const wchar_t *seg=p;p=jws(p+1);
  if(*p==L'"'&&!jstr(p,out,cap,&used))return FALSE;
  p=jskip(seg,0);if(!p)return FALSE;p=jws(p);
  if(*p==L']')return used>0;
  if(*p++!=L',')return FALSE;p=jws(p);
 }
 return FALSE;
}
static BOOL googleTranslate(const wchar_t *q,wchar_t *out,LONG gen){
 BOOL ok=FALSE;out[0]=0;HINTERNET session=NULL,connect=NULL,request=NULL;
 wchar_t *encoded=encodeUrl(q);char *body=NULL,*raw=NULL;wchar_t *json=NULL;DWORD size=0,got=0,status=0,statusLen=sizeof(status);
 if(!encoded)goto done;
 size_t n=wcslen(encoded);body=malloc(n+3);raw=malloc(128*1024+1);if(!body||!raw)goto done;
 body[0]='q';body[1]='=';for(size_t i=0;i<=n;i++)body[i+2]=(char)encoded[i];
 session=WinHttpOpen(L"NativeSearch/0.1.5",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0);
 if(!session)goto done;WinHttpSetTimeouts(session,2500,2500,3000,3500);
 connect=WinHttpConnect(session,L"translate.googleapis.com",INTERNET_DEFAULT_HTTPS_PORT,0);if(!connect)goto done;
 wchar_t path[180];swprintf(path,180,L"/translate_a/single?client=gtx&sl=auto&tl=%ls&dt=t&dt=bd&dt=rm",liveTarget(q));
 request=WinHttpOpenRequest(connect,L"POST",path,NULL,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE);if(!request)goto done;
 DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;WinHttpSetOption(request,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof(policy));DWORD disable=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;WinHttpSetOption(request,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable));
 if(gen!=InterlockedCompareExchange(&uiGeneration,0,0)||WaitForSingleObject(stopEvent,0)==WAIT_OBJECT_0)goto done;
 if(!WinHttpSendRequest(request,L"Content-Type: application/x-www-form-urlencoded; charset=utf-8\r\n",-1L,body,(DWORD)(n+2),(DWORD)(n+2),0)||!WinHttpReceiveResponse(request,NULL))goto done;
 if(!WinHttpQueryHeaders(request,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&status,&statusLen,WINHTTP_NO_HEADER_INDEX)||status!=200)goto done;
 do{if(gen!=InterlockedCompareExchange(&uiGeneration,0,0)||WaitForSingleObject(stopEvent,0)==WAIT_OBJECT_0||size>=128*1024)goto done;
  if(!WinHttpReadData(request,raw+size,128*1024-size,&got))goto done;size+=got;
 }while(got);
 raw[size]=0;int chars=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw,-1,NULL,0);if(chars<=0)goto done;
 json=malloc((size_t)chars*sizeof(wchar_t));if(!json||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,raw,-1,json,chars))goto done;
 ok=parseGoogle(json,out,TRANSCAP);
 done:
 if(request)WinHttpCloseHandle(request);if(connect)WinHttpCloseHandle(connect);if(session)WinHttpCloseHandle(session);
 if(body){SecureZeroMemory(body,n+3);free(body);}if(encoded){SecureZeroMemory(encoded,(wcslen(encoded)+1)*sizeof(wchar_t));free(encoded);}
 if(raw){SecureZeroMemory(raw,128*1024+1);free(raw);}if(json){SecureZeroMemory(json,(wcslen(json)+1)*sizeof(wchar_t));free(json);}
 if(!ok)out[0]=0;return ok;
}
