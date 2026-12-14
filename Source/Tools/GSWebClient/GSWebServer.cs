using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.Data;
using System.Data.SqlClient;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Net.WebSockets;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

namespace GSWebClient
{
    public sealed class WebClientConfig
    {
        public string serverName = "RAN REBIRTH x64";
        public int httpPort = 8090;
        public string sqlServer = "192.168.1.13,7777";
        public string sqlUser = "sa";
        public string sqlPassword = "";
        public string userDb = "RanUser";
        public string gameDb = "RanGameS1";
        public string loginHost = "192.168.1.13";
        public int loginPort = 5001;
        public int agentPort = 7702;
        public int fieldPort = 7103;
        public bool allowDemoMode = true;
    }

    sealed class SessionInfo
    {
        public string Token;
        public int UserNum;
        public string UserId;
        public long UserPoint;
        public bool IsDemo;
        public DateTime CreatedUtc;
    }

    sealed class ConnectedPlayer
    {
        public string Id;
        public WebSocket Socket;
        public int ChaNum;
        public string ChaName;
        public int ChaClass;
        public int ChaSchool;
        public int ChaLevel;
        public double X;
        public double Y;
        public double Z;
        public double RotY;
        public string State = "idle";
        public int Hp = 1000;
        public int MaxHp = 1000;
        public readonly SemaphoreSlim SendLock = new SemaphoreSlim(1, 1);
    }

    static class Program
    {
        static WebClientConfig _cfg = new WebClientConfig();
        static string _wwwRoot;
        static readonly JavaScriptSerializer _json = new JavaScriptSerializer { MaxJsonLength = 16 * 1024 * 1024 };
        static readonly ConcurrentDictionary<string, SessionInfo> _sessions = new ConcurrentDictionary<string, SessionInfo>();
        static readonly ConcurrentDictionary<string, ConnectedPlayer> _players = new ConcurrentDictionary<string, ConnectedPlayer>();

        static void Main(string[] args)
        {
            Console.OutputEncoding = Encoding.UTF8;
            string appDir = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\');
            _wwwRoot = Path.Combine(appDir, "wwwroot");
            string cfgPath = Path.Combine(appDir, "webclient.json");
            if (File.Exists(cfgPath))
            {
                try
                {
                    var loaded = _json.Deserialize<WebClientConfig>(File.ReadAllText(cfgPath, Encoding.UTF8));
                    if (loaded != null) _cfg = loaded;
                }
                catch (Exception ex) { Console.WriteLine("Config load warning: " + ex.Message); }
            }

            if (args.Length > 0 && args[0] == "--selftest")
            {
                Console.WriteLine("GSWebServer OK: " + _cfg.serverName + " port=" + _cfg.httpPort);
                return;
            }

            var listener = new HttpListener();
            string prefix = "http://+:" + _cfg.httpPort + "/";
            listener.Prefixes.Add(prefix);
            try
            {
                listener.Start();
                Console.WriteLine("=================================================");
                Console.WriteLine("  " + _cfg.serverName + " — Web Client Server");
                Console.WriteLine("  Local : http://localhost:" + _cfg.httpPort + "/");
                Console.WriteLine("  LAN   : http://<your-ip>:" + _cfg.httpPort + "/");
                Console.WriteLine("  SQL   : " + _cfg.sqlServer + " (" + _cfg.userDb + " / " + _cfg.gameDb + ")");
                Console.WriteLine("=================================================");
            }
            catch
            {
                listener = new HttpListener();
                listener.Prefixes.Add("http://localhost:" + _cfg.httpPort + "/");
                listener.Start();
                Console.WriteLine("Bound to http://localhost:" + _cfg.httpPort + "/ (run as Administrator for LAN access)");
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
                catch (Exception ex) { Console.WriteLine("Listener error: " + ex.Message); }
            }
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
                    await HandleStatusAsync(ctx);
                    return;
                }

                if (path == "/api/login" && ctx.Request.HttpMethod == "POST")
                {
                    await HandleLoginAsync(ctx);
                    return;
                }

