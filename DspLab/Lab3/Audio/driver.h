#pragma once
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <cstdio>
#include <stdexcept>
#include "iasiodrv.h"
struct Card {
 IASIO* dev=nullptr;
 double rate=0;
 long size=0;
 bool buffers=false,active=false;
 ~Card(){if(active)dev->stop();if(buffers)dev->disposeBuffers();if(dev)dev->Release();}
 void init(const wchar_t* name){
   wchar_t key[256]{},str[100]{};
   swprintf_s(key,L"SOFTWARE\\ASIO\\%ls",name);
   DWORD len=sizeof(str);
   if(RegGetValueW(HKEY_LOCAL_MACHINE,key,L"CLSID",RRF_RT_REG_SZ,nullptr,str,&len)!=ERROR_SUCCESS)throw std::runtime_error("No registration");
   CLSID id{};if(FAILED(CLSIDFromString(str,&id)))throw std::runtime_error("bad id");
   auto hr=CoCreateInstance(id,nullptr,CLSCTX_INPROC_SERVER,id,(void**)&dev);
   printf("CoCreateInstance=%08lx\n",hr);fflush(stdout);
   if(FAILED(hr))throw std::runtime_error("Driver unavailable");
   if(!dev->init(GetDesktopWindow())){char error[256]{};dev->getErrorMessage(error);printf("driver init: %s\n",error);throw std::runtime_error("init failed");}
   long i,o,lo,hi,step;
   if(dev->getChannels(&i,&o)!=ASE_OK||o<2||dev->getBufferSize(&lo,&hi,&size,&step)!=ASE_OK||dev->getSampleRate(&rate)!=ASE_OK)throw std::runtime_error("driver settings unavailable");
   printf("in=%ld out=%ld size=%ld min=%ld max=%ld rate=%.1f\n",i,o,size,lo,hi,rate);fflush(stdout);
 }
};
