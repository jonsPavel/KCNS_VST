#include "driver.h"
int wmain(int argc,wchar_t**argv)try{
 if(argc!=2||FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
 {Card c;c.init(argv[1]);}
 CoUninitialize();
}catch(const std::exception&e){printf("%s\n",e.what());return 2;}
