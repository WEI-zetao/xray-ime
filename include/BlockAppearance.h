#pragma once
#include <windows.h>
namespace block_ui {
inline DWORD preference(const wchar_t* name, DWORD fallback=0, bool system=false){
  DWORD v=fallback, len=sizeof(v);
  return RegGetValueW(HKEY_CURRENT_USER,system?
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize":
    L"Software\\Rime\\Weasel\\BlockUI",name,RRF_RT_REG_DWORD,nullptr,&v,&len)==ERROR_SUCCESS?v:fallback;
}
inline void save(const wchar_t* name,DWORD value){
  RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\Rime\\Weasel\\BlockUI",name,REG_DWORD,&value,sizeof(value));
}
inline bool dark(){
  DWORD mode=preference(L"Theme");
  return mode?mode==2:!preference(L"AppsUseLightTheme",1,true);
}
}
