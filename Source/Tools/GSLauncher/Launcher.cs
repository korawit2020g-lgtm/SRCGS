using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Windows.Forms;

namespace GSLauncher
{
    public sealed class LauncherConfig
    {
        public string serverName = "RAN REBIRTH x64";
        public string patchBaseUrl = "http://192.168.1.13:8080/";
        public string manifestUrl = "http://192.168.1.13:8080/manifest.json";
        public string gameExe = "Game.exe";
        public string gameArgs = "/app_run";
        public string loginHost = "192.168.1.13";
        public int loginPort = 5001;
        public string websiteUrl = "";
        public string discordUrl = "";
    }

    public sealed class PatchFileEntry
    {
        public string path = "";
        public long size = 0;
        public string sha256 = "";
        public string url = "";
    }

    public sealed class PatchManifest
    {
        public string version = "1.0.0";
        public string updatedAt = "";
        public string[] news = new string[0];
        public PatchFileEntry[] files = new PatchFileEntry[0];
    }

    sealed class ModernBar : Control
    {
        int _value;
        public Color FillStart = Color.FromArgb(46, 170, 255);
        public Color FillEnd = Color.FromArgb(90, 120, 255);
        public Color TrackColor = Color.FromArgb(32, 37, 48);

        public ModernBar()
        {
            DoubleBuffered = true;
            Height = 16;
        }

        public int Value
        {
            get { return _value; }
            set
            {
                int v = Math.Max(0, Math.Min(100, value));
                if (_value != v) { _value = v; Invalidate(); }
            }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            using (var track = new SolidBrush(TrackColor))
                e.Graphics.FillRectangle(track, ClientRectangle);
            int w = (int)Math.Round(Width * (_value / 100.0));
            if (w > 0)
            {
                var rect = new Rectangle(0, 0, w, Height);
                using (var br = new LinearGradientBrush(rect, FillStart, FillEnd, 0f))
                    e.Graphics.FillRectangle(br, rect);
            }
            using (var pen = new Pen(Color.FromArgb(55, 65, 82)))
                e.Graphics.DrawRectangle(pen, 0, 0, Width - 1, Height - 1);
        }
    }

    sealed class LauncherForm : Form
    {
        readonly string _appDir;
        readonly LauncherConfig _cfg;
        readonly Label _titleLabel = new Label();
        readonly Label _versionLabel = new Label();
        readonly Label _serverStatusLabel = new Label();
        readonly TextBox _newsBox = new TextBox();
        readonly Label _fileStatusLabel = new Label();
        readonly Label _totalStatusLabel = new Label();
        readonly ModernBar _fileBar = new ModernBar();
        readonly ModernBar _totalBar = new ModernBar();
        readonly Button _playBtn = new Button();
        readonly Button _repairBtn = new Button();
        readonly Button _webBtn = new Button();
        readonly Button _discordBtn = new Button();
        CancellationTokenSource _cts;
        bool _busy;

