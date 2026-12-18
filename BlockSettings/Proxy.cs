using System;
using System.IO;
using System.Collections.Generic;
using System.Diagnostics;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Web;
using System.Web.Script.Serialization;
using System.Windows;
using System.Windows.Controls;
using Microsoft.Win32;

partial class Center {
 const string vault=@"Software\BlockPinyin\Proxy";
 Process proxy;
 string proxyMessage="";
 void Go(int n){page=n;Render();Get<ScrollViewer>("Scroll").ScrollToTop();}
 static void Require(bool ok,string message){if(!ok)throw new InvalidOperationException(message);}
 static string Config(string link,out string kind){
  Uri u;
  Guid id;
  Require(link.Length<8192,"链接过长");
  Require(Uri.TryCreate(link,UriKind.Absolute,out u),"链接格式无效");
  // Never accept arbitrary core JSON, executable names or launch options from a link.
  Require(u.Scheme=="vless"&&u.Port>0&&u.Host.Length>0&&u.AbsolutePath=="/","需要带端口的 VLESS 链接");
  Require(Guid.TryParseExact(u.UserInfo,"D",out id),"节点 UUID 无效");
  var q=HttpUtility.ParseQueryString(u.Query);
  var net=q["type"]??"tcp";
  if(net=="tcp")net="raw";
  string security=q["security"],flow=q["flow"]??"",sni=q["sni"]??"",fp=q["fp"]??"chrome";
  bool reality=security=="reality";
  Require(reality||security=="tls","仅支持 REALITY 或 TLS");
  Require((q["encryption"]??"none")=="none"&&(q["headerType"]??"none")=="none","不支持此加密或伪装参数");
  Require(net=="raw"||net=="grpc"||net=="xhttp"||(!reality&&net=="ws"),"不支持此传输组合");
  Require(flow==""||(net=="raw"&&flow=="xtls-rprx-vision"),"仅支持 RAW 的 Vision 流控");
  string allowed="|type|security|encryption|flow|sni|fp|headerType|";
  allowed+=reality?"pbk|sid|spx|":"alpn|";
  if(net=="grpc")allowed+="serviceName|authority|mode|";
  if(net=="ws"||net=="xhttp")allowed+="host|path|";
  if(net=="xhttp")allowed+="mode|";
  foreach(string k in q.AllKeys)
   Require(!String.IsNullOrEmpty(k)&&!k.Contains("|")&&allowed.Contains("|"+k+"|")&&q.GetValues(k).Length==1&&!Regex.IsMatch(q[k],@"[\x00-\x1f\x7f]"),"链接包含重复或未支持的选项");
  var stream=new Dictionary<string,object>{{"network",net},{"security",security}};
  if(reality){
   string pbk=q["pbk"]??"",sid=q["sid"]??"",spx=q["spx"]??"/";
   Require(Regex.IsMatch(pbk,"^[A-Za-z0-9_-]{43}$")&&Convert.FromBase64String(pbk.Replace('-','+').Replace('_','/')+"=").Length==32,"REALITY 公钥无效");
   Require(Regex.IsMatch(sid,"^(?:[a-fA-F0-9]{2}){0,8}$")&&spx.StartsWith("/")&&Uri.CheckHostName(sni)!=UriHostNameType.Unknown,"请检查 SNI、短 ID 和路径");
   stream["realitySettings"]=new {serverName=sni,fingerprint=fp,password=pbk,shortId=sid,spiderX=spx};
  }else{
   var tls=new Dictionary<string,object>{{"serverName",sni.Length==0?u.IdnHost:sni},{"fingerprint",fp}};
   if(!String.IsNullOrEmpty(q["alpn"]))tls["alpn"]=q["alpn"].Split(',');
   stream["tlsSettings"]=tls;
  }
  if(net=="grpc"){
   Require(q["mode"]==null||q["mode"]=="gun"||q["mode"]=="multi","不支持此 gRPC 模式");
   stream["grpcSettings"]=new {serviceName=q["serviceName"]??"",authority=q["authority"]??"",multiMode=q["mode"]=="multi"};
  }
  if(net=="xhttp")stream["xhttpSettings"]=new {host=q["host"]??"",path=q["path"]??"/",mode=q["mode"]??"auto"};
  if(net=="ws")stream["wsSettings"]=new {host=q["host"]??"",path=q["path"]??"/"};
  kind=security.ToUpperInvariant()+" · "+net.ToUpperInvariant()+(flow==""?"":" · Vision");
  // This pinned Xray source removed the nested vnext format.
  var settings=new {address=u.IdnHost,port=u.Port,id=id.ToString(),flow=flow,encryption="none"};
  return new JavaScriptSerializer().Serialize(new {
   log=new {loglevel="none"},
   inbounds=new[]{new {listen="127.0.0.1",port=10809,protocol="http",settings=new {}}},
   outbounds=new[]{new {protocol="vless",settings=settings,streamSettings=stream}}
  });
 }
 string ReadLink(){
  using(var k=Registry.CurrentUser.OpenSubKey(vault)){
   byte[] data=k==null?null:k.GetValue("Node") as byte[];
   return data==null?"":Encoding.UTF8.GetString(ProtectedData.Unprotect(data,null,DataProtectionScope.CurrentUser));
  }
 }
 void ProxyPage(){
  ActionRow("高级","关闭设置中心会停止本地代理","返回",()=>Go(7));
  string kind="未导入";
  bool saved=false;
  try{string link=ReadLink();if(link!=""){Config(link,out kind);saved=true;}}catch{kind="无法读取，请重新导入";}
  Info("VLESS 节点","仅当前 Windows 用户加密保存一个节点",kind);
  Info("Xray-core","仅启动时读取本机内核",File.Exists(Path.Combine(dir,"xray.exe"))?"文件存在":"尚未构建");
  if(proxy==null){
   var input=new PasswordBox{Width=192,MaxLength=8192,Padding=new Thickness(6)};
   Row("粘贴 VLESS 链接","导入立即保存，替换原节点",input);
   ActionRow("导入节点","校验格式，不联网测试","导入",()=>{
    string s=input.Password.Trim(),desc;
    Config(s,out desc);
    if(saved&&MessageBox.Show(w,"替换已保存的节点？","VLESS",MessageBoxButton.YesNo)!=MessageBoxResult.Yes)return;
    using(var k=Registry.CurrentUser.CreateSubKey(vault))k.SetValue("Node",ProtectedData.Protect(Encoding.UTF8.GetBytes(s),null,DataProtectionScope.CurrentUser));
    input.Clear();proxyMessage="已导入，尚未连接";Render();
   });
   if(saved)ActionRow("本地 HTTP 代理","127.0.0.1:10809 · 不修改系统代理","启动",StartProxy);
   ActionRow("删除本地节点","仅删除本工具保存的副本","删除",()=>{
    if(MessageBox.Show(w,"删除本地节点？","VLESS",MessageBoxButton.YesNo)!=MessageBoxResult.Yes)return;
    using(var k=Registry.CurrentUser.CreateSubKey(vault))k.DeleteValue("Node",false);
    proxyMessage="";Render();
   });
  }else ActionRow("内核进程运行中","未检测远端连通性，端口 10809","停止",()=>{StopProxy();Render();});
  if(proxyMessage!="")body.Children.Add(Text(proxyMessage,13,"#745028"));
 }
 void StartProxy(){
  string desc,config=Config(ReadLink(),out desc),exe=Path.Combine(dir,"xray.exe");
  Require(File.Exists(exe),"缺少随版本构建的 xray.exe");
  var p=new Process{StartInfo=new ProcessStartInfo(exe,"run -config stdin: -format json"){
   UseShellExecute=false,WorkingDirectory=dir,RedirectStandardInput=true,RedirectStandardOutput=true,RedirectStandardError=true,CreateNoWindow=true}};
  p.EnableRaisingEvents=true;
  p.Exited+=delegate{w.Dispatcher.BeginInvoke(new Action(()=>{
   if(proxy!=p)return;
   proxy=null;p.Dispose();proxyMessage="内核已退出，请检查节点参数和端口占用。";Render();
  }));};
  Require(p.Start(),"内核启动失败");
  proxy=p;
  try{
   p.BeginErrorReadLine();p.BeginOutputReadLine();
   byte[] data=Encoding.UTF8.GetBytes(config);
   using(var pipe=p.StandardInput.BaseStream)pipe.Write(data,0,data.Length);
  }catch{StopProxy();throw new Exception("无法传递配置，请检查内核版本");}
  proxyMessage="";Render();
 }
 void StopProxy(){
  var p=proxy;if(p==null)return;
  try{if(!p.HasExited)p.Kill();}catch(InvalidOperationException){}catch(System.ComponentModel.Win32Exception){MessageBox.Show("无法停止本次启动的 Xray 进程，请检查任务管理器。");return;}
  proxy=null;p.Dispose();proxyMessage="已停止";
 }
}