                if (path == "/api/characters" && ctx.Request.HttpMethod == "GET")
                {
                    await HandleCharactersAsync(ctx);
                    return;
                }

                ServeStaticFile(ctx, path);
            }
            catch (Exception ex)
            {
                try
                {
                    WriteJson(ctx.Response, 500, new Dictionary<string, object> { { "ok", false }, { "error", ex.Message } });
                }
                catch { }
            }
        }

        static async Task HandleStatusAsync(HttpListenerContext ctx)
        {
            var loginTask = CheckTcpAsync(_cfg.loginHost, _cfg.loginPort);
            var agentTask = CheckTcpAsync(_cfg.loginHost, _cfg.agentPort);
            var fieldTask = CheckTcpAsync(_cfg.loginHost, _cfg.fieldPort);
            var sqlTask = CheckSqlAsync();
            await Task.WhenAll(loginTask, agentTask, fieldTask, sqlTask);

            WriteJson(ctx.Response, 200, new Dictionary<string, object>
            {
                { "ok", true },
                { "serverName", _cfg.serverName },
                { "loginOnline", loginTask.Result },
                { "agentOnline", agentTask.Result },
                { "fieldOnline", fieldTask.Result },
                { "sqlOnline", sqlTask.Result },
                { "onlineWebPlayers", _players.Count },
                { "allowDemoMode", _cfg.allowDemoMode }
            });
        }

        static async Task HandleLoginAsync(HttpListenerContext ctx)
        {
            string body;
            using (var reader = new StreamReader(ctx.Request.InputStream, Encoding.UTF8))
                body = await reader.ReadToEndAsync();

            var req = _json.Deserialize<Dictionary<string, object>>(body) ?? new Dictionary<string, object>();
            string userId = req.ContainsKey("userId") ? Convert.ToString(req["userId"]).Trim() : "";
            string password = req.ContainsKey("password") ? Convert.ToString(req["password"]) : "";
            bool demo = req.ContainsKey("demo") && Convert.ToBoolean(req["demo"]);

            if (demo && _cfg.allowDemoMode)
            {
                string tok = Guid.NewGuid().ToString("N");
                var sess = new SessionInfo
                {
                    Token = tok,
                    UserNum = 0,
                    UserId = string.IsNullOrEmpty(userId) ? "GuestHero" : userId,
                    UserPoint = 99999,
                    IsDemo = true,
                    CreatedUtc = DateTime.UtcNow
                };
                _sessions[tok] = sess;
                WriteJson(ctx.Response, 200, new Dictionary<string, object>
                {
                    { "ok", true },
                    { "token", tok },
                    { "userId", sess.UserId },
                    { "userNum", sess.UserNum },
                    { "userPoint", sess.UserPoint },
                    { "isDemo", true }
                });
                return;
            }

            if (string.IsNullOrEmpty(userId) || string.IsNullOrEmpty(password))
            {
                WriteJson(ctx.Response, 400, new Dictionary<string, object> { { "ok", false }, { "error", "กรุณากรอกไอดีและรหัสผ่าน" } });
                return;
            }

            try
            {
                using (var conn = new SqlConnection(BuildConnStr(_cfg.userDb)))
                {
                    await conn.OpenAsync();
                    using (var cmd = new SqlCommand("SELECT TOP 1 UserNum, UserID, UserPass, UserPoint, UserBlock FROM dbo.GSUserInfo WHERE UserID = @id", conn))
                    {
                        cmd.Parameters.AddWithValue("@id", userId);
                        using (var r = await cmd.ExecuteReaderAsync())
                        {
                            if (!await r.ReadAsync())
                            {
                                WriteJson(ctx.Response, 401, new Dictionary<string, object> { { "ok", false }, { "error", "ไม่พบบัญชีผู้ใช้นี้" } });
                                return;
                            }

                            int userNum = Convert.ToInt32(r["UserNum"]);
                            string dbPass = Convert.ToString(r["UserPass"]).Trim();
                            long userPoint = r["UserPoint"] == DBNull.Value ? 0 : Convert.ToInt64(r["UserPoint"]);
                            int blocked = r["UserBlock"] == DBNull.Value ? 0 : Convert.ToInt32(r["UserBlock"]);

                            if (blocked != 0)
                            {
                                WriteJson(ctx.Response, 403, new Dictionary<string, object> { { "ok", false }, { "error", "บัญชีนี้ถูกระงับการใช้งาน" } });
                                return;
                            }

                            if (!VerifyPassword(password, dbPass))
                            {
                                WriteJson(ctx.Response, 401, new Dictionary<string, object> { { "ok", false }, { "error", "รหัสผ่านไม่ถูกต้อง" } });
                                return;
                            }

                            string tok = Guid.NewGuid().ToString("N");
                            _sessions[tok] = new SessionInfo
                            {
                                Token = tok,
                                UserNum = userNum,
                                UserId = userId,
                                UserPoint = userPoint,
                                IsDemo = false,
                                CreatedUtc = DateTime.UtcNow
                            };

                            WriteJson(ctx.Response, 200, new Dictionary<string, object>
                            {
                                { "ok", true },
                                { "token", tok },
                                { "userId", userId },
                                { "userNum", userNum },
                                { "userPoint", userPoint },
                                { "isDemo", false }
                            });
                        }
                    }
                }
            }
            catch (Exception ex)
            {
                WriteJson(ctx.Response, 503, new Dictionary<string, object>
                {
                    { "ok", false },
                    { "error", "เชื่อมต่อฐานข้อมูลเซิร์ฟเวอร์ไม่ได้ (" + ex.Message + ") — สามารถใช้โหมดทดสอบ Demo 3D ได้" }
                });
            }
        }

        static async Task HandleCharactersAsync(HttpListenerContext ctx)
        {
            string token = ctx.Request.QueryString["token"] ?? "";
            SessionInfo sess;
            if (!_sessions.TryGetValue(token, out sess))
            {
                WriteJson(ctx.Response, 401, new Dictionary<string, object> { { "ok", false }, { "error", "กรุณาเข้าสู่ระบบใหม่" } });
                return;
            }

            if (sess.IsDemo)
            {
                var demoChars = new List<Dictionary<string, object>>
                {
                    new Dictionary<string, object> {
                        { "chaNum", 1001 }, { "chaName", sess.UserId + "_Blade" }, { "chaClass", 2 },
                        { "chaSchool", 0 }, { "chaLevel", 210 }, { "chaHP", 18500 }, { "chaMP", 4200 },
                        { "chaSP", 2100 }, { "chaMoney", 50000000L }, { "chaStartMap", 22 }
                    },
                    new Dictionary<string, object> {
                        { "chaNum", 1002 }, { "chaName", sess.UserId + "_Archer" }, { "chaClass", 4 },
                        { "chaSchool", 1 }, { "chaLevel", 195 }, { "chaHP", 14200 }, { "chaMP", 5800 },
                        { "chaSP", 1900 }, { "chaMoney", 12500000L }, { "chaStartMap", 0 }
                    },
                    new Dictionary<string, object> {
                        { "chaNum", 1003 }, { "chaName", sess.UserId + "_Shaman" }, { "chaClass", 8 },
                        { "chaSchool", 2 }, { "chaLevel", 200 }, { "chaHP", 13800 }, { "chaMP", 9600 },
                        { "chaSP", 1800 }, { "chaMoney", 28000000L }, { "chaStartMap", 22 }
                    }
                };
                WriteJson(ctx.Response, 200, new Dictionary<string, object> { { "ok", true }, { "characters", demoChars } });
                return;
            }

            var chars = new List<Dictionary<string, object>>();
            using (var conn = new SqlConnection(BuildConnStr(_cfg.gameDb)))
            {
                await conn.OpenAsync();
                string sql = @"SELECT ChaNum, ChaName, ChaClass, ChaSchool, ChaLevel, ChaHP, ChaMP, ChaSP, ChaMoney, ChaStartMap
                               FROM dbo.ChaInfo
                               WHERE UserNum = @u AND ISNULL(ChaDeleted, 0) = 0
                               ORDER BY ChaNum";
                using (var cmd = new SqlCommand(sql, conn))
                {
                    cmd.Parameters.AddWithValue("@u", sess.UserNum);
                    using (var r = await cmd.ExecuteReaderAsync())
                    {
                        while (await r.ReadAsync())
                        {
                            chars.Add(new Dictionary<string, object>
                            {
                                { "chaNum", Convert.ToInt32(r["ChaNum"]) },
                                { "chaName", Convert.ToString(r["ChaName"]).Trim() },
                                { "chaClass", r["ChaClass"] == DBNull.Value ? 1 : Convert.ToInt32(r["ChaClass"]) },
                                { "chaSchool", r["ChaSchool"] == DBNull.Value ? 0 : Convert.ToInt32(r["ChaSchool"]) },
                                { "chaLevel", r["ChaLevel"] == DBNull.Value ? 1 : Convert.ToInt32(r["ChaLevel"]) },
                                { "chaHP", r["ChaHP"] == DBNull.Value ? 100 : Convert.ToInt32(r["ChaHP"]) },
                                { "chaMP", r["ChaMP"] == DBNull.Value ? 100 : Convert.ToInt32(r["ChaMP"]) },
                                { "chaSP", r["ChaSP"] == DBNull.Value ? 100 : Convert.ToInt32(r["ChaSP"]) },
                                { "chaMoney", r["ChaMoney"] == DBNull.Value ? 0L : Convert.ToInt64(r["ChaMoney"]) },
                                { "chaStartMap", r["ChaStartMap"] == DBNull.Value ? 0 : Convert.ToInt32(r["ChaStartMap"]) }
                            });
                        }
                    }
                }
            }

            WriteJson(ctx.Response, 200, new Dictionary<string, object> { { "ok", true }, { "characters", chars } });
        }

        static async Task HandleWebSocketAsync(HttpListenerContext ctx)
        {
            var wsCtx = await ctx.AcceptWebSocketAsync(null);
            var ws = wsCtx.WebSocket;
            string playerId = Guid.NewGuid().ToString("N").Substring(0, 10);
            var player = new ConnectedPlayer { Id = playerId, Socket = ws };
            bool joined = false;
            var buffer = new byte[16384];

            try
            {
                while (ws.State == WebSocketState.Open)
                {
                    var result = await ws.ReceiveAsync(new ArraySegment<byte>(buffer), CancellationToken.None);
                    if (result.MessageType == WebSocketMessageType.Close) break;
                    if (result.MessageType != WebSocketMessageType.Text) continue;

                    string raw = Encoding.UTF8.GetString(buffer, 0, result.Count);
                    var msg = _json.Deserialize<Dictionary<string, object>>(raw);
                    if (msg == null || !msg.ContainsKey("type")) continue;
                    string type = Convert.ToString(msg["type"]);

                    if (type == "join")
                    {
                        player.ChaNum = msg.ContainsKey("chaNum") ? Convert.ToInt32(msg["chaNum"]) : 0;
                        player.ChaName = msg.ContainsKey("chaName") ? Convert.ToString(msg["chaName"]) : "Hero";
                        player.ChaClass = msg.ContainsKey("chaClass") ? Convert.ToInt32(msg["chaClass"]) : 1;
                        player.ChaSchool = msg.ContainsKey("chaSchool") ? Convert.ToInt32(msg["chaSchool"]) : 0;
                        player.ChaLevel = msg.ContainsKey("chaLevel") ? Convert.ToInt32(msg["chaLevel"]) : 1;
                        player.MaxHp = msg.ContainsKey("maxHp") ? Math.Max(100, Convert.ToInt32(msg["maxHp"])) : 1000;
                        player.Hp = player.MaxHp;
                        player.X = msg.ContainsKey("x") ? Convert.ToDouble(msg["x"]) : 0;
                        player.Z = msg.ContainsKey("z") ? Convert.ToDouble(msg["z"]) : 0;
                        _players[playerId] = player;
                        joined = true;

                        // Send snapshot of existing players to this player
                        var others = new List<Dictionary<string, object>>();
                        foreach (var kv in _players)
                        {
                            if (kv.Key == playerId) continue;
                            others.Add(SerializePlayer(kv.Value));
                        }
                        await SendJsonAsync(player, new Dictionary<string, object>
                        {
                            { "type", "welcome" },
                            { "id", playerId },
                            { "players", others }
                        });

                        // Notify others
                        await BroadcastAsync(new Dictionary<string, object>
                        {
                            { "type", "player_join" },
                            { "player", SerializePlayer(player) }
                        }, playerId);

                        await BroadcastAsync(new Dictionary<string, object>
                        {
                            { "type", "chat" },
                            { "sender", "ระบบ" },
                            { "text", player.ChaName + " เข้าสู่แผนที่แล้ว!" },
                            { "system", true }
                        }, null);
                    }
                    else if (type == "move" && joined)
                    {
                        if (msg.ContainsKey("x")) player.X = Convert.ToDouble(msg["x"]);
                        if (msg.ContainsKey("y")) player.Y = Convert.ToDouble(msg["y"]);
                        if (msg.ContainsKey("z")) player.Z = Convert.ToDouble(msg["z"]);
                        if (msg.ContainsKey("rotY")) player.RotY = Convert.ToDouble(msg["rotY"]);
                        if (msg.ContainsKey("state")) player.State = Convert.ToString(msg["state"]);
                        await BroadcastAsync(new Dictionary<string, object>
                        {
                            { "type", "player_move" },
                            { "id", playerId },
                            { "x", player.X },
                            { "y", player.Y },
                            { "z", player.Z },
                            { "rotY", player.RotY },
                            { "state", player.State }
                        }, playerId);
                    }
                    else if (type == "chat" && joined)
                    {
                        string text = msg.ContainsKey("text") ? Convert.ToString(msg["text"]).Trim() : "";
                        if (!string.IsNullOrEmpty(text))
                        {
                            if (text.Length > 200) text = text.Substring(0, 200);
                            await BroadcastAsync(new Dictionary<string, object>
                            {
                                { "type", "chat" },
                                { "sender", player.ChaName },
                                { "text", text },
                                { "system", false }
                            }, null);
                        }
                    }
                }
            }
            catch { }
            finally
            {
                if (joined)
                {
                    ConnectedPlayer removed;
                    _players.TryRemove(playerId, out removed);
                }
                try { ws.Dispose(); } catch { }
            }
            if (joined)
            {
                try
                {
                    await BroadcastAsync(new Dictionary<string, object>
                    {
                        { "type", "player_leave" },
                        { "id", playerId }
                    }, playerId);
                }
                catch { }
            }
        }

        static Dictionary<string, object> SerializePlayer(ConnectedPlayer p)
        {
            return new Dictionary<string, object>
            {
                { "id", p.Id },
                { "chaNum", p.ChaNum },
                { "chaName", p.ChaName },
                { "chaClass", p.ChaClass },
                { "chaSchool", p.ChaSchool },
                { "chaLevel", p.ChaLevel },
                { "x", p.X },
                { "y", p.Y },
                { "z", p.Z },
                { "rotY", p.RotY },
                { "state", p.State }
            };
        }

        static async Task SendJsonAsync(ConnectedPlayer target, object payload)
        {
            if (target.Socket.State != WebSocketState.Open) return;
            byte[] data = Encoding.UTF8.GetBytes(_json.Serialize(payload));
            await target.SendLock.WaitAsync();
            try
            {
                if (target.Socket.State == WebSocketState.Open)
                    await target.Socket.SendAsync(new ArraySegment<byte>(data), WebSocketMessageType.Text, true, CancellationToken.None);
            }
            finally { target.SendLock.Release(); }
        }

        static async Task BroadcastAsync(object payload, string exceptId)
        {
            byte[] data = Encoding.UTF8.GetBytes(_json.Serialize(payload));
            var tasks = new List<Task>();
            foreach (var kv in _players)
            {
                if (exceptId != null && kv.Key == exceptId) continue;
                var p = kv.Value;
                if (p.Socket.State != WebSocketState.Open) continue;
                tasks.Add(Task.Run(async () =>
                {
                    await p.SendLock.WaitAsync();
                    try
                    {
                        if (p.Socket.State == WebSocketState.Open)
                            await p.Socket.SendAsync(new ArraySegment<byte>(data), WebSocketMessageType.Text, true, CancellationToken.None);
                    }
                    catch { }
                    finally { p.SendLock.Release(); }
                }));
            }
            await Task.WhenAll(tasks);
        }

        static bool VerifyPassword(string input, string dbPass)
        {
            if (string.Equals(input, dbPass, StringComparison.Ordinal)) return true;
            using (var md5 = MD5.Create())
            {
                string hex = BitConverter.ToString(md5.ComputeHash(Encoding.UTF8.GetBytes(input))).Replace("-", "");
                if (string.Equals(hex, dbPass, StringComparison.OrdinalIgnoreCase)) return true;
                if (dbPass.Length == 19 && string.Equals(hex.Substring(0, 19), dbPass, StringComparison.OrdinalIgnoreCase)) return true;
            }
            return false;
        }

        static string BuildConnStr(string dbName)
        {
            return string.Format("Server={0};Database={1};User Id={2};Password={3};Connection Timeout=3;",
                _cfg.sqlServer, dbName, _cfg.sqlUser, _cfg.sqlPassword);
        }

        static async Task<bool> CheckTcpAsync(string host, int port)
        {
            if (string.IsNullOrWhiteSpace(host) || port <= 0) return false;
            try
            {
                using (var tcp = new TcpClient())
                {
                    var task = tcp.ConnectAsync(host, port);
                    var done = await Task.WhenAny(task, Task.Delay(1200));
                    return done == task && tcp.Connected;
                }
            }
            catch { return false; }
        }

        static async Task<bool> CheckSqlAsync()
        {
            try
            {
                using (var conn = new SqlConnection(BuildConnStr(_cfg.userDb)))
                {
                    await conn.OpenAsync();
                    return true;
                }
            }
            catch { return false; }
        }

        static void ServeStaticFile(HttpListenerContext ctx, string urlPath)
        {
            string rel = urlPath == "/" ? "index.html" : urlPath.TrimStart('/').Replace('/', '\\');
            string fullRoot = Path.GetFullPath(_wwwRoot).TrimEnd('\\') + "\\";
            string fullFile = Path.GetFullPath(Path.Combine(_wwwRoot, rel));

            if (!fullFile.StartsWith(fullRoot, StringComparison.OrdinalIgnoreCase) || !File.Exists(fullFile))
            {
                ctx.Response.StatusCode = 404;
                byte[] b = Encoding.UTF8.GetBytes("Not Found");
                ctx.Response.OutputStream.Write(b, 0, b.Length);
                ctx.Response.Close();
                return;
            }

            string ext = Path.GetExtension(fullFile).ToLowerInvariant();
            string ct = "application/octet-stream";
            if (ext == ".html") ct = "text/html; charset=utf-8";
            else if (ext == ".js") ct = "application/javascript; charset=utf-8";
            else if (ext == ".css") ct = "text/css; charset=utf-8";
            else if (ext == ".json") ct = "application/json; charset=utf-8";
            else if (ext == ".png") ct = "image/png";
            else if (ext == ".svg") ct = "image/svg+xml";

            byte[] bytes = File.ReadAllBytes(fullFile);
            ctx.Response.StatusCode = 200;
            ctx.Response.ContentType = ct;
            ctx.Response.ContentLength64 = bytes.Length;
            ctx.Response.OutputStream.Write(bytes, 0, bytes.Length);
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
