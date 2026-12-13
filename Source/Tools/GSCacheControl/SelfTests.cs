using System;
using System.Diagnostics;
using System.IO;
using System.Globalization;
using System.Linq;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Windows.Forms;

namespace GSCacheControl {
    static class SelfTests {
        static string report;
        static void Pass(string name) {File.AppendAllText(report,"PASS "+name+Environment.NewLine,Encoding.UTF8);}
        static void Assert(bool condition,string message) {if(!condition) throw new Exception(message);}
        static void Reject(Action action,string name) {bool rejected=false; try {action();} catch {rejected=true;} Assert(rejected,"Not rejected: "+name); Pass(name);}
        static int FreePort() {var listener=new TcpListener(IPAddress.Loopback,0); listener.Start(); int port=((IPEndPoint)listener.LocalEndpoint).Port; listener.Stop(); return port;}
        static void Config(string file,int type,int port) {File.WriteAllText(file,"<RAN_SERVER><SERVER_TYPE>"+type+"</SERVER_TYPE><SERVICE_PORT>"+port+"</SERVICE_PORT><SESSION_SERVER IP=\"127.0.0.1\" PORT=\"4003\" /></RAN_SERVER>",Encoding.UTF8);}
        static void Wait(Func<bool> condition,string failure) {
            var clock=Stopwatch.StartNew(); while(clock.ElapsedMilliseconds<10000) {Application.DoEvents(); if(condition()) return; Thread.Sleep(40);} throw new Exception(failure);
        }
        static string NestedLog(string root,int pid,DateTime started,string runner="CacheServer",string suffix="") {
            string folder=Path.Combine(root,runner,started.ToString("yyyyMMdd-HHmmss-fff",CultureInfo.InvariantCulture)+"_PID"+pid+"_T123"+suffix);
            Directory.CreateDirectory(folder); return Path.Combine(folder,"LOG_"+pid+"_selftest_0.csv");
        }
        static void TestLogSelection(string root) {
            DateTime began=DateTime.UtcNow; const int pid=12345;
            string fresh=NestedLog(root,pid,DateTime.Now); File.WriteAllText(fresh,">Server Start OK");
            string reused=NestedLog(root,pid,DateTime.Now.AddDays(-1)); File.WriteAllText(reused,">Server Start OK");
            string foreign=NestedLog(root,pid+1,DateTime.Now); File.WriteAllText(foreign,">Server Start OK");
            string wrongRunner=NestedLog(root,pid,DateTime.Now,"AgentServer"); File.WriteAllText(wrongRunner,">Server Start OK");
            string malformed=NestedLog(root,pid,DateTime.Now,"CacheServer","bad"); File.WriteAllText(malformed,">Server Start OK");
            string legacy=Path.Combine(root,"LOG_"+pid+"_legacy_0.csv"); File.WriteAllText(legacy,">Server Start OK");
            string foreignLegacy=Path.Combine(root,"LOG_"+(pid+1)+"_legacy_0.csv"); File.WriteAllText(foreignLegacy,">Server Start OK");
            var selected=CacheRun.CurrentLogs(root,pid,began).ToArray();
            Assert(selected.Length==2 && selected.Contains(fresh) && selected.Contains(legacy),"Log selection mixed PID/lifetime/runner");
            Pass("v2 and legacy logs selected; reused PID history, foreign PID, wrong runner and malformed directory excluded");
            Assert(!CacheRun.CurrentLogs(Path.Combine(root,"missing"),pid,began).Any(),"Missing log root accepted"); Pass("no-log root remains unready");
        }
        public static void Run(string path) {
            report=Path.GetFullPath(path); File.WriteAllText(report,"GSCacheControl selftests (isolated fake workers; no production server/SQL)\r\n",Encoding.UTF8);
            string root=Path.Combine(Path.GetTempPath(),"GS Cache ทดสอบ "+Guid.NewGuid().ToString("N")); Directory.CreateDirectory(root);
            File.AppendAllText(report,"Fixtures retained: "+root+Environment.NewLine);
            string selection=Path.Combine(root,"selection"); Directory.CreateDirectory(selection); TestLogSelection(selection);
            int p1=FreePort(),p2=FreePort(); while(p2==p1) p2=FreePort();
            var specs=new [] {new CacheSpec("Cache7105",6,p1),new CacheSpec("Cache7106",10,p2)};
            foreach(var spec in specs) {
                string folder=Path.Combine(root,spec.Name); Directory.CreateDirectory(Path.Combine(folder,"cfg")); Directory.CreateDirectory(Path.Combine(folder,@"Data\Glogic")); Directory.CreateDirectory(Path.Combine(folder,"log"));
                File.Copy(Application.ExecutablePath,Path.Combine(folder,"CacheServer.exe"));
                File.WriteAllText(Path.Combine(folder,"country.luc"),"fixture"); File.WriteAllText(Path.Combine(folder,"param.ini"),"fixture");
                File.WriteAllText(Path.Combine(folder,@"Data\Glogic\UseFeatures_gs.luc"),"fixture"); Config(Path.Combine(folder,@"cfg\CacheServer.xml"),spec.Type,spec.Port); spec.Prepare(root);
            }
            Assert(Native.RealDirectory("\""+root+"\"")==Native.RealDirectory(root),"Quoted path mismatch"); Pass("Thai/spaced/quoted paths and both valid roles");
            string cfg=Path.Combine(specs[0].Folder,@"cfg\CacheServer.xml");
            Config(cfg,10,p1); Reject(delegate {specs[0].Prepare(root);},"wrong role rejected");
            Config(cfg,6,p2); Reject(delegate {specs[0].Prepare(root);},"wrong service port rejected");
            File.WriteAllText(cfg,"<!DOCTYPE RAN_SERVER [<!ENTITY test SYSTEM 'file:///not-a-real-secret'>]><RAN_SERVER>&test;</RAN_SERVER>"); Reject(delegate {specs[0].Prepare(root);},"DTD / external entity rejected");
            File.WriteAllText(cfg,"<RAN_SERVER>"); Reject(delegate {specs[0].Prepare(root);},"malformed XML rejected"); Config(cfg,6,p1);
            string data=Path.Combine(specs[0].Folder,@"Data\Glogic\UseFeatures_gs.luc"); File.Move(data,data+".fixture-backup"); Reject(delegate {specs[0].Prepare(root);},"missing loose Lua rejected"); File.Move(data+".fixture-backup",data); specs[0].Prepare(root);
            Assert(!CacheSpec.HasProtocol(Path.Combine(specs[0].Folder,"param.ini")),"Old executable check"); Pass("unsupported worker marker rejected");
            string stale=Path.Combine(root,"stale-log-fixture.txt"); File.WriteAllText(stale,">Server Start OK\r\n"); long staleLength=new FileInfo(stale).Length; File.AppendAllText(stale,"fresh startup, not ready\r\n"); Assert(!CacheRun.ReadTail(stale,staleLength).Contains("Server Start OK"),"Stale log accepted"); Pass("previous log bytes excluded from readiness");
            var runs=specs.Select(s=>new CacheRun(s)).ToArray();
            try {
                runs[0].Start(" --test-worker --port "+p1+" --no-start --nested-log"); runs[1].Start(" --test-worker --port "+p2);
                Wait(delegate {return Native.Frame(runs[0].Process.Id)!=IntPtr.Zero && Native.Frame(runs[1].Process.Id)!=IntPtr.Zero && Native.Listeners().ContainsKey(p1) && Native.Listeners().ContainsKey(p2);},"Fake workers did not initialize");
                var listeners=Native.Listeners(); Assert(listeners[p1].Contains(runs[0].Process.Id) && listeners[p2].Contains(runs[1].Process.Id),"PID/port association wrong"); Pass("IPv4 listener ownership matches worker PIDs");
                runs[0].Poll(listeners); Assert(!runs[0].Ready,"Port alone incorrectly ready"); Pass("port alone is not readiness");
                int firstPid=runs[0].Process.Id; runs[0].Start(""); Assert(firstPid==runs[0].Process.Id,"Double start created another worker"); Pass("double start idempotent");
                var duplicate=new CacheRun(specs[0]); Reject(delegate {duplicate.CheckCanStart(Native.Listeners());},"occupied port / duplicate worker rejected");
                string stalePid=NestedLog(specs[0].Log,firstPid,DateTime.Now.AddDays(-1)); File.WriteAllText(stalePid,"[INFO ] >Server Start OK\r\n");
                string otherPid=NestedLog(specs[0].Log,runs[1].Process.Id,DateTime.Now); File.WriteAllText(otherPid,"[INFO ] >Server Start OK\r\n");
                runs[0].Poll(Native.Listeners()); Assert(!runs[0].Ready,"Old or foreign ready log accepted"); Pass("old lifetime and other worker cannot make listening worker ready");
                string log=CacheRun.CurrentLogs(specs[0].Log,firstPid,runs[0].Began).Single(); File.AppendAllText(log,"[INFO ] >Server Start OK\r\n"+new string('x',140000));
                string rotated=Path.Combine(Path.GetDirectoryName(log),"LOG_"+firstPid+"_selftest_1.csv"); File.WriteAllText(rotated,"[INFO ] rotated without startup\r\n");
                Wait(delegate {var table=Native.Listeners(); foreach(var run in runs) run.Poll(table); return runs.All(r=>r.Ready);},"Readiness not detected"); Pass("mixed v2/legacy workers ready; startup retained across rotation and long tail");
                var wrongOwner=Native.Listeners(); wrongOwner[specs[0].Port]=new System.Collections.Generic.HashSet<int>(new [] {runs[1].Process.Id});
                runs[0].Poll(wrongOwner); Assert(!runs[0].Ready,"Ready log accepted with foreign listener PID"); Pass("ready log still requires the same PID to own the port");
                runs[0].Poll(Native.Listeners()); Assert(runs[0].Ready,"Matching owner did not restore readiness");
                File.AppendAllText(log,"[ERROR] fixture warning\r\n"); runs[0].Poll(Native.Listeners()); Assert(runs[0].LastError.Contains("fixture warning"),"Log error lost"); Pass("latest log error surfaced");
                Assert(Native.SupportsControl(Native.Frame(firstPid)),"Protocol query missing"); Pass("hidden worker protocol handshake");
                Native.PostMessage(Native.Frame(firstPid),Native.Stop,IntPtr.Zero,IntPtr.Zero); Thread.Sleep(150); Assert(runs[0].Alive,"Wrong magic stopped worker"); Pass("stop request requires correct protocol magic");
                foreach(var run in runs) run.Stop(); Wait(delegate {return runs.All(r=>!r.Alive);},"Safe shutdown failed");
                foreach(var run in runs) run.Poll(Native.Listeners()); Assert(runs.All(r=>!r.Ready && r.State=="หยุดแล้ว"),"Shutdown status wrong"); Pass("both workers stop gracefully without Kill");
                runs[0].Start(" --test-worker --port "+p1+" --no-port --nested-log"); Wait(delegate {return Native.Frame(runs[0].Process.Id)!=IntPtr.Zero;},"Log-only worker absent");
                runs[0].Poll(Native.Listeners()); Assert(!runs[0].Ready,"Log alone incorrectly ready"); Pass("log alone is not readiness");
                Reject(delegate {new CacheRun(specs[0]).CheckCanStart(Native.Listeners());},"duplicate process without listening port rejected");
                Native.PostMessage(Native.Frame(runs[0].Process.Id),Native.Stop,new IntPtr(Native.Magic),IntPtr.Zero); Wait(delegate {return !runs[0].Alive;},"Unexpected-exit fixture did not exit");
                runs[0].Poll(Native.Listeners()); Assert(!runs[0].Ready && runs[0].State.Contains("exit"),"Unexpected exit not reported"); Pass("unexpected exit not marked ready");
                runs[0].Start(" --test-worker --port "+p1+" --no-start"); Wait(delegate {return Native.Listeners().ContainsKey(p1);},"Legacy restart fixture absent");
                runs[0].Poll(Native.Listeners()); Assert(!runs[0].Ready,"Restart carried startup state from previous run"); Pass("restart clears prior readiness and supports legacy no-start workers");
                string restartLog=CacheRun.CurrentLogs(specs[0].Log,runs[0].Process.Id,runs[0].Began).Single(); File.AppendAllText(restartLog,"[INFO ] >Server Start OK\r\n");
                Wait(delegate {runs[0].Poll(Native.Listeners());return runs[0].Ready;},"Legacy startup not detected"); Pass("legacy startup still detected after v2 restart");
                runs[0].Stop(); Wait(delegate {return !runs[0].Alive;},"Final fixture did not stop");
                using(var listener=new TcpListenerScope(AddressFamily.InterNetworkV6)) {var table=Native.Listeners(); Assert(table.ContainsKey(listener.Port) && table[listener.Port].Contains(Process.GetCurrentProcess().Id),"IPv6 ownership wrong");} Pass("IPv6 listener ownership");
                Pass("ALL TESTS COMPLETE");
            } finally {
                foreach(var run in runs) if(run.Alive) try {run.Stop();} catch {}
                foreach(var run in runs) if(run.Alive) run.Process.WaitForExit(2000);
                // Fixtures are retained; no recursive deletion or production process termination.
            }
        }
        sealed class TcpListenerScope : IDisposable {
            readonly TcpListener listener; public readonly int Port;
            public TcpListenerScope(AddressFamily family) {listener=new TcpListener(family==AddressFamily.InterNetworkV6 ? IPAddress.IPv6Loopback : IPAddress.Loopback,0); listener.Start(); Port=((IPEndPoint)listener.LocalEndpoint).Port;}
            public void Dispose() {listener.Stop();}
        }
        public static void Worker(string[] args) {int i=Array.IndexOf(args,"--port"); int port=Int32.Parse(args[i+1]); Application.Run(new WorkerForm(port,args.Contains("--no-start"),args.Contains("--no-port"),args.Contains("--nested-log")));}
        sealed class WorkerForm : Form {
            readonly TcpListener listener; readonly string log; readonly System.Windows.Forms.Timer lifetime=new System.Windows.Forms.Timer();
            public WorkerForm(int port,bool noStart,bool noPort,bool nested) {
                Text="CacheServer fixture"; ShowInTaskbar=false; IntPtr window=Handle;
                string folder=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"log"); Directory.CreateDirectory(folder);
                log=nested ? NestedLog(folder,Process.GetCurrentProcess().Id,DateTime.Now) : Path.Combine(folder,"LOG_"+Process.GetCurrentProcess().Id+"_selftest.csv");
                File.WriteAllText(log,"[INFO ] fixture initialized\r\n"+(noStart ? "" : "[INFO ] >Server Start OK\r\n"));
                if(!noPort) {listener=new TcpListener(IPAddress.Loopback,port); listener.Start();}
                lifetime.Interval=30000; lifetime.Tick+=delegate {CloseWorker();}; lifetime.Start();
            }
            protected override void SetVisibleCore(bool value) {base.SetVisibleCore(false);}
            protected override void WndProc(ref Message message) {
                if(message.Msg==Native.Query && message.WParam==new IntPtr(Native.Magic)) {message.Result=new IntPtr(Native.Magic); return;}
                if(message.Msg==Native.Stop) {if(message.WParam==new IntPtr(Native.Magic)) CloseWorker(); return;}
                base.WndProc(ref message);
            }
            void CloseWorker() {lifetime.Stop(); if(listener!=null) listener.Stop(); File.AppendAllText(log,"[INFO ] Server Stop OK\r\n"); Close(); Application.ExitThread();}
        }
    }
}
