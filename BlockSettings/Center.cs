using System;
using System.IO;
using System.Collections.Generic;
using System.Diagnostics;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Markup;
using Microsoft.Win32;

partial class Center {
 const string key=@"HKEY_CURRENT_USER\Software\Rime\Weasel\BlockUI";
 string root,dir=AppDomain.CurrentDomain.BaseDirectory;
 Window w;
 StackPanel body,nav;
 TextBlock status;
 int page;
 string[] tabs={"输入习惯","词库与排序","外观与动效","悬浮栏与图标","快捷键","游戏与焦点","数据与维护"};
 Dictionary<string,string> files=new Dictionary<string,string>();
 Dictionary<string,int> changes=new Dictionary<string,int>();
 Dictionary<string,string> pending=new Dictionary<string,string>();
 const string schema="block_py.custom.yaml",keys="default.custom.yaml";
 T Get<T>(string id) where T:class{return w.FindName(id) as T;}
 Brush Color(string s){return (Brush)new BrushConverter().ConvertFromString(s);}
 TextBlock Text(string s,int size,string color){
  return new TextBlock{Text=s,FontSize=size,Foreground=Color(color),TextWrapping=TextWrapping.Wrap,VerticalAlignment=VerticalAlignment.Center};
 }
 void Guard(Action a){try{a();}catch(Exception ex){MessageBox.Show(w,ex.Message,"方块拼音",MessageBoxButton.OK,MessageBoxImage.Warning);}}
 void Load(){
  files.Clear();
  foreach(string f in new[]{schema,keys}){
   string p=Path.Combine(root,f);
   if(File.Exists(p))files[f]=File.ReadAllText(p,new UTF8Encoding(false,true));
  }
  pending.Clear();changes.Clear();Render();
 }
 Center(string path){
  root=path;
  using(var s=typeof(Center).Assembly.GetManifestResourceStream("Center.xaml"))w=(Window)XamlReader.Load(s);
  nav=Get<StackPanel>("Nav");body=Get<StackPanel>("Body");status=Get<TextBlock>("Status");
  Get<Button>("Save").Click+=delegate{Guard(Apply);};
  Get<Button>("Reset").Click+=delegate{Guard(Load);};
  w.Closing+=(s,e)=>{if(Dirty()&&MessageBox.Show(w,"放弃未保存的更改？","方块拼音",MessageBoxButton.YesNo)!=MessageBoxResult.Yes)e.Cancel=true;};
  w.Closed+=delegate{StopProxy();};
  Load();
 }
 bool Dirty(){return pending.Count+changes.Count>0;}
 void Row(string name,string note,FrameworkElement control){
  var grid=new Grid{Margin=new Thickness(0,11,12,11)};
  grid.ColumnDefinitions.Add(new ColumnDefinition());
  grid.ColumnDefinitions.Add(new ColumnDefinition{Width=GridLength.Auto});
  var labels=new StackPanel{Margin=new Thickness(0,0,12,0),VerticalAlignment=VerticalAlignment.Center};
  labels.Children.Add(Text(name,15,"#192820"));
  if(note.Length>0){var t=Text(note,12,"#62746C");t.Margin=new Thickness(0,4,0,0);labels.Children.Add(t);}
  grid.Children.Add(labels);
  control.VerticalAlignment=VerticalAlignment.Center;
  Grid.SetColumn(control,1);grid.Children.Add(control);
  body.Children.Add(new Border{BorderBrush=Color("#EEF2F1"),BorderThickness=new Thickness(0,0,0,1),Child=grid});
 }
 void Info(string name,string note,string value){Row(name,note,Text(value,14,"#277047"));}
 void ActionRow(string name,string note,string label,Action a){
  var b=new Button{Content=label};b.Click+=delegate{Guard(a);};Row(name,note,b);
 }
 int Value(string id,int fallback){
  if(changes.ContainsKey(id))return changes[id];
  object v=Registry.GetValue(key,id,fallback);
  return v is int?(int)v:fallback;
 }
 void Choice(string name,string note,string labels,int index,Action<int> change){
  if(labels=="关|开"){
   var c=new CheckBox{IsChecked=index==1};
   c.Click+=delegate{change(c.IsChecked==true?1:0);Render();};Row(name,note,c);
  }else{
   var c=new ComboBox{ItemsSource=labels.Split('|'),SelectedIndex=index,Width=165,Padding=new Thickness(8,5,8,5)};
   c.SelectionChanged+=delegate{if(c.SelectedIndex>=0){change(c.SelectedIndex);Render();}};Row(name,note,c);
  }
 }
 void Setting(string id,string name,string note,int fallback,string labels){
  Choice(name,note,labels,Value(id,fallback),i=>{changes[id]=i;});
 }
 void Toggle(string id,string name,string note){Setting(id,name,note,1,"关|开");}
 // Limit edits to unique, exact scalar keys in this distribution. Keep comments and unrelated YAML intact.
 Regex Pattern(string id){
  string indent=id.StartsWith("Shift_")?"    ":"  ";
  return new Regex("(?m)^("+indent+Regex.Escape(id)+@":[ \t]*)([a-z0-9_]+)(?=[ \t]*(?:#[^\r\n]*)?\r?$)");
 }
 void Yaml(string id,string name,string note,string labels,string values){
  string f=id.StartsWith("Shift_")?keys:schema;
  var vals=values.Split('|');
  var matches=Pattern(id).Matches(files.ContainsKey(f)?files[f]:"");
  string v=pending.ContainsKey(id)?pending[id]:matches.Count==1?matches[0].Groups[2].Value:"";
  int ix=Array.IndexOf(vals,v);
  if(ix<0){Info(name,"当前配置格式无法安全编辑","只读");return;}
  Choice(name,note,labels,ix,i=>{if(vals[i]==matches[0].Groups[2].Value)pending.Remove(id);else pending[id]=vals[i];});
 }
 void Preview(){
  bool dark=Value("Theme",0)==2||(Value("Theme",0)==0&&Convert.ToInt32(Registry.GetValue(@"HKEY_CURRENT_USER\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize","AppsUseLightTheme",1))==0);
  string ink=dark?"#F3DDFF":"#4B341C";
  var p=new StackPanel();
  p.Children.Add(Text(Value("Split",1)==1?"jiu'xiang'zhe'yang │":"jiuxiangzheyang │",13+2*Value("InputSize",1),ink));
  var row=new WrapPanel{Margin=new Thickness(0,9,0,0)};
  int size=15+2*Value("WordSize",1);
  row.Children.Add(new Border{Background=Color(dark?"#CA9AFF":"#D4EDAD"),CornerRadius=new CornerRadius(6),Padding=new Thickness(10,4,10,4),Child=Text("1  就像这样",size,"#1D3025")});
  row.Children.Add(Text("    2  就想这样",size,ink));p.Children.Add(row);
  body.Children.Add(new Border{Child=p,CornerRadius=new CornerRadius(10),Margin=new Thickness(0,20,12,0),Padding=new Thickness(18,12,18,12),Background=Color(dark?"#291C40":"#FFF1DA")});
 }
 void Render(){
  double offset=Get<ScrollViewer>("Scroll").VerticalOffset;
  nav.Children.Clear();body.Children.Clear();
  for(int i=0;i<tabs.Length;i++){
   int j=i;
   var b=new Button{Content=tabs[i],HorizontalContentAlignment=HorizontalAlignment.Left,FontSize=16,Padding=new Thickness(17,13,17,13),Margin=new Thickness(0,0,0,5),Background=Color(i==page?"#D4F3E0":"Transparent")};
   b.Click+=delegate{page=j;Render();Get<ScrollViewer>("Scroll").ScrollToTop();};nav.Children.Add(b);
  }
  var title=Text(page==7?"高级":page==8?"网络代理":tabs[page],20,"#172E21");title.FontWeight=FontWeights.SemiBold;title.Margin=new Thickness(0,0,0,8);body.Children.Add(title);
  string config=files.ContainsKey(schema)?files[schema]:"";
  switch(page){
   case 0:
    Info("方块全拼","支持首字母和混合拼音","横排");
    Yaml("menu/page_size","每页候选","使用数字键选字","3|4|5|6|7|8|9","3|4|5|6|7|8|9");
    Yaml("translator/enable_sentence","整句输入","允许跨词组句","关|开","false|true");
    Toggle("Split","音节分隔","显示半角撇号，不改变实际输入");
    Info("标点符号","当前方案的全角与半角表均使用英文标点","英文半角");
    Info("拆字查字","小写 u 后输入部件拼音","u");
    Preview();break;
   case 1:
    Yaml("translator/enable_user_dict","主词库学习","独立导入的个人词表仍可参与候选","关|开","false|true");
    foreach(string id in new[]{"block_hi","block_lo","block_fix"}){
     var m=Regex.Match(config,"(?m)^  "+id+@": [^\r\n]*initial_quality: ([-.0-9]+)");
     Info(id=="block_hi"?"高频个人词":id=="block_lo"?"普通个人词":"纠错候选","词表初始权重，不代表最终排名",m.Success?m.Groups[1].Value:"未识别");
    }
    Info("个人排序","仅检查配置是否引用排序脚本",config.Contains("lua_filter@*personal_rank")?"已配置":"未配置");
    ActionRow("用户词典","导入、导出与快照","管理词典",()=>Deploy("/dict"));break;
   case 2:
    Setting("Theme","候选窗和悬浮栏","设置中心保持 A 版浅色布局",0,"跟随系统|草地方块|紫晶方块");
    Setting("WordSize","候选字号","逻辑像素",1,"15|17|19|21");
    Setting("InputSize","拼音字号","逻辑像素",1,"13|15|17|19");
    Toggle("Impact","候选动效","选中光条与粒子反馈");
    Setting("Duration","动效时长","不延迟选字",1,"180 ms|310 ms|450 ms");
    Toggle("Burst","上屏特效","提交文字时显示粒子");
    Preview();break;
   case 3:
    Toggle("ShowBar","显示悬浮栏","拖动左侧方块移动，右键打开菜单");
    Toggle("HideFull","全屏隐藏","游戏和全屏应用中隐藏悬浮栏");
    Setting("Indicator","系统状态图标","跟随 Windows 任务栏深浅色",0,"A  极简下划线|B  彩色键帽");
    Info("悬浮栏主题","与候选窗同步，在外观与动效中调整","自动联动");
    Info("麦克风按钮","仅打开 Windows 声音设置","无云听写");break;
   case 4:
    foreach(string id in new[]{"Shift_L","Shift_R"})
     Yaml(id,id=="Shift_L"?"左 Shift":"右 Shift","轻按切换时的处理","禁用|上屏原始拼音|上屏候选|清空组合|临时英文","noop|commit_code|commit_text|clear|inline_ascii");
    Info("简繁切换","输入方案快捷键","Ctrl + Shift + 4");
    Info("中英文切换","输入方案快捷键","Ctrl + Shift + 2");
    Info("方案菜单","默认菜单快捷键","F4");break;
   case 5:
    Setting("FocusChinese","进入输入框","收到输入法焦点事件时",1,"英文|中文");
    Toggle("LeaveEnglish","离开后切英文","失焦时仍会清空未提交的组合");
    Toggle("League","英雄联盟候选窗","重新打开游戏后生效，实际显示取决于游戏窗口模式");
    Info("Minecraft","当前仅有通用焦点处理，无法判断所有游戏内文本框","未专门适配");break;
   case 7:
    ActionRow("数据与维护","", "返回",()=>Go(6));
    ActionRow("网络代理","独立的本地 HTTP 代理，默认关闭","打开",()=>Go(8));break;
   case 8:
    ProxyPage();break;
   case 6:
    ActionRow("高级","可选工具与网络设置","打开",()=>Go(7));
    ActionRow("本机配置","查看个人方案和词典文件","打开目录",()=>Process.Start(root));
    ActionRow("词库快照","使用原有词典管理工具","管理词典",()=>Deploy("/dict"));
    ActionRow("重新部署","先保存更改，再重新加载本地方案","部署",()=>{if(Dirty())throw new Exception("请先保存或撤销更改");Deploy("/deploy");});
    ActionRow("传统设置","使用小狼毫自带的配置工具","打开",()=>Deploy(""));
    Info("设置备份","修改方案时在原目录保留带时间戳的 .bak 文件","仅本机");break;
  }
  status.Text=pending.Count>0?"保存后将备份方案并重新部署。":Dirty()?"有未保存的更改。":"当前显示本地配置，预览为示例。";
  if(proxy!=null)status.Text="本地代理运行中 · 127.0.0.1:10809    "+status.Text;
  Get<ScrollViewer>("Scroll").ScrollToVerticalOffset(offset);
 }
 void Deploy(string args){
  Process.Start(new ProcessStartInfo(Path.Combine(dir,"WeaselDeployer.exe"),args){WorkingDirectory=dir});
 }
 void Apply(){
  bool deploy=pending.Count>0;
  if(!Dirty())return;
  if(deploy&&MessageBox.Show(w,"保存并重新部署输入方案？部署期间输入会短暂停顿。","方块拼音",MessageBoxButton.OKCancel)!=MessageBoxResult.OK)return;
  var backups=new Dictionary<string,string>();
  try{
   foreach(var item in files){
    string text=item.Value,path=Path.Combine(root,item.Key);
    foreach(var pair in pending){
     if((pair.Key.StartsWith("Shift_")?keys:schema)!=item.Key)continue;
     text=Pattern(pair.Key).Replace(text,m=>m.Groups[1].Value+pair.Value);
    }
    if(text==item.Value)continue;
    if(File.ReadAllText(path)!=item.Value)throw new Exception("配置已被其他程序修改，请撤销更改后重新读取。");
    string bak=path+"."+DateTime.UtcNow.Ticks+".bak",tmp=bak+".tmp";
    try{
     byte[] bytes=File.ReadAllBytes(path);
     File.WriteAllText(tmp,text,new UTF8Encoding(bytes.Length>=3&&bytes[0]==239&&bytes[1]==187&&bytes[2]==191));
     File.Replace(tmp,path,bak);
     backups[path]=bak;
    }finally{if(File.Exists(tmp))File.Delete(tmp);}
   }
  }catch{
   foreach(var pair in backups)File.Copy(pair.Value,pair.Key,true);
   throw;
  }
  foreach(var item in changes)Registry.SetValue(key,item.Key,item.Value,RegistryValueKind.DWord);
  Load();
  status.Text="已保存。部分设置在下次输入或重新打开应用时生效。";
  if(deploy){Deploy("/deploy");status.Text="已请求重新部署，尚未确认结果。";}
 }
 [STAThread] static void Main(string[] args){
  try{
   if(args.Length!=1||!Directory.Exists(args[0]))throw new Exception("请从方块拼音悬浮栏打开设置。");
   new Application().Run(new Center(args[0]).w);
  }catch(Exception e){MessageBox.Show(e.Message,"方块拼音");}
 }
}
