#pragma once
#include <filesystem>
#include <fstream>
#include <sstream>
#include <map>
#include <vector>
#include <algorithm>
#include <cmath>
// The frequency source stays in the user profile. Never compile personal text into binaries.
namespace personal {
// Log-prior limits the effect of very frequent short words. The length bonus
// pays for each internal syllable boundary retained in one lexical unit.
inline int Weight(int count,int syllables) {
  return int(std::lround(1000.0*((syllables-1)*2.6+std::log(double(count))-1.8)));
}
inline bool Build(const std::filesystem::path& dir) {
  auto input=dir / L"personal.tsv", dest=dir / L"personal.idx";
  std::ifstream in(input,std::ios::binary);
  if(!in) return false;
  struct Entry { int count, syllables; std::string word; };
  std::map<std::string,std::map<std::string,Entry>> groups;
  std::string line;
  while(std::getline(in,line)) {
    std::istringstream s(line);
    std::string word,code;
    int count=0;
    if(!std::getline(s,word,'\t')|| !std::getline(s,code,'\t')||!(s>>count)
       || count<2 || word.empty() || code.size()>60)continue;
    std::istringstream split(code);std::string full,init,py;
    std::vector<std::string> syllables;
    while(split>>py){
      if(py.find_first_not_of("abcdefghijklmnopqrstuvwxyz")!=std::string::npos){full.clear();break;}
      groups["S"+py]["-"]={1,1,"-"};
      syllables.push_back(py);full+=py;init+=py.front();
    }
    if(full.empty()||init.empty()||init.size()>12)continue;
    Entry e{count,static_cast<int>(init.size()),word};
    groups["F"+full][word]=e;
    if(init.size()>=2&&count>=5)groups["A"+init][word]=e;
    if(init.size()>=2 && init.size()<=6 && count>=4){
      // Also accept zh/ch/sh as two-letter initials, including inside a word.
      for(size_t j=0;j<syllables.size();j++){
        const auto& py=syllables[j];
        if(py.size()>2 && py[1]=='h' && (py[0]=='z' || py[0]=='s' || py[0]=='c')){
          auto alt=init;alt.insert(j+1,"h");groups["M"+alt][word]=e;
        }
      }
      // Index syllable-level abbreviations and full syllables together.
      for(unsigned mask=1;mask+1<(1u<<syllables.size());++mask){
        std::string mixed;
        for(unsigned j=0;j<syllables.size();j++){
          if(mask&(1u<<j))mixed+=syllables[j];
          else mixed+=syllables[j].front();
        }
        if(mixed!=full && mixed!=init)groups["M"+mixed][word]=e;
      }
    }
  }
  if(groups.empty())return false;
  auto tmp=dir / L"personal.idx.tmp";
  std::ofstream o(tmp,std::ios::binary|std::ios::trunc);
  for(const auto& g:groups){
    std::vector<Entry> sorted;
    for(const auto& item:g.second)sorted.push_back(item.second);
    std::stable_sort(sorted.begin(),sorted.end(),[](const Entry&a,const Entry&b){return a.count>b.count;});
    int rank=0;
    for(const auto& e:sorted){
      if(++rank>(g.first[0]=='A'?6:3))break;
      o<<g.first<<'\t'<<e.word<<'\t'<<e.count<<'\t'<<e.syllables<<'\t'<<Weight(e.count,e.syllables)<<'\n';
    }
  }
  o.close();if(!o)return false;
  std::error_code ec;std::filesystem::rename(tmp,dest,ec);
  return !ec;
}
}