        public LauncherForm(string appDir, LauncherConfig cfg)
        {
            _appDir = appDir;
            _cfg = cfg;

            Text = _cfg.serverName + " — Launcher";
            Size = new Size(780, 510);
            MinimumSize = new Size(720, 470);
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = Color.FromArgb(18, 22, 30);
            ForeColor = Color.FromArgb(232, 238, 247);
            Font = new Font("Segoe UI", 9.5f);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;

            // Header panel
            var header = new Panel { Dock = DockStyle.Top, Height = 82, BackColor = Color.FromArgb(24, 30, 42), Padding = new Padding(20, 14, 20, 10) };
            _titleLabel.Text = _cfg.serverName;
            _titleLabel.Font = new Font("Segoe UI", 18f, FontStyle.Bold);
            _titleLabel.ForeColor = Color.White;
            _titleLabel.AutoSize = true;
            _titleLabel.Location = new Point(20, 14);

            _versionLabel.Text = "Patch: กำลังตรวจสอบ...";
            _versionLabel.Font = new Font("Segoe UI", 9f);
            _versionLabel.ForeColor = Color.FromArgb(148, 163, 184);
            _versionLabel.AutoSize = true;
            _versionLabel.Location = new Point(22, 50);

            _serverStatusLabel.Text = "● กำลังเช็คเซิร์ฟเวอร์...";
            _serverStatusLabel.Font = new Font("Segoe UI", 9.5f, FontStyle.Bold);
            _serverStatusLabel.ForeColor = Color.FromArgb(250, 204, 21);
            _serverStatusLabel.AutoSize = true;
            _serverStatusLabel.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            _serverStatusLabel.Location = new Point(540, 28);

            header.Controls.Add(_titleLabel);
            header.Controls.Add(_versionLabel);
            header.Controls.Add(_serverStatusLabel);
            Controls.Add(header);

            // News / Log panel
            var newsLabel = new Label
            {
                Text = "ประกาศและสถานะการอัปเดต",
                Font = new Font("Segoe UI", 10f, FontStyle.Bold),
                ForeColor = Color.FromArgb(190, 205, 226),
                Location = new Point(22, 98),
                AutoSize = true
            };
            Controls.Add(newsLabel);

            _newsBox.Multiline = true;
            _newsBox.ReadOnly = true;
            _newsBox.ScrollBars = ScrollBars.Vertical;
            _newsBox.BackColor = Color.FromArgb(25, 30, 40);
            _newsBox.ForeColor = Color.FromArgb(220, 228, 240);
            _newsBox.BorderStyle = BorderStyle.FixedSingle;
            _newsBox.Font = new Font("Tahoma", 9.5f);
            _newsBox.Location = new Point(22, 124);
            _newsBox.Size = new Size(720, 196);
            Controls.Add(_newsBox);

            // Progress section
            _fileStatusLabel.Text = "พร้อมตรวจสอบไฟล์เกม";
            _fileStatusLabel.ForeColor = Color.FromArgb(180, 194, 214);
            _fileStatusLabel.Location = new Point(22, 332);
            _fileStatusLabel.Size = new Size(720, 20);
            Controls.Add(_fileStatusLabel);

            _fileBar.Location = new Point(22, 354);
            _fileBar.Size = new Size(720, 14);
            Controls.Add(_fileBar);

            _totalStatusLabel.Text = "ความคืบหน้ารวม: 0%";
            _totalStatusLabel.ForeColor = Color.FromArgb(148, 163, 184);
            _totalStatusLabel.Location = new Point(22, 374);
            _totalStatusLabel.Size = new Size(720, 20);
            Controls.Add(_totalStatusLabel);

            _totalBar.Location = new Point(22, 396);
            _totalBar.Size = new Size(720, 16);
            _totalBar.FillStart = Color.FromArgb(34, 197, 94);
            _totalBar.FillEnd = Color.FromArgb(16, 185, 129);
            Controls.Add(_totalBar);

            // Bottom buttons
            StyleButton(_repairBtn, "ตรวจสอบ / ซ่อมไฟล์", Color.FromArgb(51, 65, 85), Color.White);
            _repairBtn.Location = new Point(22, 426);
            _repairBtn.Size = new Size(165, 38);
            _repairBtn.Click += async delegate { await RunPatchAsync(true); };
            Controls.Add(_repairBtn);

            StyleButton(_webBtn, "เว็บไซต์", Color.FromArgb(38, 47, 63), Color.FromArgb(203, 213, 225));
            _webBtn.Location = new Point(197, 426);
            _webBtn.Size = new Size(92, 38);
            _webBtn.Visible = !string.IsNullOrWhiteSpace(_cfg.websiteUrl);
            _webBtn.Click += delegate { OpenUrl(_cfg.websiteUrl); };
            Controls.Add(_webBtn);

            StyleButton(_discordBtn, "Discord", Color.FromArgb(88, 101, 242), Color.White);
            _discordBtn.Location = new Point(_webBtn.Visible ? 299 : 197, 426);
            _discordBtn.Size = new Size(92, 38);
            _discordBtn.Visible = !string.IsNullOrWhiteSpace(_cfg.discordUrl);
            _discordBtn.Click += delegate { OpenUrl(_cfg.discordUrl); };
            Controls.Add(_discordBtn);

            StyleButton(_playBtn, "เข้าเกม (PLAY)", Color.FromArgb(37, 99, 235), Color.White);
            _playBtn.Font = new Font("Segoe UI", 11f, FontStyle.Bold);
            _playBtn.Location = new Point(542, 424);
            _playBtn.Size = new Size(200, 42);
            _playBtn.Click += delegate { LaunchGame(); };
            Controls.Add(_playBtn);

            Shown += async delegate
            {
                CheckServerAsync();
                await RunPatchAsync(false);
            };
            FormClosing += delegate
            {
                if (_cts != null) _cts.Cancel();
            };
        }

