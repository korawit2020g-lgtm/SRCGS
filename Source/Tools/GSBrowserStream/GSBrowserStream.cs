using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Net;
using System.Net.WebSockets;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

namespace GSBrowserStream
{
    public sealed class StreamConfig
    {
        public string title = "RAN REBIRTH x64 — Live Browser Stream";
        public int httpPort = 8095;
        public string gameExePath = @"D:\srcgs\Client_Player_x64\Game.exe";
        public string gameArgs = "/app_run";
        public string processName = "Game";
        public int defaultFps = 24;
        public int defaultQuality = 65;
    }

    static class Native
    {
        [StructLayout(LayoutKind.Sequential)]
        public struct RECT { public int Left, Top, Right, Bottom; }

        [StructLayout(LayoutKind.Sequential)]
        public struct POINT { public int X, Y; }

        [StructLayout(LayoutKind.Sequential)]
        public struct INPUT
        {
            public uint type;
            public InputUnion U;
        }

        [StructLayout(LayoutKind.Explicit)]
        public struct InputUnion
        {
            [FieldOffset(0)] public MOUSEINPUT mi;
            [FieldOffset(0)] public KEYBDINPUT ki;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct MOUSEINPUT
        {
            public int dx;
            public int dy;
            public uint mouseData;
            public uint dwFlags;
            public uint time;
            public IntPtr dwExtraInfo;
        }

        [StructLayout(LayoutKind.Sequential)]
        public struct KEYBDINPUT
        {
            public ushort wVk;
            public ushort wScan;
            public uint dwFlags;
            public uint time;
            public IntPtr dwExtraInfo;
        }

        public const uint INPUT_MOUSE = 0;
        public const uint INPUT_KEYBOARD = 1;
        public const uint KEYEVENTF_KEYUP = 0x0002;
        public const uint KEYEVENTF_SCANCODE = 0x0008;
        public const uint MOUSEEVENTF_LEFTDOWN = 0x0002;
        public const uint MOUSEEVENTF_LEFTUP = 0x0004;
        public const uint MOUSEEVENTF_RIGHTDOWN = 0x0008;
        public const uint MOUSEEVENTF_RIGHTUP = 0x0010;
        public const uint MOUSEEVENTF_MIDDLEDOWN = 0x0020;
        public const uint MOUSEEVENTF_MIDDLEUP = 0x0040;
        public const uint MOUSEEVENTF_WHEEL = 0x0800;

