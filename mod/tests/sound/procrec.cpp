// procrec <pid> <seconds> <out.wav>: records what one process plays (WASAPI process loopback), 48 kHz float stereo. Prints gaps in the stream.
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <audioclientactivationparams.h>
#include <cstdio>
#include <vector>
#include <string>
struct H : IActivateAudioInterfaceCompletionHandler, IAgileObject { HANDLE e=CreateEvent(0,0,0,0); LONG r=1;
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i,void**p){ if(i==__uuidof(IUnknown)||i==__uuidof(IActivateAudioInterfaceCompletionHandler)) *p=(IActivateAudioInterfaceCompletionHandler*)this; else if(i==__uuidof(IAgileObject)) *p=(IAgileObject*)this; else { *p=0; return E_NOINTERFACE; } return S_OK; }
 ULONG STDMETHODCALLTYPE AddRef(){return 2;} ULONG STDMETHODCALLTYPE Release(){return 1;}
 HRESULT STDMETHODCALLTYPE ActivateCompleted(IActivateAudioInterfaceAsyncOperation*){ SetEvent(e); return S_OK; } };
int main(int c,char**v){ if(c<4) return 1; CoInitializeEx(0,COINIT_MULTITHREADED); AUDIOCLIENT_ACTIVATION_PARAMS a={}; a.ActivationType=AUDIOCLIENT_ACTIVATION_TYPE_PROCESS_LOOPBACK; a.ProcessLoopbackParams.TargetProcessId=atoi(v[1]); a.ProcessLoopbackParams.ProcessLoopbackMode=PROCESS_LOOPBACK_MODE_INCLUDE_TARGET_PROCESS_TREE;
 PROPVARIANT p={}; p.vt=VT_BLOB; p.blob.cbSize=sizeof a; p.blob.pBlobData=(BYTE*)&a; H h; IActivateAudioInterfaceAsyncOperation* o=0; HRESULT r=ActivateAudioInterfaceAsync(VIRTUAL_AUDIO_DEVICE_PROCESS_LOOPBACK,__uuidof(IAudioClient),&p,&h,&o); if(FAILED(r)){printf("activate %lx\n",r);return 1;} WaitForSingleObject(h.e,5000);
 HRESULT q; IUnknown* u=0; o->GetActivateResult(&q,&u); if(FAILED(q)||!u){printf("result %lx\n",q);return 1;} IAudioClient* k; u->QueryInterface(&k);
 WAVEFORMATEX w={WAVE_FORMAT_IEEE_FLOAT,2,48000,48000*8,8,32,0}; r=k->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_LOOPBACK|AUDCLNT_STREAMFLAGS_EVENTCALLBACK|AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM,2000000,0,&w,0); if(FAILED(r)){printf("init %lx\n",r);return 1;}
 HANDLE e=CreateEvent(0,0,0,0); k->SetEventHandle(e); IAudioCaptureClient* cc; k->GetService(IID_PPV_ARGS(&cc)); k->Start(); std::vector<float> d; ULONGLONG end=GetTickCount64()+atoi(v[2])*1000; int disc=0,sil=0;
 while(GetTickCount64()<end){ WaitForSingleObject(e,100); UINT32 n; while(SUCCEEDED(cc->GetNextPacketSize(&n))&&n){ BYTE* b; DWORD f; UINT64 pos,t; if(FAILED(cc->GetBuffer(&b,&n,&f,&pos,&t))) break; if(f&AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY) disc++; if(f&AUDCLNT_BUFFERFLAGS_SILENT){ sil++; d.insert(d.end(),n*2,0.f);} else d.insert(d.end(),(float*)b,(float*)b+n*2); cc->ReleaseBuffer(n);} }
 k->Stop(); FILE* f=fopen(v[3],"wb"); UINT32 s=(UINT32)d.size()*4,x=36+s,t=16; fwrite("RIFF",1,4,f);fwrite(&x,4,1,f);fwrite("WAVEfmt ",1,8,f);fwrite(&t,4,1,f);fwrite(&w,16,1,f);fwrite("data",1,4,f);fwrite(&s,4,1,f);fwrite(d.data(),1,s,f);fclose(f); float m=0; for(float y:d) m=max(m,fabsf(y)); printf("%.1f s, peak %.5f, discontinuities %d, silent packets %d\n",d.size()/96000.,m,disc,sil); }
