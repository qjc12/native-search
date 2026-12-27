/* Compact, local-only ECDICT offset index. File-backed, mapped only for a lookup. */
static DWORD read32(const BYTE *p){DWORD v;memcpy(&v,p,sizeof(v));return v;}
static BOOL dictionaryKey(const wchar_t *q,wchar_t *key,size_t cap){
 size_t n=wcslen(q);if(n==0||n>=cap)return FALSE;
 BOOL en=TRUE,zh=TRUE;for(size_t i=0;i<n;i++){wchar_t c=q[i];if(!((c>=L'A'&&c<=L'Z')||(c>=L'a'&&c<=L'z')||(i>0&&(c==L'-'||c==L'\''))))en=FALSE;if(c<0x3400||c>0x9fff)zh=FALSE;key[i]=(c>=L'A'&&c<=L'Z')?c+32:c;}
 key[n]=0;return (en&&n<=81)||(zh&&n<=12);
}
/* 1=found, 0=valid index but not present, -1=unavailable/invalid. */
static int nativeDictionary(const wchar_t *q,wchar_t *out,size_t cap){
 wchar_t key[128],path[MAX_PATH+100];if(!dictionaryKey(q,key,128))return 0;
 char utf[520];int kn=WideCharToMultiByte(CP_UTF8,0,key,-1,utf,sizeof(utf),NULL,NULL)-1;if(kn<1)return -1;
 swprintf(path,MAX_PATH+100,L"%ls\\..\\..\\离线翻译\\native_dictionary.nsd",exeDir);
 HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE)return -1;
 HANDLE map=NULL;const BYTE *b=NULL;LARGE_INTEGER sz;int result=-1;
 if(!GetFileSizeEx(f,&sz)||sz.QuadPart<12||sz.QuadPart>256*1024*1024)goto done;
 map=CreateFileMappingW(f,NULL,PAGE_READONLY,0,0,NULL);if(!map)goto done;
 b=MapViewOfFile(map,FILE_MAP_READ,0,0,0);if(!b)goto done;
 DWORD len=(DWORD)sz.QuadPart,n=read32(b+4);if(memcmp(b,"NSD1",4)||n>2000000||8ull+4ull*(n+1)>len)goto done;
 DWORD floor=8+4*(n+1);if(read32(b+8)!=floor||read32(b+8+4*n)!=len)goto done;
 DWORD lo=0,hi=n;result=0;
 while(lo<hi){DWORD mid=lo+(hi-lo)/2;DWORD a=read32(b+8+4*mid),z=read32(b+12+4*mid);
  if(a<floor||z>len||z<a||z-a<4){result=-1;break;}DWORD k=read32(b+a);if(k>z-a-4){result=-1;break;}
  DWORD common=k<(DWORD)kn?k:(DWORD)kn;int cmp=memcmp(utf,b+a+4,common);if(!cmp)cmp=(kn>(int)k)-(kn<(int)k);
  if(cmp<0)hi=mid;else if(cmp>0)lo=mid+1;else{
   DWORD vlen=z-a-4-k;size_t prefixLen=wcslen(q);if(prefixLen+1>=cap||!vlen){result=-1;break;}
   copyw(out,cap,q);int wide=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,(const char*)b+a+4+k,vlen,out+prefixLen,(int)(cap-prefixLen-1));
   if(wide<=0){result=-1;break;}out[prefixLen+wide]=0;result=1;break;
  }
 }
 done:if(b)UnmapViewOfFile(b);if(map)CloseHandle(map);CloseHandle(f);return result;
}