        [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
        [DllImport("user32.dll")] public static extern bool IsWindow(IntPtr hWnd);
        [DllImport("user32.dll")] public static extern bool IsIconic(IntPtr hWnd);
        [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
        [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
        [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
        [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr hWnd, out RECT lpRect);
        [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr hWnd, ref POINT lpPoint);
        [DllImport("user32.dll")] public static extern bool SetCursorPos(int X, int Y);
        [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint uCode, uint uMapType);
        [DllImport("user32.dll", SetLastError = true)] public static extern uint SendInput(uint nInputs, INPUT[] pInputs, int cbSize);

        public static Rectangle GetClientScreenRect(IntPtr hWnd)
        {
            RECT rc;
            if (!GetClientRect(hWnd, out rc)) return Rectangle.Empty;
            int w = rc.Right - rc.Left;
            int h = rc.Bottom - rc.Top;
            if (w <= 0 || h <= 0) return Rectangle.Empty;
            var pt = new POINT { X = rc.Left, Y = rc.Top };
            if (!ClientToScreen(hWnd, ref pt)) return Rectangle.Empty;
            return new Rectangle(pt.X, pt.Y, w, h);
        }

        public static void EnsureForeground(IntPtr hWnd)
        {
            if (hWnd == IntPtr.Zero || !IsWindow(hWnd)) return;
            if (IsIconic(hWnd)) ShowWindow(hWnd, 9); // SW_RESTORE
            if (GetForegroundWindow() != hWnd) SetForegroundWindow(hWnd);
        }

        public static void SendMouse(uint flags, uint mouseData = 0)
        {
            var inputs = new INPUT[1];
            inputs[0].type = INPUT_MOUSE;
            inputs[0].U.mi.dwFlags = flags;
            inputs[0].U.mi.mouseData = mouseData;
            SendInput(1, inputs, Marshal.SizeOf(typeof(INPUT)));
        }

        public static void SendKey(ushort vk, bool keyUp)
        {
            ushort scan = (ushort)MapVirtualKey(vk, 0);
            var inputs = new INPUT[1];
            inputs[0].type = INPUT_KEYBOARD;
            inputs[0].U.ki.wVk = vk;
            inputs[0].U.ki.wScan = scan;
            inputs[0].U.ki.dwFlags = (keyUp ? KEYEVENTF_KEYUP : 0u);
            SendInput(1, inputs, Marshal.SizeOf(typeof(INPUT)));
        }
    }

    sealed class StreamClient
    {
        public string Id;
        public WebSocket Socket;
        public int TargetFps;
        public int Quality;
        public readonly SemaphoreSlim SendLock = new SemaphoreSlim(1, 1);
    }

    static class Program
    {
        static StreamConfig _cfg = new StreamConfig();
        static string _wwwRoot;
        static readonly JavaScriptSerializer _json = new JavaScriptSerializer();
        static readonly ConcurrentDictionary<string, StreamClient> _clients = new ConcurrentDictionary<string, StreamClient>();
        static ImageCodecInfo _jpegCodec;

        static void Main(string[] args)
        {
            Native.SetProcessDPIAware();
            Console.OutputEncoding = Encoding.UTF8;
            _jpegCodec = ImageCodecInfo.GetImageEncoders().First(c => c.FormatID == ImageFormat.Jpeg.Guid);

            string appDir = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
            _wwwRoot = Path.Combine(appDir, "wwwroot");
            string cfgPath = Path.Combine(appDir, "stream.json");
            if (File.Exists(cfgPath))
            {
                try
                {
                    var loaded = _json.Deserialize<StreamConfig>(File.ReadAllText(cfgPath, Encoding.UTF8));
                    if (loaded != null) _cfg = loaded;
                }
                catch { }
            }

            if (args.Length > 0 && args[0] == "--selftest")
            {
                Console.WriteLine("GSBrowserStream OK: port=" + _cfg.httpPort + " exe=" + _cfg.gameExePath);
                return;
            }

            var listener = new HttpListener();
            listener.Prefixes.Add("http://+:" + _cfg.httpPort + "/");
            try
            {
                listener.Start();
                Console.WriteLine("=======================================================");
                Console.WriteLine("  " + _cfg.title);
                Console.WriteLine("  Local : http://localhost:" + _cfg.httpPort + "/");
                Console.WriteLine("  LAN   : http://<your-pc-ip>:" + _cfg.httpPort + "/");
                Console.WriteLine("  Game  : " + _cfg.gameExePath);
                Console.WriteLine("=======================================================");
            }
            catch
            {
                listener = new HttpListener();
                listener.Prefixes.Add("http://localhost:" + _cfg.httpPort + "/");
                listener.Start();
                Console.WriteLine("Bound to http://localhost:" + _cfg.httpPort + "/ (Run as Administrator for LAN/mobile access)");
            }

            Console.WriteLine("Press Ctrl+C to stop.");
            while (listener.IsListening)
            {
                try
                {
                    var ctx = listener.GetContext();
                    Task.Run(() => HandleContextAsync(ctx));
                }
                catch (HttpListenerException) { break; }
                catch (Exception ex) { Console.WriteLine("Error: " + ex.Message); }
            }
        }

        static IntPtr FindGameWindow()
        {
            var procs = Process.GetProcessesByName(_cfg.processName);
            foreach (var p in procs)
            {
                try
                {
                    if (p.MainWindowHandle != IntPtr.Zero && Native.IsWindow(p.MainWindowHandle))
                    {
                        var rc = Native.GetClientScreenRect(p.MainWindowHandle);
                        if (rc.Width >= 200 && rc.Height >= 150) return p.MainWindowHandle;
                    }
                }
                catch { }
            }
            return IntPtr.Zero;
        }

        static async Task HandleContextAsync(HttpListenerContext ctx)
        {
            try
            {
                string path = (ctx.Request.Url.AbsolutePath ?? "/").TrimEnd('/');
                if (string.IsNullOrEmpty(path)) path = "/";

                if (path == "/ws" && ctx.Request.IsWebSocketRequest)
                {
                    await HandleWebSocketAsync(ctx);
                    return;
                }

                if (path == "/api/status" && ctx.Request.HttpMethod == "GET")
                {
                    IntPtr hWnd = FindGameWindow();
                    var rc = hWnd != IntPtr.Zero ? Native.GetClientScreenRect(hWnd) : Rectangle.Empty;
                    WriteJson(ctx.Response, 200, new Dictionary<string, object>
                    {
                        { "ok", true },
                        { "title", _cfg.title },
                        { "gameRunning", hWnd != IntPtr.Zero },
                        { "width", rc.Width },
                        { "height", rc.Height },
                        { "viewers", _clients.Count }
                    });
                    return;
                }

                if (path == "/api/launch" && ctx.Request.HttpMethod == "POST")
                {
                    IntPtr existing = FindGameWindow();
                    if (existing != IntPtr.Zero)
                    {
                        Native.EnsureForeground(existing);
                        WriteJson(ctx.Response, 200, new Dictionary<string, object> { { "ok", true }, { "message", "Game.exe เปิดอยู่แล้ว — ดึงหน้าต่างขึ้นมาให้แล้ว" } });
                        return;
                    }
                    if (!File.Exists(_cfg.gameExePath))
                    {
                        WriteJson(ctx.Response, 404, new Dictionary<string, object> { { "ok", false }, { "error", "ไม่พบไฟล์ " + _cfg.gameExePath } });
                        return;
                    }
                    Process.Start(new ProcessStartInfo(_cfg.gameExePath, _cfg.gameArgs)
                    {
                        WorkingDirectory = Path.GetDirectoryName(_cfg.gameExePath),
                        UseShellExecute = true
                    });
                    WriteJson(ctx.Response, 200, new Dictionary<string, object> { { "ok", true }, { "message", "กำลังเปิด Game.exe รอ 3–5 วินาที..." } });
                    return;
                }

                if (path == "/api/focus" && ctx.Request.HttpMethod == "POST")
                {
                    IntPtr hWnd = FindGameWindow();
                    if (hWnd != IntPtr.Zero) Native.EnsureForeground(hWnd);
                    WriteJson(ctx.Response, 200, new Dictionary<string, object> { { "ok", hWnd != IntPtr.Zero } });
                    return;
                }

                ServeStatic(ctx, path);
            }
            catch (Exception ex)
            {
                try { WriteJson(ctx.Response, 500, new Dictionary<string, object> { { "ok", false }, { "error", ex.Message } }); } catch { }
            }
        }

        static async Task HandleWebSocketAsync(HttpListenerContext ctx)
        {
            var wsCtx = await ctx.AcceptWebSocketAsync(null);
            var ws = wsCtx.WebSocket;
            var client = new StreamClient
            {
                Id = Guid.NewGuid().ToString("N").Substring(0, 8),
                Socket = ws,
                TargetFps = Math.Max(5, Math.Min(30, _cfg.defaultFps)),
                Quality = Math.Max(30, Math.Min(90, _cfg.defaultQuality))
            };
            _clients[client.Id] = client;

            var cts = new CancellationTokenSource();
            var streamTask = Task.Run(() => StreamFramesLoopAsync(client, cts.Token));
            var recvBuf = new byte[8192];

            try
            {
                while (ws.State == WebSocketState.Open)
                {
                    var res = await ws.ReceiveAsync(new ArraySegment<byte>(recvBuf), cts.Token);
                    if (res.MessageType == WebSocketMessageType.Close) break;
                    if (res.MessageType != WebSocketMessageType.Text) continue;

                    string raw = Encoding.UTF8.GetString(recvBuf, 0, res.Count);
                    var msg = _json.Deserialize<Dictionary<string, object>>(raw);
                    if (msg == null || !msg.ContainsKey("type")) continue;
                    HandleInputMessage(client, msg);
                }
            }
            catch { }
            finally
            {
                cts.Cancel();
                StreamClient ignored;
                _clients.TryRemove(client.Id, out ignored);
                try { ws.Dispose(); } catch { }
            }
            try { await streamTask; } catch { }
        }

        static void HandleInputMessage(StreamClient client, Dictionary<string, object> msg)
        {
            string type = Convert.ToString(msg["type"]);
            if (type == "settings")
            {
                if (msg.ContainsKey("fps")) client.TargetFps = Math.Max(5, Math.Min(30, Convert.ToInt32(msg["fps"])));
                if (msg.ContainsKey("quality")) client.Quality = Math.Max(30, Math.Min(90, Convert.ToInt32(msg["quality"])));
                return;
            }

            IntPtr hWnd = FindGameWindow();
            if (hWnd == IntPtr.Zero) return;
            var rc = Native.GetClientScreenRect(hWnd);
            if (rc.Width <= 0 || rc.Height <= 0) return;

            if (type == "mousemove" || type == "mousedown" || type == "mouseup" || type == "wheel")
            {
                double nx = msg.ContainsKey("x") ? Convert.ToDouble(msg["x"]) : 0.5;
                double ny = msg.ContainsKey("y") ? Convert.ToDouble(msg["y"]) : 0.5;
                int sx = rc.Left + (int)Math.Round(Math.Max(0, Math.Min(1, nx)) * rc.Width);
                int sy = rc.Top + (int)Math.Round(Math.Max(0, Math.Min(1, ny)) * rc.Height);

                if (type == "mousedown") Native.EnsureForeground(hWnd);
                Native.SetCursorPos(sx, sy);

                if (type == "mousedown" || type == "mouseup")
                {
                    int btn = msg.ContainsKey("button") ? Convert.ToInt32(msg["button"]) : 0;
                    bool down = type == "mousedown";
                    uint flag = 0;
                    if (btn == 0) flag = down ? Native.MOUSEEVENTF_LEFTDOWN : Native.MOUSEEVENTF_LEFTUP;
                    else if (btn == 2) flag = down ? Native.MOUSEEVENTF_RIGHTDOWN : Native.MOUSEEVENTF_RIGHTUP;
                    else if (btn == 1) flag = down ? Native.MOUSEEVENTF_MIDDLEDOWN : Native.MOUSEEVENTF_MIDDLEUP;
                    if (flag != 0) Native.SendMouse(flag);
                }
                else if (type == "wheel")
                {
                    int delta = msg.ContainsKey("delta") ? Convert.ToInt32(msg["delta"]) : 0;
                    Native.SendMouse(Native.MOUSEEVENTF_WHEEL, unchecked((uint)(delta > 0 ? -120 : 120)));
                }
            }
            else if (type == "keydown" || type == "keyup")
            {
                if (type == "keydown") Native.EnsureForeground(hWnd);
                int vk = msg.ContainsKey("vk") ? Convert.ToInt32(msg["vk"]) : 0;
                if (vk > 0 && vk < 255) Native.SendKey((ushort)vk, type == "keyup");
            }
        }

        static async Task StreamFramesLoopAsync(StreamClient client, CancellationToken ct)
        {
            while (!ct.IsCancellationRequested && client.Socket.State == WebSocketState.Open)
            {
                var sw = Stopwatch.StartNew();
                try
                {
                    IntPtr hWnd = FindGameWindow();
                    if (hWnd != IntPtr.Zero && !Native.IsIconic(hWnd))
                    {
                        var rc = Native.GetClientScreenRect(hWnd);
                        if (rc.Width >= 200 && rc.Height >= 150)
                        {
                            byte[] jpeg = CaptureJpeg(rc, client.Quality);
                            if (jpeg != null && jpeg.Length > 0 && client.Socket.State == WebSocketState.Open)
                            {
                                await client.SendLock.WaitAsync(ct);
                                try
                                {
                                    if (client.Socket.State == WebSocketState.Open)
                                        await client.Socket.SendAsync(new ArraySegment<byte>(jpeg), WebSocketMessageType.Binary, true, ct);
                                }
                                finally { client.SendLock.Release(); }
                            }
                        }
                    }
                }
                catch { }

                int delay = Math.Max(10, (1000 / Math.Max(5, client.TargetFps)) - (int)sw.ElapsedMilliseconds);
                try { await Task.Delay(delay, ct); } catch { break; }
            }
        }

        static byte[] CaptureJpeg(Rectangle rc, int quality)
        {
            using (var bmp = new Bitmap(rc.Width, rc.Height, PixelFormat.Format24bppRgb))
            {
                using (var g = Graphics.FromImage(bmp))
                    g.CopyFromScreen(rc.Left, rc.Top, 0, 0, rc.Size, CopyPixelOperation.SourceCopy);

                using (var ms = new MemoryStream())
                using (var ep = new EncoderParameters(1))
                {
                    ep.Param[0] = new EncoderParameter(System.Drawing.Imaging.Encoder.Quality, (long)quality);
                    bmp.Save(ms, _jpegCodec, ep);
                    return ms.ToArray();
                }
            }
        }

        static void ServeStatic(HttpListenerContext ctx, string urlPath)
        {
            string rel = urlPath == "/" ? "index.html" : urlPath.TrimStart('/').Replace('/', '\\');
            string rootFull = Path.GetFullPath(_wwwRoot).TrimEnd('\\') + "\\";
            string fileFull = Path.GetFullPath(Path.Combine(_wwwRoot, rel));
            if (!fileFull.StartsWith(rootFull, StringComparison.OrdinalIgnoreCase) || !File.Exists(fileFull))
            {
                ctx.Response.StatusCode = 404;
                ctx.Response.Close();
                return;
            }
            string ext = Path.GetExtension(fileFull).ToLowerInvariant();
            string ct = ext == ".html" ? "text/html; charset=utf-8" : ext == ".js" ? "application/javascript; charset=utf-8" : ext == ".css" ? "text/css; charset=utf-8" : "application/octet-stream";
            byte[] data = File.ReadAllBytes(fileFull);
            ctx.Response.StatusCode = 200;
            ctx.Response.ContentType = ct;
            ctx.Response.ContentLength64 = data.Length;
            ctx.Response.OutputStream.Write(data, 0, data.Length);
            ctx.Response.Close();
        }

        static void WriteJson(HttpListenerResponse resp, int status, object data)
        {
            byte[] bytes = Encoding.UTF8.GetBytes(_json.Serialize(data));
            resp.StatusCode = status;
            resp.ContentType = "application/json; charset=utf-8";
            resp.ContentLength64 = bytes.Length;
            resp.OutputStream.Write(bytes, 0, bytes.Length);
            resp.Close();
        }
    }
}
