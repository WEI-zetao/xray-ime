#pragma once
#include <string>
#include <vector>
#include <unordered_set>

namespace pinyin_display {
// Spellings from the bundled Luna Pinyin dictionary. Explicit boundaries win.
inline std::wstring format(std::wstring s, size_t& caret, bool split) {
  auto mark=s.find(L'\u2038');
  if(mark!=s.npos)s.erase(mark,1);
  caret=s.size();
  if(mark==s.npos)mark=s.size();
  if(!split){caret=mark;return s;}
  auto latin=[](wchar_t c){return c>=L'a'&&c<=L'z';};
  for(size_t i=1;i+1<s.size();++i)
    if(s[i]==' '&&latin(s[i-1])&&latin(s[i+1]))s[i]=L'\'';
  if(s.empty()||s.size()>128||s.front()=='u'||s.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz")!=s.npos){
    caret=mark;return s;
  }
  static const std::unordered_set<std::wstring> valid={
    L"a",L"ai",L"an",L"ang",L"ao",L"ba",L"bai",L"ban",L"bang",L"bao",L"bei",L"ben",L"beng",L"bi",L"bian",L"biang",L"biao",L"bie",L"bin",L"bing",L"bo",L"bu",L"ca",L"cai",L"can",L"cang",L"cao",L"ce",L"cei",L"cen",L"ceng",L"cha",L"chai",L"chan",L"chang",L"chao",L"che",L"chen",L"cheng",L"chi",L"chong",L"chou",L"chu",L"chua",L"chuai",L"chuan",L"chuang",L"chui",L"chun",L"chuo",L"ci",L"cong",L"cou",L"cu",L"cuan",L"cui",L"cun",L"cuo",L"da",L"dai",L"dan",L"dang",L"dao",L"de",L"dei",L"den",L"deng",L"di",L"dia",L"dian",L"diao",L"die",L"din",L"ding",L"diu",L"dong",L"dou",L"du",L"duan",L"dui",L"dun",L"duo",L"e",L"eh",L"ei",L"en",L"eng",L"er",L"fa",L"fan",L"fang",L"fei",L"fen",L"feng",L"fiao",L"fo",L"fong",L"fou",L"fu",L"ga",L"gai",L"gan",L"gang",L"gao",L"ge",L"gei",L"gen",L"geng",L"gong",L"gou",L"gu",L"gua",L"guai",L"guan",L"guang",L"gui",L"gun",L"guo",L"ha",L"hai",L"han",L"hang",L"hao",L"he",L"hei",L"hen",L"heng",L"hong",L"hou",L"hu",L"hua",L"huai",L"huan",L"huang",L"hui",L"hun",L"huo",L"ji",L"jia",L"jian",L"jiang",L"jiao",L"jie",L"jin",L"jing",L"jiong",L"jiu",L"ju",L"juan",L"jue",L"jun",L"ka",L"kai",L"kan",L"kang",L"kao",L"ke",L"kei",L"ken",L"keng",L"kong",L"kou",L"ku",L"kua",L"kuai",L"kuan",L"kuang",L"kui",L"kun",L"kuo",L"la",L"lai",L"lan",L"lang",L"lao",L"le",L"lei",L"leng",L"li",L"lia",L"lian",L"liang",L"liao",L"lie",L"lin",L"ling",L"liu",L"lo",L"long",L"lou",L"lu",L"luan",L"lun",L"luo",L"lv",L"lvan",L"lve",L"ma",L"mai",L"man",L"mang",L"mao",L"me",L"mei",L"men",L"meng",L"mi",L"mian",L"miao",L"mie",L"min",L"ming",L"miu",L"mo",L"mou",L"mu",L"na",L"nai",L"nan",L"nang",L"nao",L"ne",L"nei",L"nen",L"neng",L"ni",L"nia",L"nian",L"niang",L"niao",L"nie",L"nin",L"ning",L"niu",L"nong",L"nou",L"nu",L"nuan",L"nun",L"nuo",L"nv",L"nve",L"o",L"ou",L"pa",L"pai",L"pan",L"pang",L"pao",L"pei",L"pen",L"peng",L"pi",L"pia",L"pian",L"piao",L"pie",L"pin",L"ping",L"po",L"pou",L"pu",L"qi",L"qia",L"qian",L"qiang",L"qiao",L"qie",L"qin",L"qing",L"qiong",L"qiu",L"qu",L"quan",L"que",L"qun",L"ran",L"rang",L"rao",L"re",L"ren",L"reng",L"ri",L"rong",L"rou",L"ru",L"rua",L"ruan",L"rui",L"run",L"ruo",L"sa",L"sai",L"san",L"sang",L"sao",L"se",L"sei",L"sen",L"seng",L"sha",L"shai",L"shan",L"shang",L"shao",L"she",L"shei",L"shen",L"sheng",L"shi",L"shou",L"shu",L"shua",L"shuai",L"shuan",L"shuang",L"shui",L"shun",L"shuo",L"si",L"song",L"sou",L"su",L"suan",L"sui",L"sun",L"suo",L"ta",L"tai",L"tan",L"tang",L"tao",L"te",L"tei",L"teng",L"ti",L"tian",L"tiao",L"tie",L"ting",L"tong",L"tou",L"tu",L"tuan",L"tui",L"tun",L"tuo",L"wa",L"wai",L"wan",L"wang",L"wei",L"wen",L"weng",L"wo",L"wong",L"wu",L"xi",L"xia",L"xian",L"xiang",L"xiao",L"xie",L"xin",L"xing",L"xiong",L"xiu",L"xu",L"xuan",L"xue",L"xun",L"ya",L"yai",L"yan",L"yang",L"yao",L"ye",L"yi",L"yin",L"ying",L"yo",L"yong",L"you",L"yu",L"yuan",L"yue",L"yun",L"za",L"zai",L"zan",L"zang",L"zao",L"ze",L"zei",L"zen",L"zeng",L"zha",L"zhai",L"zhan",L"zhang",L"zhao",L"zhe",L"zhei",L"zhen",L"zheng",L"zhi",L"zhong",L"zhou",L"zhu",L"zhua",L"zhuai",L"zhuan",L"zhuang",L"zhui",L"zhun",L"zhuo",L"zi",L"zong",L"zou",L"zu",L"zuan",L"zui",L"zun",L"zuo"
  };
  // Prefer complete syllables, then fewer boundaries, then longer left match.
  const int n=int(s.size());
  std::vector<int> cost(n+1),next(n);
  for(int i=n-1;i>=0;--i){
    cost[i]=100000;
    for(int j=(std::min)(n,i+6);j>i;--j){
      auto part=s.substr(i,j-i);
      int penalty=valid.count(part)?1:((j==i+1||part==L"zh"||part==L"ch"||part==L"sh")?10:100000);
      if(cost[j]+penalty<cost[i]){cost[i]=cost[j]+penalty;next[i]=j;}
    }
  }
  std::wstring out;
  caret=mark;
  for(int i=0;i<n;i=next[i]){
    if(i){out+=L'\'';if(size_t(i)<mark)++caret;}
    out.append(s,i,next[i]-i);
  }
  return out;
}
}
