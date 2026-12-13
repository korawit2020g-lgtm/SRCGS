using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;
using System.Xml;

namespace GSCacheControl {
    static class Native {
        public const int Stop=0x8000+710, Query=0x8000+711, Magic=0x47534331;
        public delegate bool WindowVisitor(IntPtr window, IntPtr parameter);
        [DllImport("user32.dll")] public static extern bool EnumWindows(WindowVisitor visit, IntPtr parameter);
        [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr window, out uint pid);
        [DllImport("user32.dll",CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr window,StringBuilder text,int count);
        [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr window,int command);
        [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr window);
        [DllImport("user32.dll",SetLastError=true)] public static extern bool PostMessage(IntPtr window,int message,IntPtr wparam,IntPtr lparam);
        [DllImport("user32.dll",SetLastError=true)] static extern IntPtr SendMessageTimeout(IntPtr window,int message,IntPtr wparam,IntPtr lparam,uint flags,uint timeout,out IntPtr result);
        [DllImport("iphlpapi.dll")] static extern uint GetExtendedTcpTable(IntPtr buffer,ref int size,bool order,int family,int tableClass,uint reserved);
        [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr CreateFile(string path,uint access,uint share,IntPtr security,uint mode,uint flags,IntPtr template);
        [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern uint GetFinalPathNameByHandle(IntPtr handle,StringBuilder path,uint count,uint flags);
        [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr handle);
        public static string RealDirectory(string path) {
            string full=Path.GetFullPath(path.Trim().Trim('"'));
            if(!Directory.Exists(full)) throw new IOException("ไม่พบโฟลเดอร์: "+full);
            IntPtr handle=CreateFile(full,0,7,IntPtr.Zero,3,0x02000000,IntPtr.Zero);
            if(handle==new IntPtr(-1)) throw new Win32Exception(Marshal.GetLastWin32Error());
            try {
                var output=new StringBuilder(32768);
                uint n=GetFinalPathNameByHandle(handle,output,(uint)output.Capacity,0);
                if(n==0 || n>=output.Capacity) throw new IOException("ตรวจพาธจริงไม่สำเร็จ");
                string result=output.ToString();
                if(result.StartsWith(@"\\?\UNC\")) result=@"\\"+result.Substring(8);
                else if(result.StartsWith(@"\\?\")) result=result.Substring(4);
                return result.TrimEnd('\\');
            } finally {CloseHandle(handle);}
        }
        public static IntPtr Frame(int pid) {
            IntPtr found=IntPtr.Zero;
            EnumWindows(delegate(IntPtr window,IntPtr ignored) {
                uint owner; GetWindowThreadProcessId(window,out owner); if(owner!=pid) return true;
                var title=new StringBuilder(512); GetWindowText(window,title,title.Capacity);
                if(title.ToString().IndexOf("CacheServer",StringComparison.OrdinalIgnoreCase)>=0) {found=window; return false;}
                return true;
            },IntPtr.Zero);
            return found;
        }
        public static bool SupportsControl(IntPtr frame) {
            if(frame==IntPtr.Zero) return false; IntPtr result;
            return SendMessageTimeout(frame,Query,new IntPtr(Magic),IntPtr.Zero,2,250,out result)!=IntPtr.Zero && result.ToInt64()==Magic;
        }
        public static Dictionary<int,HashSet<int>> Listeners() {
            var result=new Dictionary<int,HashSet<int>>();
            foreach(int family in new [] {2,23}) {
                int size=0; uint error=GetExtendedTcpTable(IntPtr.Zero,ref size,false,family,3,0);
                if(error!=0 && error!=122) throw new Win32Exception((int)error);
                if(size<4) continue; IntPtr buffer=Marshal.AllocHGlobal(size);
                try {
                    error=GetExtendedTcpTable(buffer,ref size,false,family,3,0);
                    if(error!=0) throw new Win32Exception((int)error);
                    int count=Marshal.ReadInt32(buffer),stride=family==2 ? 24 : 56;
                    if(count<0 || 4L+count*stride>size) throw new IOException("Invalid TCP table");
                    for(int i=0;i<count;i++) {
                        IntPtr row=IntPtr.Add(buffer,4+i*stride); int raw=Marshal.ReadInt32(row,family==2 ? 8 : 20);
                        int port=((raw&255)<<8)|((raw>>8)&255),pid=Marshal.ReadInt32(row,family==2 ? 20 : 52);
                        if(!result.ContainsKey(port)) result[port]=new HashSet<int>(); result[port].Add(pid);
                    }
                } finally {Marshal.FreeHGlobal(buffer);}
            }
            return result;
        }
    }
    sealed class CacheSpec {
        public readonly string Name,DefaultConfigFile; public readonly int Type,Port;
        public string Folder,Exe,Log,ConfigFile,ConfigPath,SessionAddress; public int SessionPort; public bool SingleFolderMode;
        public CacheSpec(string name,int type,int port,string defaultConfigFile="CacheServer.xml") {Name=name; Type=type; Port=port; DefaultConfigFile=defaultConfigFile;}
        public void Prepare(string root) {
            string canonicalRoot=Native.RealDirectory(root);
            string singleConfig=Path.Combine(canonicalRoot,"cfg",DefaultConfigFile);
            string singleExe=Path.Combine(canonicalRoot,"CacheServer.exe");
            if(File.Exists(singleExe) && File.Exists(singleConfig)) {
                SingleFolderMode=true; Folder=canonicalRoot; Exe=singleExe; Log=Path.Combine(Folder,"log");
                ConfigFile=DefaultConfigFile; ConfigPath=singleConfig;
            } else {
                SingleFolderMode=false; Folder=Native.RealDirectory(Path.Combine(canonicalRoot,Name)); Exe=Path.Combine(Folder,"CacheServer.exe"); Log=Path.Combine(Folder,"log");
                ConfigFile="CacheServer.xml"; ConfigPath=Path.Combine(Folder,@"cfg\CacheServer.xml");
            }
            foreach(string relative in new [] {"CacheServer.exe","country.luc","param.ini",@"Data\Glogic\UseFeatures_gs.luc"})
                if(!File.Exists(Path.Combine(Folder,relative))) throw new IOException(Name+" ขาดไฟล์ "+relative+" ใน "+Folder);
            if(!File.Exists(ConfigPath)) throw new IOException(Name+" ขาดไฟล์ config: "+ConfigPath);
            if(!HasProtocol(Exe)) throw new IOException(Name+": ต้องใช้ CacheServer.exe รุ่น CacheControl ที่แนบมาด้วย");
            var settings=new XmlReaderSettings {DtdProcessing=DtdProcessing.Prohibit,XmlResolver=null};
            var doc=new XmlDocument {XmlResolver=null};
            using(var reader=XmlReader.Create(ConfigPath,settings)) doc.Load(reader);
            if(ReadInt(doc,"SERVER_TYPE")!=Type || ReadInt(doc,"SERVICE_PORT")!=Port)
                throw new IOException(Name+": SERVER_TYPE / SERVICE_PORT ใน "+ConfigFile+" ไม่ตรงกับหน้าที่ของ Cache (ต้องการ Type="+Type+", Port="+Port+")");
            XmlNodeList sessions=doc.SelectNodes("/RAN_SERVER/SESSION_SERVER");
            if(sessions.Count!=1) throw new IOException(Name+": ไม่พบ SESSION_SERVER ที่ถูกต้อง");
            XmlNode session=sessions[0];
            if(session.Attributes["IP"]==null || session.Attributes["PORT"]==null) throw new IOException(Name+": SESSION_SERVER ต้องมี IP และ PORT");
            SessionAddress=session.Attributes["IP"].Value.Trim(); IPAddress address; int port;
            if(!IPAddress.TryParse(SessionAddress,out address) || !Int32.TryParse(session.Attributes["PORT"].Value,out port) || port<1 || port>65535)
                throw new IOException(Name+": SESSION_SERVER IP/PORT ไม่ถูกต้อง");
            SessionPort=port;
        }
        static int ReadInt(XmlDocument doc,string field) {
            XmlNodeList nodes=doc.SelectNodes("/RAN_SERVER/"+field); int value;
            if(nodes.Count!=1 || !Int32.TryParse(nodes[0].InnerText.Trim(),out value)) throw new IOException("config field ไม่ถูกต้อง: "+field);
            return value;
        }
        public static bool HasProtocol(string file) {
            byte[][] signatures={Encoding.ASCII.GetBytes("GS_CACHE_CONTROL_V1"),Encoding.Unicode.GetBytes("GS_CACHE_CONTROL_V1")};
            using(var stream=File.OpenRead(file)) {
                byte[] data=new byte[65536+64]; int carry=0,read;
                while((read=stream.Read(data,carry,65536))>0) {
                    int length=carry+read;
                    foreach(var signature in signatures) for(int i=0;i<=length-signature.Length;i++) {
                        int j=0; while(j<signature.Length && data[i+j]==signature[j]) j++;
                        if(j==signature.Length) return true;
                    }
                    carry=Math.Min(64,length); Array.Copy(data,length-carry,data,0,carry);
                }
            }
            return false;
        }
    }
    sealed class CacheRun {
        public readonly CacheSpec Spec; public Process Process; public bool Stopping,Ready; bool sawStart;
        readonly Dictionary<string,long> logBaseline=new Dictionary<string,long>(StringComparer.OrdinalIgnoreCase);
        public DateTime Began; public string State="ยังไม่ได้เปิด",LastLog="",LastError="";
        public CacheRun(CacheSpec spec) {Spec=spec;}
        public bool Alive {get {try {return Process!=null && !Process.HasExited;} catch {return false;}}}
        public void CheckCanStart(Dictionary<int,HashSet<int>> listeners) {
            if(Alive) return;
            if(listeners.ContainsKey(Spec.Port)) throw new IOException("พอร์ต "+Spec.Port+" ถูกใช้งานอยู่ (PID "+String.Join(",",listeners[Spec.Port])+") — ไม่เปิดซ้ำ");
            if(!Spec.SingleFolderMode) {
                foreach(var candidate in Process.GetProcessesByName("CacheServer")) {
                    try {
                        string folder=Native.RealDirectory(Path.GetDirectoryName(candidate.MainModule.FileName));
                        if(String.Equals(folder,Spec.Folder,StringComparison.OrdinalIgnoreCase)) throw new IOException(Spec.Name+" เปิดอยู่แล้ว PID "+candidate.Id+" — หยุดตัวเดิมก่อนใช้ตัวควบคุม");
                    } catch(Win32Exception) {throw new IOException("ตรวจ Cache ที่เปิดอยู่ไม่ได้ กรุณาใช้สิทธิ์เดียวกันหรือ Run as administrator");}
                    finally {candidate.Dispose();}
                }
            }
        }
        public void Start(string extraArguments) {
            if(Alive) return; CheckCanStart(Native.Listeners());
            Began=DateTime.UtcNow; Ready=false; sawStart=false; Stopping=false; LastError=""; LastLog="";
            logBaseline.Clear();
            if(Directory.Exists(Spec.Log)) foreach(string file in Directory.GetFiles(Spec.Log,"LOG_*.csv")) logBaseline[file]=new FileInfo(file).Length;
            if(Process!=null) Process.Dispose();
            string cfgArg=Spec.SingleFolderMode ? " -cfg "+Spec.ConfigFile : "";
            var psi=new ProcessStartInfo(Spec.Exe,"start cachecontrol"+cfgArg+extraArguments) {WorkingDirectory=Spec.Folder,UseShellExecute=false,CreateNoWindow=true,WindowStyle=ProcessWindowStyle.Hidden};
            if(Spec.SingleFolderMode) psi.EnvironmentVariables["GS_CACHE_CONFIG_FILE"]=Spec.ConfigFile;
            Process=Process.Start(psi);
            State="กำลังเริ่มบริการ...";
        }
        public void Poll(Dictionary<int,HashSet<int>> listeners) {
            if(Process==null) return;
            if(!Alive) {State=Stopping ? "หยุดแล้ว" : "โปรแกรมปิด (exit "+Process.ExitCode+")"; Ready=false; return;}
            if(Stopping) {State="กำลังหยุดอย่างปลอดภัย..."; Ready=false; return;}
            if(Directory.Exists(Spec.Log)) {
                foreach(string file in CurrentLogs(Spec.Log,Process.Id,Began).OrderBy(File.GetLastWriteTimeUtc)) {
                    try {
                        long baseline; logBaseline.TryGetValue(file,out baseline);
                        string tail=ReadTail(file,baseline); LastLog=file;
                        var errors=tail.Split('\n').Where(line=>line.Contains("[ERROR]")).ToArray();
                        if(errors.Length>0) LastError=errors[errors.Length-1].Trim();
                        // Check every current-run slot, not just the newest rotation.
                        if(tail.Contains(">Server Start OK") || (!sawStart && baseline==0 && ReadPrefix(file).Contains(">Server Start OK"))) sawStart=true;
                    } catch(FileNotFoundException) { /* Rotation raced the poll; retry next tick. */ }
                      catch(DirectoryNotFoundException) { /* A run directory disappeared. */ }
                }
            }
            bool listening=listeners.ContainsKey(Spec.Port) && listeners[Spec.Port].Contains(Process.Id);
            Ready=listening && sawStart;
            State=Ready ? (LastError=="" ? "พร้อมใช้งาน" : "พร้อมใช้งาน (มี ERROR ใน log)") : (DateTime.UtcNow-Began).TotalSeconds>120 ? "ยังไม่พร้อม — ตรวจ log / รายละเอียด" : "กำลังเริ่ม — ยังไม่พร้อม";
        }
        public static IEnumerable<string> CurrentLogs(string root,int pid,DateTime began) {
            if(!Directory.Exists(root)) return new string[0];
            string pattern="LOG_"+pid+"_*.csv";
            var files=new List<string>(Directory.GetFiles(root,pattern)); // Legacy flat layout.
            string runner=Path.Combine(root,"CacheServer");
            if(Directory.Exists(runner)) {
                foreach(string directory in Directory.GetDirectories(runner,"*_PID"+pid+"_T*")) {
                    var match=Regex.Match(Path.GetFileName(directory),@"\A(?<time>\d{8}-\d{6}-\d{3})_PID(?<pid>\d+)_T\d+\z");
                    DateTime started; int owner;
                    if(!match.Success || !Int32.TryParse(match.Groups["pid"].Value,out owner) || owner!=pid ||
                        !DateTime.TryParseExact(match.Groups["time"].Value,"yyyyMMdd-HHmmss-fff",CultureInfo.InvariantCulture,
                            DateTimeStyles.AssumeLocal,out started) || started.ToUniversalTime()<began.AddSeconds(-2)) continue;
                    // Exact runner / PID / process-lifetime directory; never recursively mix histories.
                    files.AddRange(Directory.GetFiles(directory,pattern));
                }
            }
            return files.Where(file=>File.GetLastWriteTimeUtc(file)>=began.AddSeconds(-2)).ToArray();
        }
        static string ReadPrefix(string file) {
            using(var stream=new FileStream(file,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)) {
                byte[] data=new byte[65536]; int length=stream.Read(data,0,data.Length);
                return Encoding.UTF8.GetString(data,0,length);
            }
        }
        public static string ReadTail(string file,long minimumOffset=0) {
            using(var stream=new FileStream(file,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)) {
                if(stream.Length<minimumOffset) minimumOffset=0; // Truncated/recreated log.
                stream.Seek(Math.Max(minimumOffset,stream.Length-131072),SeekOrigin.Begin);
                using(var reader=new StreamReader(stream,Encoding.UTF8,true)) return reader.ReadToEnd();
            }
        }
        public void Stop() {
            if(!Alive || Stopping) return; IntPtr frame=Native.Frame(Process.Id);
            if(!Native.SupportsControl(frame)) throw new IOException(Spec.Name+": ยังรับคำสั่งหยุดไม่ได้ เปิดรายละเอียดและตรวจหน้าต่าง Cache (ไม่มีการบังคับปิด)");
            if(!Native.PostMessage(frame,Native.Stop,new IntPtr(Native.Magic),IntPtr.Zero)) throw new Win32Exception(Marshal.GetLastWin32Error());
            Stopping=true; Ready=false; State="กำลังหยุดอย่างปลอดภัย...";
        }
        public void Details() {if(!Alive) return; IntPtr frame=Native.Frame(Process.Id); if(frame!=IntPtr.Zero) {Native.ShowWindow(frame,5); Native.SetForegroundWindow(frame);}}
    }
    sealed class ControlForm : Form {
        readonly TextBox root=new TextBox(),events=new TextBox(); readonly Label summary=new Label();
        readonly Button start=new Button(),stop=new Button(),browse=new Button();
        readonly CacheRun[] runs={new CacheRun(new CacheSpec("Cache7105",6,7105,"CacheServer.xml")),new CacheRun(new CacheSpec("Cache7106",10,7106,"CacheServer_7106.xml"))};
        readonly Label[] statuses={new Label(),new Label()}; readonly System.Windows.Forms.Timer timer=new System.Windows.Forms.Timer();
        Mutex rootMutex; string leasedRoot;
        public ControlForm() {
            Text="GS Cache Control — 7105 + 7106 (Log v2)"; Font=new Font("Tahoma",10); MinimumSize=new Size(760,530); Size=new Size(870,610); StartPosition=FormStartPosition.CenterScreen;
            var grid=new TableLayoutPanel {Dock=DockStyle.Fill,Padding=new Padding(16),ColumnCount=1,RowCount=6};
            foreach(int h in new [] {38,44,126,46,42}) grid.RowStyles.Add(new RowStyle(SizeType.Absolute,h)); grid.RowStyles.Add(new RowStyle(SizeType.Percent,100)); Controls.Add(grid);
            grid.Controls.Add(new Label {Text="ควบคุม Cache ทั้งสองจากหน้าต่างเดียว",Font=new Font("Tahoma",14,FontStyle.Bold),Dock=DockStyle.Fill},0,0);
            var paths=new TableLayoutPanel {Dock=DockStyle.Fill,ColumnCount=3}; paths.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,105)); paths.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100)); paths.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,95));
            paths.Controls.Add(new Label {Text="Server folder",Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft},0,0); root.Dock=DockStyle.Fill; paths.Controls.Add(root,1,0);
            browse.Text="เลือก..."; browse.Dock=DockStyle.Fill; browse.Click+=delegate {using(var dialog=new FolderBrowserDialog()) {dialog.Description="เลือกโฟลเดอร์แม่ที่มี Cache7105 และ Cache7106"; dialog.SelectedPath=root.Text; if(dialog.ShowDialog(this)==DialogResult.OK) root.Text=dialog.SelectedPath;}}; paths.Controls.Add(browse,2,0); grid.Controls.Add(paths,0,1);
            var rows=new TableLayoutPanel {Dock=DockStyle.Fill,ColumnCount=4,RowCount=2}; rows.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,172)); rows.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100)); rows.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,105)); rows.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,90));
            for(int i=0;i<2;i++) {int index=i; rows.RowStyles.Add(new RowStyle(SizeType.Percent,50)); rows.Controls.Add(new Label {Text=runs[i].Spec.Name+"\r\n"+(i==0 ? "Cache ปกติ" : "Integration Cache"),Dock=DockStyle.Fill,TextAlign=ContentAlignment.MiddleLeft},0,i); statuses[i].Dock=DockStyle.Fill; statuses[i].TextAlign=ContentAlignment.MiddleLeft; rows.Controls.Add(statuses[i],1,i);
                var details=new Button {Text="รายละเอียด",Dock=DockStyle.Fill}; details.Click+=delegate {runs[index].Details();}; rows.Controls.Add(details,2,i);
                var logs=new Button {Text="เปิด log",Dock=DockStyle.Fill}; logs.Click+=delegate {try {string folder=runs[index].Spec.Log ?? Path.Combine(root.Text,runs[index].Spec.Name,"log"); if(Directory.Exists(folder)) Process.Start(new ProcessStartInfo("explorer.exe","\""+folder+"\""){UseShellExecute=true}); else MessageBox.Show(this,"ยังไม่มีโฟลเดอร์ log");} catch(Exception ex) {Notice(ex.Message);}}; rows.Controls.Add(logs,3,i);
            } grid.Controls.Add(rows,0,2);
            var commands=new FlowLayoutPanel {Dock=DockStyle.Fill}; start.Text="เปิด Cache ทั้งคู่"; start.Size=new Size(180,34); start.Click+=delegate {StartBoth();}; stop.Text="หยุด Cache ทั้งคู่"; stop.Size=new Size(180,34); stop.Click+=delegate {if(MessageBox.Show(this,"หยุด Cache ทั้งคู่? การเชื่อมต่อของ Field/Agent จะได้รับผลกระทบ\nจะรอ cleanup ตามปกติ ไม่บังคับปิด",Text,MessageBoxButtons.YesNo,MessageBoxIcon.Warning)==DialogResult.Yes) StopBoth();}; commands.Controls.Add(start); commands.Controls.Add(stop); grid.Controls.Add(commands,0,3);
            summary.Dock=DockStyle.Fill; summary.TextAlign=ContentAlignment.MiddleLeft; grid.Controls.Add(summary,0,4); events.Multiline=true; events.ReadOnly=true; events.ScrollBars=ScrollBars.Vertical; events.Dock=DockStyle.Fill; events.BackColor=Color.White; grid.Controls.Add(events,0,5);
            string local=AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
            root.Text=(File.Exists(Path.Combine(local,"CacheServer.exe")) || Directory.Exists(Path.Combine(local,"Cache7105"))) ? local : @"C:\Ranrebirth-reborn";
            string prefs=Preferences(); if(File.Exists(prefs)) try {root.Text=File.ReadAllText(prefs,Encoding.UTF8).Trim();} catch {}
            timer.Interval=1000; timer.Tick+=delegate {RefreshState();}; timer.Start(); FormClosing+=OnClosing;
            Notice("เปิด SessionServer ให้พร้อมก่อน แล้วกดเปิด Cache ทั้งคู่\r\nเครื่องมือนี้ไม่แก้ config / SQL / ข้อมูลเกม และไม่เริ่มบริการจนกดเปิด"); RefreshState();
        }
        static string Preferences() {return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"GSCacheControl","server-root.txt");}
        void Notice(string text) {events.AppendText("["+DateTime.Now.ToString("HH:mm:ss")+"] "+text+Environment.NewLine);}
        void AcquireRoot(string path) {
            if(leasedRoot!=null) {if(!String.Equals(path,leasedRoot,StringComparison.OrdinalIgnoreCase)) throw new IOException("ยังมีงานของ root เดิม กรุณาหยุด Cache ก่อนเปลี่ยนพาธ"); return;}
            string key; using(var hash=SHA256.Create()) key=BitConverter.ToString(hash.ComputeHash(Encoding.UTF8.GetBytes(path.ToUpperInvariant()))).Replace("-","");
            bool created; var mutex=new Mutex(true,@"Local\GSCacheControl-"+key,out created);
            if(!created) {mutex.Dispose(); throw new IOException("มี CacheControl ของโฟลเดอร์นี้เปิดอยู่แล้ว");} rootMutex=mutex; leasedRoot=path;
        }
        void StartBoth() {
            try {
                string canonical=Native.RealDirectory(root.Text); foreach(var run in runs) run.Spec.Prepare(canonical);
                if(String.Equals(runs[0].Spec.ConfigPath,runs[1].Spec.ConfigPath,StringComparison.OrdinalIgnoreCase)) throw new IOException("Cache ทั้งสองชี้ไปไฟล์ config เดียวกัน — ต้องแยก CacheServer.xml และ CacheServer_7106.xml");
                var listeners=Native.Listeners(); foreach(var run in runs) run.CheckCanStart(listeners);
                AcquireRoot(canonical); root.Text=canonical; string prefs=Preferences(); Directory.CreateDirectory(Path.GetDirectoryName(prefs)); File.WriteAllText(prefs,canonical,Encoding.UTF8);
                foreach(var run in runs) {if(run.Alive) continue; run.Start(""); Notice(run.Spec.Name+" เริ่ม PID "+run.Process.Id+" — รอพอร์ตและ Server Start OK");}
            } catch(Exception ex) {Notice(ex.Message); MessageBox.Show(this,ex.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Warning);} RefreshState();
        }
        void StopBoth() {foreach(var run in runs) try {run.Stop();} catch(Exception ex) {Notice(ex.Message); run.Details();} RefreshState();}
        void RefreshState() {
            try {var listeners=Native.Listeners(); foreach(var run in runs) run.Poll(listeners);} catch(Exception ex) {summary.Text="ตรวจสถานะไม่ได้: "+ex.Message; summary.ForeColor=Color.DarkRed; for(int i=0;i<2;i++) {runs[i].Ready=false; statuses[i].Text="ตรวจสถานะไม่ได้"; statuses[i].ForeColor=Color.DarkRed;} return;}
            for(int i=0;i<2;i++) {statuses[i].Text=runs[i].State+(runs[i].Alive ? "  PID "+runs[i].Process.Id : ""); statuses[i].ForeColor=runs[i].Ready ? Color.DarkGreen : Color.DarkSlateGray; statuses[i].AccessibleDescription=runs[i].LastError;}
            bool alive=runs.Any(r=>r.Alive); root.ReadOnly=alive; browse.Enabled=!alive; stop.Enabled=alive; start.Enabled=!runs.Any(r=>r.Stopping && r.Alive);
            if(runs.All(r=>r.Ready)) {summary.Text="พร้อมทั้งสอง Cache — เปิด FieldServer ได้"; summary.ForeColor=Color.DarkGreen;}
            else {summary.Text="ยังไม่พร้อมทั้งคู่ — อย่าเพิ่งเปิด FieldServer"; summary.ForeColor=Color.DarkRed;}
            foreach(var run in runs) if(run.LastError!="" && !events.Text.Contains(run.LastError)) Notice(run.Spec.Name+" log: "+run.LastError);
            if(!alive && rootMutex!=null) {rootMutex.ReleaseMutex(); rootMutex.Dispose(); rootMutex=null; leasedRoot=null;}
        }
        void OnClosing(object sender,FormClosingEventArgs e) {
            if(!runs.Any(r=>r.Alive)) {timer.Stop(); return;}
            DialogResult choice=MessageBox.Show(this,"Cache ยังเปิดอยู่\nYes = ขอหยุดทั้งคู่และคงหน้าต่างไว้จนหยุดเสร็จ\nNo = ปิดเฉพาะตัวควบคุม และแสดงหน้าต่าง Cache ให้ใช้งานต่อ\nCancel = กลับ",Text,MessageBoxButtons.YesNoCancel,MessageBoxIcon.Warning);
            if(choice==DialogResult.Cancel) {e.Cancel=true; return;}
            if(choice==DialogResult.Yes) {e.Cancel=true; StopBoth(); return;}
            foreach(var run in runs) run.Details(); timer.Stop(); if(rootMutex!=null) {rootMutex.ReleaseMutex(); rootMutex.Dispose(); rootMutex=null;}
        }
    }
    static class Program {
        public const string ProtocolMarker="GS_CACHE_CONTROL_V1";
        public const string LogLayoutMarker="GS_CACHE_LOG_LAYOUT_V2";
        [STAThread] static void Main(string[] args) {
            Application.EnableVisualStyles(); Application.SetCompatibleTextRenderingDefault(false);
            if(args.Contains("--test-worker")) {SelfTests.Worker(args); return;}
            if(args.Length>0 && args[0]=="--selftest") {try {SelfTests.Run(args[1]); Environment.ExitCode=0;} catch(Exception ex) {File.AppendAllText(args[1],ex.ToString()); Environment.ExitCode=1;} return;}
            if(args.Length>1 && (args[0]=="--preview" || args[0]=="--preview-min")) {using(var form=new ControlForm()) {if(args[0]=="--preview-min") form.Size=form.MinimumSize; form.ShowInTaskbar=false; form.Opacity=0; form.Show(); Application.DoEvents(); using(var bitmap=new Bitmap(form.Width,form.Height)) {form.DrawToBitmap(bitmap,new Rectangle(0,0,form.Width,form.Height)); bitmap.Save(args[1]);} form.Close();} return;}
            Application.Run(new ControlForm());
        }
    }
}