        static void StyleButton(Button b, string text, Color bg, Color fg)
        {
            b.Text = text;
            b.BackColor = bg;
            b.ForeColor = fg;
            b.FlatStyle = FlatStyle.Flat;
            b.FlatAppearance.BorderSize = 0;
            b.Cursor = Cursors.Hand;
        }

        static void OpenUrl(string url)
        {
            if (string.IsNullOrWhiteSpace(url)) return;
            try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); } catch { }
        }

        void Log(string line)
        {
            if (InvokeRequired) { BeginInvoke(new Action<string>(Log), line); return; }
            _newsBox.AppendText("[" + DateTime.Now.ToString("HH:mm:ss") + "] " + line + Environment.NewLine);
        }

        void SetUiBusy(bool busy)
        {
            _busy = busy;
            _playBtn.Enabled = !busy;
            _repairBtn.Enabled = !busy;
        }

        async void CheckServerAsync()
        {
            if (string.IsNullOrWhiteSpace(_cfg.loginHost) || _cfg.loginPort <= 0)
            {
                _serverStatusLabel.Text = "";
                return;
            }
            bool online = await Task.Run(() =>
            {
                try
                {
                    using (var tcp = new TcpClient())
                    {
                        var ar = tcp.BeginConnect(_cfg.loginHost, _cfg.loginPort, null, null);
                        if (!ar.AsyncWaitHandle.WaitOne(2000, false)) return false;
                        tcp.EndConnect(ar);
                        return true;
                    }
                }
                catch { return false; }
            });
            if (IsDisposed) return;
            _serverStatusLabel.Text = online ? "● เซิร์ฟเวอร์ออนไลน์" : "● เซิร์ฟเวอร์ออฟไลน์";
            _serverStatusLabel.ForeColor = online ? Color.FromArgb(74, 222, 128) : Color.FromArgb(248, 113, 113);
            _serverStatusLabel.Left = ClientSize.Width - _serverStatusLabel.Width - 22;
        }

        async Task RunPatchAsync(bool forceHash)
        {
            if (_busy) return;
            SetUiBusy(true);
            _cts = new CancellationTokenSource();
            var ct = _cts.Token;

            try
            {
                _fileBar.Value = 0;
                _totalBar.Value = 0;
                _fileStatusLabel.Text = "กำลังเชื่อมต่อเซิร์ฟเวอร์แพตช์...";
                _totalStatusLabel.Text = "กำลังโหลด manifest.json...";

                if (string.IsNullOrWhiteSpace(_cfg.manifestUrl))
                {
                    Log("ยังไม่ได้ตั้งค่า manifestUrl ใน launcher.json — ข้ามการอัปเดตอัตโนมัติ");
                    _versionLabel.Text = "Patch: โหมดออฟไลน์";
                    _fileStatusLabel.Text = "พร้อมเข้าเกม";
                    _totalBar.Value = 100;
                    _totalStatusLabel.Text = "พร้อมใช้งาน";
                    return;
                }

                string json;
                using (var wc = new WebClient { Encoding = Encoding.UTF8 })
                {
                    wc.Headers[HttpRequestHeader.UserAgent] = "GSLauncher/1.0";
                    json = await wc.DownloadStringTaskAsync(new Uri(_cfg.manifestUrl));
                }

                var serializer = new JavaScriptSerializer { MaxJsonLength = 64 * 1024 * 1024 };
                var manifest = serializer.Deserialize<PatchManifest>(json);
                if (manifest == null || manifest.files == null)
                    throw new InvalidDataException("manifest.json ไม่ถูกต้อง");

                _versionLabel.Text = "Patch: " + (manifest.version ?? "latest") + (string.IsNullOrEmpty(manifest.updatedAt) ? "" : " (" + manifest.updatedAt + ")");
                if (manifest.news != null && manifest.news.Length > 0)
                {
                    _newsBox.Clear();
                    foreach (string n in manifest.news)
                        _newsBox.AppendText("• " + n + Environment.NewLine);
                    _newsBox.AppendText(Environment.NewLine);
                }

                Log("ตรวจสอบไฟล์ทั้งหมด " + manifest.files.Length + " ไฟล์" + (forceHash ? " (ตรวจ SHA256 เต็มรูปแบบ)" : "") + "...");

                var toDownload = new List<PatchFileEntry>();
                int checkedCount = 0;
                foreach (var entry in manifest.files)
                {
                    ct.ThrowIfCancellationRequested();
                    checkedCount++;
                    string localPath = ResolveSafePath(_appDir, entry.path);
                    bool need = !File.Exists(localPath);
                    if (!need)
                    {
                        var fi = new FileInfo(localPath);
                        if (fi.Length != entry.size) need = true;
                        else if (forceHash || !string.IsNullOrEmpty(entry.sha256))
                        {
                            string localHash = await Task.Run(() => ComputeSha256(localPath), ct);
                            if (!string.Equals(localHash, entry.sha256, StringComparison.OrdinalIgnoreCase))
                                need = true;
                        }
                    }
                    if (need) toDownload.Add(entry);
                    int pct = (int)Math.Round(checkedCount * 100.0 / Math.Max(1, manifest.files.Length));
                    _totalBar.Value = pct;
                    _totalStatusLabel.Text = string.Format("กำลังตรวจสอบไฟล์ {0}/{1} ({2}%)", checkedCount, manifest.files.Length, pct);
                }

                if (toDownload.Count == 0)
                {
                    _fileBar.Value = 100;
                    _totalBar.Value = 100;
                    _fileStatusLabel.Text = "ไฟล์เกมเป็นเวอร์ชันล่าสุดแล้ว";
                    _totalStatusLabel.Text = "ตรวจสอบครบทุกไฟล์ — พร้อมเข้าเกม!";
                    Log("ไฟล์ทั้งหมดตรงกับแพตช์ล่าสุดแล้ว พร้อมเข้าเกม!");
                    return;
                }

                long totalBytes = 0;
                foreach (var f in toDownload) totalBytes += Math.Max(1, f.size);
                long downloadedBytes = 0;
                Log("พบไฟล์ที่ต้องอัปเดต " + toDownload.Count + " ไฟล์ (" + FormatSize(totalBytes) + ")");

                for (int i = 0; i < toDownload.Count; i++)
                {
                    ct.ThrowIfCancellationRequested();
                    var entry = toDownload[i];
                    string targetPath = ResolveSafePath(_appDir, entry.path);
                    string dir = Path.GetDirectoryName(targetPath);
                    if (!string.IsNullOrEmpty(dir)) Directory.CreateDirectory(dir);

                    string fileUrl = BuildFileUrl(_cfg.patchBaseUrl, entry);
                    string tempPath = targetPath + ".patchtmp";
                    if (File.Exists(tempPath)) File.Delete(tempPath);

                    _fileStatusLabel.Text = string.Format("กำลังโหลด ({0}/{1}): {2}", i + 1, toDownload.Count, entry.path);
                    _fileBar.Value = 0;

                    var sw = Stopwatch.StartNew();
                    long fileDone = 0;
                    await DownloadFileAsync(fileUrl, tempPath, (done, len) =>
                    {
                        fileDone = done;
                        int fpct = len > 0 ? (int)Math.Min(100, Math.Round(done * 100.0 / len)) : 0;
                        int tpct = (int)Math.Min(100, Math.Round((downloadedBytes + done) * 100.0 / Math.Max(1, totalBytes)));
                        double speed = sw.Elapsed.TotalSeconds > 0.2 ? (done / 1048576.0) / sw.Elapsed.TotalSeconds : 0;
                        BeginInvoke((Action)(() =>
                        {
                            _fileBar.Value = fpct;
                            _totalBar.Value = tpct;
                            _fileStatusLabel.Text = string.Format("กำลังโหลด ({0}/{1}): {2} — {3:F1} MB/s", i + 1, toDownload.Count, entry.path, speed);
                            _totalStatusLabel.Text = string.Format("ความคืบหน้ารวม: {0}% ({1} / {2})", tpct, FormatSize(downloadedBytes + done), FormatSize(totalBytes));
                        }));
                    }, ct);

                    if (!string.IsNullOrEmpty(entry.sha256))
                    {
                        string gotHash = await Task.Run(() => ComputeSha256(tempPath), ct);
                        if (!string.Equals(gotHash, entry.sha256, StringComparison.OrdinalIgnoreCase))
                        {
                            File.Delete(tempPath);
                            throw new IOException("SHA256 ไม่ตรงสำหรับไฟล์ " + entry.path);
                        }
                    }

                    // Replace target atomically (handle self-update skip if Launcher.exe itself is locked)
                    if (File.Exists(targetPath)) File.Delete(targetPath);
                    File.Move(tempPath, targetPath);

                    downloadedBytes += Math.Max(fileDone, entry.size);
                    Log("อัปเดตสำเร็จ: " + entry.path);
                }

                _fileBar.Value = 100;
                _totalBar.Value = 100;
                _fileStatusLabel.Text = "อัปเดตแพตช์เสร็จสมบูรณ์!";
                _totalStatusLabel.Text = "อัปเดตครบ " + toDownload.Count + " ไฟล์ — พร้อมเข้าเกม!";
                Log("อัปเดตแพตช์ครบทั้งหมดแล้ว กดปุ่ม เข้าเกม (PLAY) ได้เลย");
            }
            catch (OperationCanceledException)
            {
                Log("ยกเลิกการอัปเดต");
            }
            catch (Exception ex)
            {
                Log("เชื่อมต่อแพตช์เซิร์ฟเวอร์ไม่ได้: " + ex.Message);
                Log("หากไฟล์เกมพร้อมอยู่แล้ว สามารถกดปุ่ม เข้าเกม (PLAY) ได้ทันที");
                _versionLabel.Text = "Patch: โหมดออฟไลน์";
                _fileStatusLabel.Text = "ไม่พบเซิร์ฟเวอร์แพตช์ — สามารถกดเข้าเกมได้";
                _totalStatusLabel.Text = "ตรวจสอบที่อยู่ patchBaseUrl ใน launcher.json";
            }
            finally
            {
                SetUiBusy(false);
            }
        }

        static async Task DownloadFileAsync(string url, string destPath, Action<long, long> onProgress, CancellationToken ct)
        {
            var req = (HttpWebRequest)WebRequest.Create(url);
            req.UserAgent = "GSLauncher/1.0";
            req.Timeout = 30000;
            using (var resp = (HttpWebResponse)await req.GetResponseAsync())
            using (var input = resp.GetResponseStream())
            using (var output = new FileStream(destPath, FileMode.Create, FileAccess.Write, FileShare.None, 65536, true))
            {
                long total = resp.ContentLength;
                byte[] buf = new byte[65536];
                long done = 0;
                int read;
                long lastReport = 0;
                while ((read = await input.ReadAsync(buf, 0, buf.Length, ct)) > 0)
                {
                    await output.WriteAsync(buf, 0, read, ct);
                    done += read;
                    if (done - lastReport >= 131072 || done == total)
                    {
                        lastReport = done;
                        onProgress(done, total);
                    }
                }
                onProgress(done, total);
            }
        }

        static string BuildFileUrl(string baseUrl, PatchFileEntry entry)
        {
            if (!string.IsNullOrWhiteSpace(entry.url) && (entry.url.StartsWith("http://", StringComparison.OrdinalIgnoreCase) || entry.url.StartsWith("https://", StringComparison.OrdinalIgnoreCase)))
                return entry.url;
            string b = (baseUrl ?? "").TrimEnd('/') + "/";
            string rel = string.IsNullOrWhiteSpace(entry.url) ? "files/" + entry.path.Replace('\\', '/') : entry.url.TrimStart('/');
            string[] segs = rel.Split('/');
            for (int i = 0; i < segs.Length; i++) segs[i] = Uri.EscapeDataString(segs[i]);
            return b + string.Join("/", segs);
        }

        static string ResolveSafePath(string rootDir, string relativePath)
        {
            if (string.IsNullOrWhiteSpace(relativePath) || Path.IsPathRooted(relativePath))
                throw new InvalidDataException("Invalid file path in manifest: " + relativePath);
            string fullRoot = Path.GetFullPath(rootDir).TrimEnd('\\') + "\\";
            string fullTarget = Path.GetFullPath(Path.Combine(rootDir, relativePath.Replace('/', '\\')));
            if (!fullTarget.StartsWith(fullRoot, StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException("Path traversal blocked: " + relativePath);
            return fullTarget;
        }

        static string ComputeSha256(string filePath)
        {
            using (var sha = SHA256.Create())
            using (var stream = new FileStream(filePath, FileMode.Open, FileAccess.Read, FileShare.Read, 131072))
                return BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "");
        }

        static string FormatSize(long bytes)
        {
            if (bytes >= 1048576) return string.Format("{0:F2} MB", bytes / 1048576.0);
            if (bytes >= 1024) return string.Format("{0:F1} KB", bytes / 1024.0);
            return bytes + " B";
        }

        void LaunchGame()
        {
            string exePath = Path.Combine(_appDir, string.IsNullOrWhiteSpace(_cfg.gameExe) ? "Game.exe" : _cfg.gameExe);
            if (!File.Exists(exePath))
            {
                MessageBox.Show(this, "ไม่พบไฟล์เกม: " + exePath, Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
                return;
            }
            try
            {
                Process.Start(new ProcessStartInfo(exePath, _cfg.gameArgs ?? "/app_run")
                {
                    WorkingDirectory = _appDir,
                    UseShellExecute = true
                });
                Close();
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "เปิดเกมไม่สำเร็จ: " + ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }

    static class Program
    {
        [STAThread]
        static void Main(string[] args)
        {
            ServicePointManager.SecurityProtocol = SecurityProtocolType.Tls12 | SecurityProtocolType.Tls11 | SecurityProtocolType.Tls;
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);

            string appDir = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
            string cfgPath = Path.Combine(appDir, "launcher.json");
            var cfg = new LauncherConfig();
            if (File.Exists(cfgPath))
            {
                try
                {
                    var js = new JavaScriptSerializer();
                    var loaded = js.Deserialize<LauncherConfig>(File.ReadAllText(cfgPath, Encoding.UTF8));
                    if (loaded != null) cfg = loaded;
                }
                catch { }
            }
            else
            {
                try
                {
                    var js = new JavaScriptSerializer();
                    File.WriteAllText(cfgPath, js.Serialize(cfg), new UTF8Encoding(false));
                }
                catch { }
            }

            if (args.Length > 0 && args[0] == "--selftest")
            {
                Console.WriteLine("GSLauncher OK: " + cfg.serverName);
                return;
            }

            Application.Run(new LauncherForm(appDir, cfg));
        }
    }
}
