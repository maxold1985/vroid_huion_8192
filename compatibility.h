#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <string>
#include <array>
inline bool MatchModuleHash(const wchar_t* name,const char* expected){
 HMODULE mod=GetModuleHandleW(name); if(!mod)return false;
 wchar_t path[32768]; DWORD n=GetModuleFileNameW(mod,path,32768);if(!n||n>=32768)return false;
 HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);if(file==INVALID_HANDLE_VALUE)return false;
 BCRYPT_ALG_HANDLE alg{}; BCRYPT_HASH_HANDLE hash{}; std::array<unsigned char,32> digest{}; std::array<unsigned char,65536> buf{};
 bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0;
 if(ok)ok=BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0;
 while(ok){DWORD got{};if(!ReadFile(file,buf.data(),static_cast<DWORD>(buf.size()),&got,nullptr)){ok=false;break;}if(!got)break;ok=BCryptHashData(hash,buf.data(),got,0)>=0;}
 if(ok)ok=BCryptFinishHash(hash,digest.data(),static_cast<ULONG>(digest.size()),0)>=0;
 if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);CloseHandle(file);
 if(!ok)return false;std::string hex;for(auto b:digest){hex+="0123456789abcdef"[b>>4];hex+="0123456789abcdef"[b&15];}return hex==expected;
}
inline bool CompatibleModules(){return MatchModuleHash(L"GameAssembly.dll","bf15a4a132915425ee3613a5fb92d8617aac951ab6ffd015009ee804dc34595e")&&MatchModuleHash(L"UnityPlayer.dll","4abd2ee6d6ca6176b3122a22cc0264ea0e3c1674bd2969621fe72decbf7b5134");}
