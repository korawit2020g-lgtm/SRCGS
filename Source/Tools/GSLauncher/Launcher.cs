using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Reflection;
using System.Runtime.InteropServices;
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
        public string serverName = "RAN REBIRTH";
        public string subtitle = "OFFICIAL 64-BIT · EP.10";
        public string patchBaseUrl = "http://192.168.1.13:8080/";
        public string manifestUrl = "http://192.168.1.13:8080/manifest.json";
        public string gameExe = "Game.exe";
        public string gameArgs = "/app_run";
        public string loginHost = "192.168.1.13";
        public int loginPort = 5001;
        public string websiteUrl = "";
        public string guideUrl = "";
        public string topupUrl = "";
        public string discordUrl = "";
        public string tickerText = "▶ ยินดีต้อนรับสู่ RAN REBIRTH 64-BIT · ระบบ Auto-Patch ตรวจไฟล์ SHA-256 อัตโนมัติ · กันโรลแบ็คทุก 2 นาที · ขอให้สนุกกับการผจญภัย!";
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

    sealed class PortalTheme
    {
        public bool IsLight;
        public Color WallBg;
        public Color ShellBg;
        public Color BoxBg;
        public Color BoxInset;
        public Color UtilBg;
        public Color UtilInk;
        public Color BorderMain;
        public Color BorderGold;
        public Color Divider;
        public Color BevelHi;
        public Color BevelLo;
        public Color Ink;
        public Color Ink2;
        public Color Ink3;
        public Color Gold;
        public Color GoldHi;
        public Color Sapphire;
        public Color SapphireHi;
        public Color LedGreen;
        public Color LedRed;
        public Color[] BarGrad;
        public Color[] NavGrad;
        public Color[] NavActiveGrad;

        public static PortalTheme DarkSteel()
        {
            return new PortalTheme
            {
                IsLight = false,
                WallBg = Color.FromArgb(9, 10, 14),
                ShellBg = Color.FromArgb(17, 19, 26),
                BoxBg = Color.FromArgb(22, 25, 34),
                BoxInset = Color.FromArgb(12, 14, 20),
                UtilBg = Color.FromArgb(7, 8, 12),
                UtilInk = Color.FromArgb(155, 162, 180),
                BorderMain = Color.FromArgb(49, 55, 73),
                BorderGold = Color.FromArgb(181, 141, 61),
                Divider = Color.FromArgb(37, 42, 56),
                BevelHi = Color.FromArgb(42, 255, 255, 255),
                BevelLo = Color.FromArgb(200, 0, 0, 0),
                Ink = Color.FromArgb(236, 234, 228),
                Ink2 = Color.FromArgb(173, 179, 194),
                Ink3 = Color.FromArgb(118, 125, 144),
                Gold = Color.FromArgb(223, 184, 92),
                GoldHi = Color.FromArgb(248, 223, 160),
                Sapphire = Color.FromArgb(51, 144, 255),
                SapphireHi = Color.FromArgb(126, 192, 255),
                LedGreen = Color.FromArgb(68, 230, 138),
                LedRed = Color.FromArgb(255, 87, 87),
                BarGrad = new[] { Color.FromArgb(43, 49, 66), Color.FromArgb(27, 31, 44), Color.FromArgb(18, 21, 31), Color.FromArgb(24, 28, 40) },
                NavGrad = new[] { Color.FromArgb(50, 56, 76), Color.FromArgb(32, 37, 53), Color.FromArgb(18, 22, 33), Color.FromArgb(26, 31, 46) },
                NavActiveGrad = new[] { Color.FromArgb(229, 195, 114), Color.FromArgb(193, 150, 60), Color.FromArgb(143, 106, 32), Color.FromArgb(176, 133, 50) }
            };
        }

        public static PortalTheme SilverChrome()
        {
            return new PortalTheme
            {
                IsLight = true,
                WallBg = Color.FromArgb(207, 212, 221),
                ShellBg = Color.FromArgb(231, 234, 239),
                BoxBg = Color.FromArgb(246, 247, 249),
                BoxInset = Color.FromArgb(223, 227, 235),
                UtilBg = Color.FromArgb(35, 42, 58),
                UtilInk = Color.FromArgb(214, 220, 232),
                BorderMain = Color.FromArgb(168, 177, 194),
                BorderGold = Color.FromArgb(165, 125, 43),
                Divider = Color.FromArgb(199, 206, 219),
                BevelHi = Color.FromArgb(235, 255, 255, 255),
                BevelLo = Color.FromArgb(90, 30, 40, 62),
                Ink = Color.FromArgb(23, 27, 36),
                Ink2 = Color.FromArgb(67, 75, 92),
                Ink3 = Color.FromArgb(108, 117, 136),
                Gold = Color.FromArgb(154, 112, 28),
                GoldHi = Color.FromArgb(122, 86, 16),
                Sapphire = Color.FromArgb(21, 92, 196),
                SapphireHi = Color.FromArgb(13, 69, 153),
                LedGreen = Color.FromArgb(13, 143, 79),
                LedRed = Color.FromArgb(201, 38, 38),
                BarGrad = new[] { Color.FromArgb(255, 255, 255), Color.FromArgb(228, 232, 240), Color.FromArgb(207, 213, 225), Color.FromArgb(225, 229, 237) },
                NavGrad = new[] { Color.FromArgb(249, 250, 252), Color.FromArgb(223, 228, 238), Color.FromArgb(198, 205, 219), Color.FromArgb(218, 223, 233) },
                NavActiveGrad = new[] { Color.FromArgb(75, 154, 255), Color.FromArgb(29, 110, 224), Color.FromArgb(15, 78, 171), Color.FromArgb(25, 94, 199) }
            };
        }
    }

    static class GfxUtil
    {
        public static void FillGlossy4(Graphics g, Rectangle r, Color c0, Color c1, Color c2, Color c3)
        {
            if (r.Width <= 0 || r.Height <= 0) return;
            using (var br = new LinearGradientBrush(r, c0, c3, 90f))
            {
                var cb = new ColorBlend
                {
                    Colors = new[] { c0, c1, c2, c3 },
                    Positions = new[] { 0f, 0.485f, 0.515f, 1f }
                };
                br.InterpolationColors = cb;
                g.FillRectangle(br, r);
            }
        }

        public static void DrawBevelBorder(Graphics g, Rectangle r, Color outer, Color hi, Color lo)
        {
            if (r.Width <= 2 || r.Height <= 2) return;
            using (var pOuter = new Pen(outer))
                g.DrawRectangle(pOuter, r.X, r.Y, r.Width - 1, r.Height - 1);
            using (var pHi = new Pen(hi))
                g.DrawLine(pHi, r.X + 1, r.Y + 1, r.Right - 2, r.Y + 1);
            using (var pLo = new Pen(lo))
                g.DrawLine(pLo, r.X + 1, r.Bottom - 2, r.Right - 2, r.Bottom - 2);
        }

        public static void DrawPipSquare(Graphics g, int x, int y, Color hi, Color lo)
        {
            var r = new Rectangle(x, y, 8, 8);
            using (var br = new LinearGradientBrush(r, hi, lo, 135f))
                g.FillRectangle(br, r);
            using (var pen = new Pen(Color.Black))
                g.DrawRectangle(pen, r);
        }

        public static Color AdjustBrightness(Color c, float delta)
        {
            int r = Math.Max(0, Math.Min(255, (int)Math.Round(c.R + 255 * delta)));
            int g = Math.Max(0, Math.Min(255, (int)Math.Round(c.G + 255 * delta)));
            int b = Math.Max(0, Math.Min(255, (int)Math.Round(c.B + 255 * delta)));
            return Color.FromArgb(c.A, r, g, b);
        }

        public static Image LoadEmbeddedOrFile(string appDir, string externalFileName, string resourceName)
        {
            try
            {
                string extPath = Path.Combine(appDir, externalFileName);
                if (File.Exists(extPath))
                {
                    using (var fs = new FileStream(extPath, FileMode.Open, FileAccess.Read, FileShare.ReadWrite))
                        return Image.FromStream(fs);
                }
            }
            catch { }

            try
            {
                var asm = Assembly.GetExecutingAssembly();
                using (var s = asm.GetManifestResourceStream(resourceName))
                {
                    if (s != null)
                    {
                        var ms = new MemoryStream();
                        s.CopyTo(ms);
                        ms.Position = 0;
                        return Image.FromStream(ms);
                    }
                }
            }
            catch { }
            return null;
        }
    }

    enum BevelStyle
    {
        Steel,
        Gold3D,
        Blue3D,
        Utility
    }

    sealed class BevelButton : Control
    {
        bool _hover;
        bool _down;
        public BevelStyle Style = BevelStyle.Steel;
        public string Subtitle = "";
        public Font TitleFont;
        public Font SubFont;

        public BevelButton()
        {
            DoubleBuffered = true;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.ResizeRedraw | ControlStyles.OptimizedDoubleBuffer, true);
            Cursor = Cursors.Hand;
            TitleFont = new Font("Tahoma", 9.5f, FontStyle.Bold);
            SubFont = new Font("Tahoma", 8f, FontStyle.Regular);
        }

        protected override void OnMouseEnter(EventArgs e) { _hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { _hover = false; _down = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnMouseDown(MouseEventArgs e) { if (e.Button == MouseButtons.Left) { _down = true; Invalidate(); } base.OnMouseDown(e); }
        protected override void OnMouseUp(MouseEventArgs e) { _down = false; Invalidate(); base.OnMouseUp(e); }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            var r = new Rectangle(0, 0, Width, Height);

            Color c0, c1, c2, c3, borderTop, borderBot, fg, shadow;
            if (!Enabled)
            {
                c0 = Color.FromArgb(46, 52, 66);
                c1 = Color.FromArgb(35, 40, 52);
                c2 = Color.FromArgb(26, 30, 40);
                c3 = Color.FromArgb(32, 37, 48);
                borderTop = Color.FromArgb(62, 70, 88);
                borderBot = Color.FromArgb(20, 24, 32);
                fg = Color.FromArgb(130, 138, 156);
                shadow = Color.FromArgb(140, 0, 0, 0);
            }
            else if (Style == BevelStyle.Gold3D)
            {
                c0 = Color.FromArgb(248, 226, 162);
                c1 = Color.FromArgb(212, 166, 68);
                c2 = Color.FromArgb(166, 120, 31);
                c3 = Color.FromArgb(197, 149, 53);
                borderTop = Color.FromArgb(244, 216, 140);
                borderBot = Color.FromArgb(107, 75, 14);
                fg = Color.FromArgb(20, 14, 4);
                shadow = Color.FromArgb(170, 255, 245, 210);
            }
            else if (Style == BevelStyle.Blue3D)
            {
                c0 = Color.FromArgb(83, 162, 255);
                c1 = Color.FromArgb(35, 116, 224);
                c2 = Color.FromArgb(18, 79, 168);
                c3 = Color.FromArgb(29, 100, 201);
                borderTop = Color.FromArgb(128, 190, 255);
                borderBot = Color.FromArgb(11, 45, 105);
                fg = Color.White;
                shadow = Color.FromArgb(170, 0, 0, 0);
            }
            else if (Style == BevelStyle.Utility)
            {
                c0 = Color.FromArgb(45, 52, 72);
                c1 = Color.FromArgb(35, 41, 58);
                c2 = Color.FromArgb(24, 28, 41);
                c3 = Color.FromArgb(29, 34, 48);
                borderTop = _hover ? Color.FromArgb(223, 184, 92) : Color.FromArgb(72, 82, 110);
                borderBot = borderTop;
                fg = _hover ? Color.FromArgb(248, 223, 160) : Color.FromArgb(240, 238, 232);
                shadow = Color.FromArgb(140, 0, 0, 0);
            }
            else
            {
                c0 = Color.FromArgb(60, 69, 92);
                c1 = Color.FromArgb(37, 43, 59);
                c2 = Color.FromArgb(25, 30, 43);
                c3 = Color.FromArgb(35, 42, 58);
                borderTop = _hover ? Color.FromArgb(223, 184, 92) : Color.FromArgb(76, 85, 110);
                borderBot = Color.FromArgb(18, 22, 32);
                fg = Color.FromArgb(243, 241, 236);
                shadow = Color.FromArgb(190, 0, 0, 0);
            }

            if (Enabled && _hover && !_down)
            {
                c0 = GfxUtil.AdjustBrightness(c0, 0.08f);
                c1 = GfxUtil.AdjustBrightness(c1, 0.08f);
                c2 = GfxUtil.AdjustBrightness(c2, 0.08f);
                c3 = GfxUtil.AdjustBrightness(c3, 0.08f);
            }
            else if (Enabled && _down)
            {
                c0 = GfxUtil.AdjustBrightness(c0, -0.07f);
                c1 = GfxUtil.AdjustBrightness(c1, -0.07f);
                c2 = GfxUtil.AdjustBrightness(c2, -0.05f);
                c3 = GfxUtil.AdjustBrightness(c3, -0.05f);
            }

            GfxUtil.FillGlossy4(g, r, c0, c1, c2, c3);

            // Top inner bevel highlight + bottom inner bevel shadow
            using (var pHi = new Pen(Style == BevelStyle.Gold3D ? Color.FromArgb(190, 255, 255, 255) : Color.FromArgb(80, 255, 255, 255)))
                g.DrawLine(pHi, 1, 1, Width - 2, 1);
            using (var pLo = new Pen(Color.FromArgb(150, 0, 0, 0)))
                g.DrawLine(pLo, 1, Height - 2, Width - 2, Height - 2);

            // Outer frame
            using (var pTop = new Pen(borderTop))
            {
                g.DrawLine(pTop, 0, 0, Width - 1, 0);
                g.DrawLine(pTop, 0, 0, 0, Height - 1);
                g.DrawLine(pTop, Width - 1, 0, Width - 1, Height - 1);
            }
            using (var pBot = new Pen(borderBot))
                g.DrawLine(pBot, 0, Height - 1, Width - 1, Height - 1);

            int yOff = _down ? 1 : 0;
            var sf = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center };

            if (string.IsNullOrEmpty(Subtitle))
            {
                var rSh = new Rectangle(0, 1 + yOff, Width, Height);
                var rTx = new Rectangle(0, yOff, Width, Height);
                using (var bSh = new SolidBrush(shadow)) g.DrawString(Text, TitleFont, bSh, rSh, sf);
                using (var bFg = new SolidBrush(fg)) g.DrawString(Text, TitleFont, bFg, rTx, sf);
            }
            else
            {
                var rTitle = new Rectangle(0, 6 + yOff, Width, Height / 2 + 2);
                var rSub = new Rectangle(0, Height / 2 + 5 + yOff, Width, Height / 2 - 10);
                using (var bSh = new SolidBrush(shadow)) g.DrawString(Text, TitleFont, bSh, new Rectangle(rTitle.X, rTitle.Y + 1, rTitle.Width, rTitle.Height), sf);
                using (var bFg = new SolidBrush(fg)) g.DrawString(Text, TitleFont, bFg, rTitle, sf);
                Color subColor = Enabled ? (Style == BevelStyle.Gold3D ? Color.FromArgb(52, 34, 8) : Color.FromArgb(220, 232, 248)) : Color.FromArgb(115, 122, 138);
                using (var bSub = new SolidBrush(subColor)) g.DrawString(Subtitle, SubFont, bSub, rSub, sf);
            }
        }
    }

    sealed class NavTabButton : Control
    {
        bool _hover;
        public bool IsActive;
        public PortalTheme Theme;

        public NavTabButton(PortalTheme theme)
        {
            Theme = theme;
            DoubleBuffered = true;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.ResizeRedraw | ControlStyles.OptimizedDoubleBuffer, true);
            Cursor = Cursors.Hand;
            Font = new Font("Tahoma", 9.5f, FontStyle.Bold);
        }

        protected override void OnMouseEnter(EventArgs e) { _hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { _hover = false; Invalidate(); base.OnMouseLeave(e); }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            var r = new Rectangle(0, 0, Width, Height);

            if (IsActive)
            {
                GfxUtil.FillGlossy4(g, r, Theme.NavActiveGrad[0], Theme.NavActiveGrad[1], Theme.NavActiveGrad[2], Theme.NavActiveGrad[3]);
                using (var pHi = new Pen(Color.FromArgb(140, 255, 255, 255))) g.DrawLine(pHi, 0, 0, Width - 1, 0);
            }
            else
            {
                GfxUtil.FillGlossy4(g, r, Theme.NavGrad[0], Theme.NavGrad[1], Theme.NavGrad[2], Theme.NavGrad[3]);
                if (_hover)
                {
                    using (var br = new SolidBrush(Color.FromArgb(Theme.IsLight ? 28 : 22, 255, 255, 255)))
                        g.FillRectangle(br, r);
                }
            }

            // Right bevel divider
            using (var pDiv = new Pen(Theme.Divider)) g.DrawLine(pDiv, Width - 1, 0, Width - 1, Height - 1);
            using (var pLit = new Pen(Color.FromArgb(18, 255, 255, 255))) g.DrawLine(pLit, 0, 0, 0, Height - 1);

            Color fg;
            Color sh;
            if (IsActive)
            {
                fg = Theme.IsLight ? Color.White : Color.FromArgb(11, 12, 16);
                sh = Theme.IsLight ? Color.FromArgb(130, 0, 0, 0) : Color.FromArgb(120, 255, 255, 255);
            }
            else
            {
                fg = _hover ? Theme.GoldHi : Theme.Ink;
                sh = Theme.IsLight ? Color.FromArgb(180, 255, 255, 255) : Color.FromArgb(170, 0, 0, 0);
            }

            var sf = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center };
            using (var bSh = new SolidBrush(sh)) g.DrawString(Text, Font, bSh, new Rectangle(0, 1, Width, Height), sf);
            using (var bFg = new SolidBrush(fg)) g.DrawString(Text, Font, bFg, r, sf);
        }
    }

    sealed class RetroGaugeBar : Control
    {
        int _value;
        public Color[] FillGrad = new[] { Color.FromArgb(83, 162, 255), Color.FromArgb(35, 116, 224), Color.FromArgb(18, 79, 168), Color.FromArgb(29, 100, 201) };
        public Color TrackColor = Color.FromArgb(12, 14, 20);
        public Color BorderColor = Color.FromArgb(49, 55, 73);

        public RetroGaugeBar()
        {
            DoubleBuffered = true;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.ResizeRedraw | ControlStyles.OptimizedDoubleBuffer, true);
            Height = 14;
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
            var g = e.Graphics;
            var r = new Rectangle(0, 0, Width, Height);
            using (var br = new SolidBrush(TrackColor)) g.FillRectangle(br, r);

            // Subtle retro scanlines inside track
            using (var pGrid = new Pen(Color.FromArgb(18, 255, 255, 255)))
            {
                for (int x = 8; x < Width - 2; x += 8)
                    g.DrawLine(pGrid, x, 1, x, Height - 2);
            }

            int fillW = (int)Math.Round((Width - 2) * (_value / 100.0));
            if (fillW > 0)
            {
                var fr = new Rectangle(1, 1, fillW, Height - 2);
                GfxUtil.FillGlossy4(g, fr, FillGrad[0], FillGrad[1], FillGrad[2], FillGrad[3]);
                // Subtle segmented LED notches over fill
                using (var pSeg = new Pen(Color.FromArgb(40, 0, 0, 0)))
                {
                    for (int x = 9; x < fillW; x += 8)
                        g.DrawLine(pSeg, x, 1, x, Height - 2);
                }
                using (var pHi = new Pen(Color.FromArgb(110, 255, 255, 255)))
                    g.DrawLine(pHi, 1, 1, fillW, 1);
            }

            using (var pOut = new Pen(BorderColor))
                g.DrawRectangle(pOut, 0, 0, Width - 1, Height - 1);
        }
    }

    sealed class TickerPanel : Control
    {
        public string TickerText = "";
        public PortalTheme Theme;
        int _offset;
        bool _paused;
        readonly System.Windows.Forms.Timer _timer = new System.Windows.Forms.Timer();

        public TickerPanel(PortalTheme theme)
        {
            Theme = theme;
            DoubleBuffered = true;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.ResizeRedraw | ControlStyles.OptimizedDoubleBuffer, true);
            Font = new Font("Tahoma", 8.5f, FontStyle.Regular);
            _timer.Interval = 33;
            _timer.Tick += delegate
            {
                if (!_paused && !string.IsNullOrEmpty(TickerText))
                {
                    _offset -= 1;
                    Invalidate();
                }
            };
            _timer.Start();
        }

        public void ResetScroll()
        {
            _offset = 16;
            Invalidate();
        }

        protected override void OnMouseEnter(EventArgs e) { _paused = true; base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { _paused = false; base.OnMouseLeave(e); }

        protected override void Dispose(bool disposing)
        {
            if (disposing) _timer.Dispose();
            base.Dispose(disposing);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            Color bg = Theme.IsLight ? Color.FromArgb(29, 36, 52) : Color.FromArgb(11, 13, 20);
            using (var br = new SolidBrush(bg)) g.FillRectangle(br, ClientRectangle);

            // Top/bottom borders
            using (var p = new Pen(Theme.BorderMain))
            {
                g.DrawLine(p, 0, 0, Width, 0);
                g.DrawLine(p, 0, Height - 1, Width, Height - 1);
            }

            // Left gold OFFICIAL badge (76px wide)
            var badgeRect = new Rectangle(0, 1, 76, Height - 2);
            using (var bGrad = new LinearGradientBrush(badgeRect, Color.FromArgb(216, 174, 80), Color.FromArgb(153, 113, 32), 90f))
                g.FillRectangle(bGrad, badgeRect);
            using (var pBlk = new Pen(Color.Black))
                g.DrawLine(pBlk, badgeRect.Right, 1, badgeRect.Right, Height - 2);
            using (var fBadge = new Font("Consolas", 8.5f, FontStyle.Bold))
            using (var bTxt = new SolidBrush(Color.FromArgb(10, 11, 14)))
            {
                var sf = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center };
                g.DrawString("OFFICIAL", fBadge, bTxt, badgeRect, sf);
            }

            // Clipped scrolling text area
            var trackRect = new Rectangle(badgeRect.Right + 10, 1, Math.Max(10, Width - badgeRect.Right - 18), Height - 2);
            g.SetClip(trackRect);
            if (!string.IsNullOrEmpty(TickerText))
            {
                var sz = TextRenderer.MeasureText(g, TickerText, Font, new Size(int.MaxValue, Height), TextFormatFlags.NoPadding);
                int textW = Math.Max(100, sz.Width);
                if (_offset < -textW - 40) _offset = trackRect.Width;
                using (var bInk = new SolidBrush(Color.FromArgb(214, 217, 227)))
                {
                    int y = (Height - sz.Height) / 2;
                    g.DrawString(TickerText, Font, bInk, trackRect.Left + _offset, y);
                }
            }
            g.ResetClip();
        }
    }

    sealed class HeroBannerPanel : Control
    {
        public Image HeroImage;
        public string Title = "RAN REBIRTH";
        public string Subtitle = "OFFICIAL 64-BIT · EP.10";
        public string StatusBadge = "READY TO PLAY";
        public Color StatusBadgeColor = Color.FromArgb(68, 230, 138);

        public HeroBannerPanel()
        {
            DoubleBuffered = true;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.ResizeRedraw | ControlStyles.OptimizedDoubleBuffer, true);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;

            var r = new Rectangle(0, 0, Width, Height);
            using (var bBg = new SolidBrush(Color.FromArgb(9, 10, 14))) g.FillRectangle(bBg, r);

            if (HeroImage != null)
            {
                g.DrawImage(HeroImage, r);
            }

            // Left cinematic dark fade for sharp HUD readability
            var leftGradRect = new Rectangle(0, 0, (int)(Width * 0.56), Height);
            using (var br = new LinearGradientBrush(leftGradRect, Color.FromArgb(205, 8, 10, 16), Color.FromArgb(0, 8, 10, 16), 0f))
                g.FillRectangle(br, leftGradRect);

            // Bottom vignette fade
            var botGradRect = new Rectangle(0, Height - 76, Width, 76);
            using (var br = new LinearGradientBrush(botGradRect, Color.FromArgb(0, 8, 10, 16), Color.FromArgb(225, 8, 10, 16), 90f))
                g.FillRectangle(br, botGradRect);

            // Top subtle vignette
            var topGradRect = new Rectangle(0, 0, Width, 42);
            using (var br = new LinearGradientBrush(topGradRect, Color.FromArgb(145, 8, 10, 16), Color.FromArgb(0, 8, 10, 16), 90f))
                g.FillRectangle(br, topGradRect);

            // Top-left Mission HUD
            using (var fSub = new Font("Consolas", 8.5f, FontStyle.Bold))
            using (var bGold = new SolidBrush(Color.FromArgb(223, 184, 92)))
                g.DrawString(Subtitle, fSub, bGold, 18, 16);

            using (var fMain = new Font("Georgia", 22f, FontStyle.Bold))
            using (var bSh = new SolidBrush(Color.FromArgb(210, 0, 0, 0)))
            using (var bHi = new SolidBrush(Color.FromArgb(248, 223, 160)))
            {
                g.DrawString(Title, fMain, bSh, 19, 34);
                g.DrawString(Title, fMain, bHi, 18, 33);
            }

            // Gold accent hairline under title
            using (var brLine = new LinearGradientBrush(new Rectangle(18, 72, 220, 2), Color.FromArgb(223, 184, 92), Color.FromArgb(0, 223, 184, 92), 0f))
                g.FillRectangle(brLine, 18, 72, 220, 2);

            using (var fDesc = new Font("Tahoma", 8.5f, FontStyle.Regular))
            using (var bInk = new SolidBrush(Color.FromArgb(214, 220, 232)))
                g.DrawString("Classic MMORPG Portal · 64-Bit Native Engine", fDesc, bInk, 18, 80);

            // Top-right 64-BIT badge + 5 Golden Stars
            var badgeR = new Rectangle(Width - 134, 14, 116, 22);
            using (var bFill = new SolidBrush(Color.FromArgb(210, 14, 36, 71))) g.FillRectangle(bFill, badgeR);
            using (var pBd = new Pen(Color.FromArgb(54, 136, 240))) g.DrawRectangle(pBd, badgeR);
            using (var fTag = new Font("Consolas", 8.5f, FontStyle.Bold))
            using (var bTag = new SolidBrush(Color.FromArgb(153, 205, 255)))
            {
                var sf = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center };
                g.DrawString("64-BIT EDITION", fTag, bTag, badgeR, sf);
            }
            using (var fStar = new Font("Segoe UI Symbol", 10f, FontStyle.Bold))
            using (var bStar = new SolidBrush(Color.FromArgb(248, 210, 110)))
            {
                var sfR = new StringFormat { Alignment = StringAlignment.Far };
                g.DrawString("★ ★ ★ ★ ★", fStar, bStar, new Rectangle(Width - 150, 40, 132, 22), sfR);
            }

            // Bottom-left release strip
            using (var fRel = new Font("Consolas", 8f, FontStyle.Regular))
            using (var bRel = new SolidBrush(Color.FromArgb(180, 190, 210)))
                g.DrawString("WINDOWS 10/11 64-BIT  ·  SHA-256 AUTO-PATCH  ·  ANTI-ROLLBACK", fRel, bRel, 18, Height - 24);

            // Bottom-right status chip
            var stR = new Rectangle(Width - 168, Height - 32, 150, 22);
            using (var bFill = new SolidBrush(Color.FromArgb(215, 10, 14, 22))) g.FillRectangle(bFill, stR);
            using (var pBd = new Pen(StatusBadgeColor)) g.DrawRectangle(pBd, stR);
            using (var bDot = new SolidBrush(StatusBadgeColor)) g.FillRectangle(bDot, stR.X + 8, stR.Y + 7, 7, 7);
            using (var fSt = new Font("Consolas", 8f, FontStyle.Bold))
            using (var bSt = new SolidBrush(Color.FromArgb(236, 234, 228)))
                g.DrawString(StatusBadge, fSt, bSt, stR.X + 20, stR.Y + 4);
        }
    }

    sealed class SettingsModal : Form
    {
        readonly TextBox _patchUrlBox = new TextBox();
        readonly TextBox _manifestUrlBox = new TextBox();
        readonly TextBox _hostBox = new TextBox();
        readonly TextBox _portBox = new TextBox();
        readonly TextBox _webBox = new TextBox();
        readonly TextBox _topupBox = new TextBox();
        readonly TextBox _discordBox = new TextBox();
        readonly TextBox _argsBox = new TextBox();
        readonly LauncherConfig _cfg;
        readonly string _appDir;
        readonly PortalTheme _theme;

        public SettingsModal(string appDir, LauncherConfig cfg, PortalTheme theme)
        {
            _appDir = appDir;
            _cfg = cfg;
            _theme = theme;

            Text = "ตั้งค่า RAN REBIRTH Launcher";
            Size = new Size(520, 456);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.None;
            BackColor = theme.BoxBg;
            ForeColor = theme.Ink;
            DoubleBuffered = true;

            int y = 46;
            AddField("Patch Base URL:", _patchUrlBox, cfg.patchBaseUrl, ref y);
            AddField("Manifest JSON URL:", _manifestUrlBox, cfg.manifestUrl, ref y);
            AddField("Login Server IP:", _hostBox, cfg.loginHost, ref y);
            AddField("Login Server Port:", _portBox, cfg.loginPort.ToString(), ref y);
            AddField("Game Launch Args:", _argsBox, cfg.gameArgs, ref y);
            AddField("Website URL:", _webBox, cfg.websiteUrl, ref y);
            AddField("Top-Up URL:", _topupBox, cfg.topupUrl, ref y);
            AddField("Discord URL:", _discordBox, cfg.discordUrl, ref y);

            var openDirBtn = new BevelButton
            {
                Text = "เปิดโฟลเดอร์เกม",
                Style = BevelStyle.Steel,
                Location = new Point(20, 404),
                Size = new Size(138, 34)
            };
            openDirBtn.Click += delegate
            {
                try { Process.Start("explorer.exe", _appDir); } catch { }
            };
            Controls.Add(openDirBtn);

            var saveBtn = new BevelButton
            {
                Text = "บันทึกการตั้งค่า",
                Style = BevelStyle.Gold3D,
                Location = new Point(260, 404),
                Size = new Size(134, 34)
            };
            saveBtn.Click += delegate { SaveAndClose(); };
            Controls.Add(saveBtn);

            var cancelBtn = new BevelButton
            {
                Text = "ปิด",
                Style = BevelStyle.Steel,
                Location = new Point(404, 404),
                Size = new Size(96, 34)
            };
            cancelBtn.Click += delegate { DialogResult = DialogResult.Cancel; Close(); };
            Controls.Add(cancelBtn);

            var closeTop = new BevelButton
            {
                Text = "×",
                Style = BevelStyle.Utility,
                Location = new Point(Width - 32, 6),
                Size = new Size(24, 22)
            };
            closeTop.Click += delegate { DialogResult = DialogResult.Cancel; Close(); };
            Controls.Add(closeTop);
        }

        void AddField(string label, TextBox box, string value, ref int y)
        {
            var lbl = new Label
            {
                Text = label,
                ForeColor = _theme.Ink2,
                BackColor = Color.Transparent,
                Font = new Font("Tahoma", 8.5f, FontStyle.Bold),
                Location = new Point(20, y + 4),
                Size = new Size(135, 20)
            };
            box.Text = value ?? "";
            box.BackColor = _theme.BoxInset;
            box.ForeColor = _theme.Ink;
            box.BorderStyle = BorderStyle.FixedSingle;
            box.Font = new Font("Consolas", 9f);
            box.Location = new Point(160, y);
            box.Size = new Size(340, 24);
            Controls.Add(lbl);
            Controls.Add(box);
            y += 42;
        }

        void SaveAndClose()
        {
            _cfg.patchBaseUrl = _patchUrlBox.Text.Trim();
            _cfg.manifestUrl = _manifestUrlBox.Text.Trim();
            _cfg.loginHost = _hostBox.Text.Trim();
            int p;
            if (int.TryParse(_portBox.Text.Trim(), out p) && p > 0 && p <= 65535) _cfg.loginPort = p;
            _cfg.gameArgs = _argsBox.Text.Trim();
            _cfg.websiteUrl = _webBox.Text.Trim();
            _cfg.topupUrl = _topupBox.Text.Trim();
            _cfg.discordUrl = _discordBox.Text.Trim();

            try
            {
                var js = new JavaScriptSerializer();
                string cfgPath = Path.Combine(_appDir, "launcher.json");
                File.WriteAllText(cfgPath, js.Serialize(_cfg), new UTF8Encoding(false));
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, "บันทึก launcher.json ไม่สำเร็จ: " + ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            }
            DialogResult = DialogResult.OK;
            Close();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;
            var titleR = new Rectangle(0, 0, Width, 34);
            GfxUtil.FillGlossy4(g, titleR, _theme.BarGrad[0], _theme.BarGrad[1], _theme.BarGrad[2], _theme.BarGrad[3]);
            GfxUtil.DrawPipSquare(g, 12, 13, _theme.GoldHi, _theme.Gold);
            using (var f = new Font("Tahoma", 9.5f, FontStyle.Bold))
            using (var b = new SolidBrush(_theme.Ink))
                g.DrawString("ตั้งค่า RAN REBIRTH LAUNCHER (launcher.json)", f, b, 28, 9);

            using (var pGold = new Pen(_theme.BorderGold, 2))
                g.DrawRectangle(pGold, 1, 1, Width - 2, Height - 2);
            using (var pDiv = new Pen(_theme.BorderMain))
                g.DrawLine(pDiv, 2, 34, Width - 3, 34);
        }
    }

    sealed class LauncherForm : Form
    {
        [DllImport("user32.dll")] static extern bool ReleaseCapture();
        [DllImport("user32.dll")] static extern IntPtr SendMessage(IntPtr hWnd, int msg, int wParam, int lParam);
        const int WM_NCLBUTTONDOWN = 0xA1;
        const int HTCAPTION = 0x2;

        readonly string _appDir;
        readonly LauncherConfig _cfg;
        PortalTheme _theme = PortalTheme.DarkSteel();

        readonly Image _heroImg;
        readonly Image _logoMark;

        // UI components
        readonly HeroBannerPanel _heroPanel = new HeroBannerPanel();
        readonly TickerPanel _tickerPanel;
        readonly RichTextBox _newsBox = new RichTextBox();
        readonly RetroGaugeBar _fileBar = new RetroGaugeBar();
        readonly RetroGaugeBar _totalBar = new RetroGaugeBar();
        readonly BevelButton _playBtn = new BevelButton();
        readonly BevelButton _repairBtn = new BevelButton();
        readonly BevelButton _settingsBtn = new BevelButton();
        readonly BevelButton _themeBtn = new BevelButton();
        readonly BevelButton _minBtn = new BevelButton();
        readonly BevelButton _closeBtn = new BevelButton();
        readonly List<NavTabButton> _navTabs = new List<NavTabButton>();

        // State fields rendered via crisp GDI+ chrome
        string _patchVersionText = "CHECKING...";
        string _serverOnlineText = "กำลังเชื่อมต่อ...";
        bool? _serverOnline;
        string _fileStatusText = "พร้อมตรวจสอบไฟล์เกม (SHA-256)";
        string _totalStatusText = "ความคืบหน้ารวม: 0%";
        int _filePct;
        int _totalPct;

        CancellationTokenSource _cts;
        bool _busy;

        // Layout constants (920 x 628)
        const int W = 920;
        const int H = 628;
        const int UTIL_H = 28;
        const int HEADER_H = 56;
        const int HERO_Y = UTIL_H + HEADER_H;       // 84
        const int HERO_H = 224;
        const int TICKER_Y = HERO_Y + HERO_H;       // 308
        const int TICKER_H = 28;
        const int BODY_Y = TICKER_Y + TICKER_H;     // 336
        const int BODY_H = 198;
        const int FOOTER_Y = BODY_Y + BODY_H;       // 534
        const int FOOTER_H = H - FOOTER_Y;          // 94

        public LauncherForm(string appDir, LauncherConfig cfg)
        {
            _appDir = appDir;
            _cfg = cfg;

            _heroImg = GfxUtil.LoadEmbeddedOrFile(appDir, "launcher_bg.jpg", "GSLauncher.hero-rebirth.jpg");
            _logoMark = GfxUtil.LoadEmbeddedOrFile(appDir, "launcher_logo.png", "GSLauncher.logo-mark.png");

            Text = _cfg.serverName + " — Official Launcher";
            ClientSize = new Size(W, H);
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.None;
            DoubleBuffered = true;
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer, true);
            Font = new Font("Tahoma", 9f);

            // Top utility strip buttons (right-aligned)
            _themeBtn.Text = "DARK / SILVER";
            _themeBtn.Style = BevelStyle.Utility;
            _themeBtn.TitleFont = new Font("Consolas", 7.5f, FontStyle.Bold);
            _themeBtn.Location = new Point(W - 156, 4);
            _themeBtn.Size = new Size(92, 20);
            _themeBtn.Click += delegate { ToggleTheme(); };
            Controls.Add(_themeBtn);

            _minBtn.Text = "—";
            _minBtn.Style = BevelStyle.Utility;
            _minBtn.TitleFont = new Font("Tahoma", 8f, FontStyle.Bold);
            _minBtn.Location = new Point(W - 58, 4);
            _minBtn.Size = new Size(24, 20);
            _minBtn.Click += delegate { WindowState = FormWindowState.Minimized; };
            Controls.Add(_minBtn);

            _closeBtn.Text = "×";
            _closeBtn.Style = BevelStyle.Utility;
            _closeBtn.TitleFont = new Font("Tahoma", 9.5f, FontStyle.Bold);
            _closeBtn.Location = new Point(W - 30, 4);
            _closeBtn.Size = new Size(24, 20);
            _closeBtn.Click += delegate { Close(); };
            Controls.Add(_closeBtn);

            // Header Navigation Tabs (classic 2004 portal nav)
            int navX = 248;
            AddNavTab("หน้าแรก", 98, true, ref navX, delegate { /* Active home view */ });
            AddNavTab("คู่มือเกม", 98, false, ref navX, delegate { OpenUrlOrHint(string.IsNullOrWhiteSpace(_cfg.guideUrl) ? _cfg.websiteUrl : _cfg.guideUrl, "คู่มือเกม"); });
            AddNavTab("เว็บไซต์", 96, false, ref navX, delegate { OpenUrlOrHint(_cfg.websiteUrl, "เว็บไซต์หลัก"); });
            AddNavTab("เติมเงิน", 96, false, ref navX, delegate { OpenUrlOrHint(string.IsNullOrWhiteSpace(_cfg.topupUrl) ? _cfg.websiteUrl : _cfg.topupUrl, "หน้าเติมเงิน"); });
            AddNavTab("Discord", 96, false, ref navX, delegate { OpenUrlOrHint(_cfg.discordUrl, "Discord"); });
            AddNavTab("ตั้งค่า", 92, false, ref navX, delegate { OpenSettings(); });

            // Hero Key Visual Banner
            _heroPanel.HeroImage = _heroImg;
            _heroPanel.Title = string.IsNullOrWhiteSpace(_cfg.serverName) ? "RAN REBIRTH" : _cfg.serverName.ToUpperInvariant();
            _heroPanel.Subtitle = string.IsNullOrWhiteSpace(_cfg.subtitle) ? "OFFICIAL 64-BIT · EP.10" : _cfg.subtitle;
            _heroPanel.Location = new Point(1, HERO_Y);
            _heroPanel.Size = new Size(W - 2, HERO_H);
            _heroPanel.MouseDown += DragMouseDown;
            Controls.Add(_heroPanel);

            // Classic Y2K Marquee News Ticker
            _tickerPanel = new TickerPanel(_theme);
            _tickerPanel.TickerText = _cfg.tickerText;
            _tickerPanel.Location = new Point(1, TICKER_Y);
            _tickerPanel.Size = new Size(W - 2, TICKER_H);
            Controls.Add(_tickerPanel);

            // Left sidebar action buttons (under SERVER STATUS LCD box)
            _repairBtn.Text = "ตรวจสอบ / ซ่อมไฟล์";
            _repairBtn.Style = BevelStyle.Blue3D;
            _repairBtn.TitleFont = new Font("Tahoma", 8.5f, FontStyle.Bold);
            _repairBtn.Location = new Point(14, BODY_Y + 150);
            _repairBtn.Size = new Size(150, 34);
            _repairBtn.Click += async delegate { await RunPatchAsync(true); };
            Controls.Add(_repairBtn);

            _settingsBtn.Text = "ตั้งค่า / โฟลเดอร์";
            _settingsBtn.Style = BevelStyle.Steel;
            _settingsBtn.TitleFont = new Font("Tahoma", 8.5f, FontStyle.Bold);
            _settingsBtn.Location = new Point(170, BODY_Y + 150);
            _settingsBtn.Size = new Size(112, 34);
            _settingsBtn.Click += delegate { OpenSettings(); };
            Controls.Add(_settingsBtn);

            // Right news / patch log box inside the right win-box (x=294, y=BODY_Y+12, w=612, h=172)
            _newsBox.ReadOnly = true;
            _newsBox.ScrollBars = RichTextBoxScrollBars.Vertical;
            _newsBox.BorderStyle = BorderStyle.None;
            _newsBox.DetectUrls = false;
            _newsBox.Font = new Font("Tahoma", 9f);
            _newsBox.Location = new Point(306, BODY_Y + 48);
            _newsBox.Size = new Size(588, 126);
            Controls.Add(_newsBox);

            // Bottom Footer Deck: 2 Retro Gauges + Big Gold 3D GAME START Button
            _fileBar.Location = new Point(18, FOOTER_Y + 28);
            _fileBar.Size = new Size(588, 14);
            _fileBar.FillGrad = new[] { Color.FromArgb(83, 162, 255), Color.FromArgb(35, 116, 224), Color.FromArgb(18, 79, 168), Color.FromArgb(29, 100, 201) };
            Controls.Add(_fileBar);

            _totalBar.Location = new Point(18, FOOTER_Y + 66);
            _totalBar.Size = new Size(588, 16);
            _totalBar.FillGrad = new[] { Color.FromArgb(248, 226, 162), Color.FromArgb(212, 166, 68), Color.FromArgb(166, 120, 31), Color.FromArgb(197, 149, 53) };
            Controls.Add(_totalBar);

            _playBtn.Text = "▶  GAME START";
            _playBtn.Subtitle = "เข้าสู่เกม RAN REBIRTH 64-BIT";
            _playBtn.Style = BevelStyle.Gold3D;
            _playBtn.TitleFont = new Font("Georgia", 13.5f, FontStyle.Bold);
            _playBtn.SubFont = new Font("Tahoma", 8f, FontStyle.Bold);
            _playBtn.Location = new Point(622, FOOTER_Y + 14);
            _playBtn.Size = new Size(282, 66);
            _playBtn.Click += delegate { LaunchGame(); };
            Controls.Add(_playBtn);

            MouseDown += DragMouseDown;

            ApplyTheme();

            Shown += async delegate
            {
                AppendWelcomeBanner();
                CheckServerAsync();
                await RunPatchAsync(false);
            };
            FormClosing += delegate
            {
                if (_cts != null) _cts.Cancel();
            };
        }

        void AddNavTab(string title, int width, bool active, ref int x, EventHandler onClick)
        {
            var tab = new NavTabButton(_theme)
            {
                Text = title,
                IsActive = active,
                Location = new Point(x, UTIL_H),
                Size = new Size(width, HEADER_H - 2)
            };
            tab.Click += onClick;
            _navTabs.Add(tab);
            Controls.Add(tab);
            x += width;
        }

        void DragMouseDown(object sender, MouseEventArgs e)
        {
            if (e.Button == MouseButtons.Left)
            {
                ReleaseCapture();
                SendMessage(Handle, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            }
        }

        public void EnableSilverMode()
        {
            _theme = PortalTheme.SilverChrome();
            ApplyTheme();
        }

        void ToggleTheme()
        {
            _theme = _theme.IsLight ? PortalTheme.DarkSteel() : PortalTheme.SilverChrome();
            ApplyTheme();
        }

        void ApplyTheme()
        {
            BackColor = _theme.ShellBg;
            ForeColor = _theme.Ink;
            _tickerPanel.Theme = _theme;
            _tickerPanel.Invalidate();
            foreach (var t in _navTabs) { t.Theme = _theme; t.Invalidate(); }

            _newsBox.BackColor = _theme.BoxInset;
            _newsBox.ForeColor = _theme.Ink;
            if (_newsBox.TextLength > 0)
            {
                int oldStart = _newsBox.SelectionStart;
                _newsBox.SelectAll();
                _newsBox.SelectionColor = _theme.Ink;
                _newsBox.Select(oldStart, 0);
            }

            _fileBar.TrackColor = _theme.BoxInset;
            _fileBar.BorderColor = _theme.BorderMain;
            _fileBar.Invalidate();

            _totalBar.TrackColor = _theme.BoxInset;
            _totalBar.BorderColor = _theme.BorderMain;
            _totalBar.Invalidate();

            Invalidate();
        }

        void OpenSettings()
        {
            using (var dlg = new SettingsModal(_appDir, _cfg, _theme))
            {
                if (dlg.ShowDialog(this) == DialogResult.OK)
                {
                    Log("บันทึกการตั้งค่า launcher.json เรียบร้อย — กำลังตรวจสอบสถานะเซิร์ฟเวอร์ใหม่...");
                    CheckServerAsync();
                }
            }
        }

        void OpenUrlOrHint(string url, string label)
        {
            if (string.IsNullOrWhiteSpace(url))
            {
                Log("ยังไม่ได้ตั้งค่าลิงก์ " + label + " — กด 'ตั้งค่า Launcher' เพื่อเพิ่ม URL ได้ทันที");
                return;
            }
            try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); } catch { }
        }

        void AppendWelcomeBanner()
        {
            AppendColored("» ", _theme.Gold);
            AppendColored("ยินดีต้อนรับสู่ RAN REBIRTH OFFICIAL 64-BIT — ระบบอัปเดตอัตโนมัติ (SHA-256)" + Environment.NewLine, _theme.Ink);
            AppendColored("» ", _theme.Sapphire);
            AppendColored("Anti-Rollback AutoSave ทุก 2 นาที · AI Farm System · 64-Bit Native Client" + Environment.NewLine, _theme.Ink2);
        }

        void AppendColored(string text, Color color)
        {
            if (InvokeRequired) { BeginInvoke(new Action<string, Color>(AppendColored), text, color); return; }
            _newsBox.SelectionStart = _newsBox.TextLength;
            _newsBox.SelectionLength = 0;
            _newsBox.SelectionColor = color;
            _newsBox.AppendText(text);
            _newsBox.SelectionColor = _theme.Ink;
            _newsBox.ScrollToCaret();
        }

        void Log(string line)
        {
            if (InvokeRequired) { BeginInvoke(new Action<string>(Log), line); return; }
            AppendColored("[" + DateTime.Now.ToString("HH:mm:ss") + "] ", _theme.Ink3);
            Color msgCol = _theme.Ink;
            if (line.Contains("สำเร็จ") || line.Contains("พร้อมเข้าเกม") || line.Contains("ตรงกับแพตช์ล่าสุด"))
                msgCol = _theme.LedGreen;
            else if (line.Contains("ไม่ได้") || line.Contains("ยกเลิก"))
                msgCol = _theme.Gold;
            AppendColored(line + Environment.NewLine, msgCol);
        }

        void SetUiBusy(bool busy)
        {
            _busy = busy;
            _playBtn.Enabled = !busy;
            _repairBtn.Enabled = !busy;
            _heroPanel.StatusBadge = busy ? "UPDATING FILES..." : "READY TO PLAY";
            _heroPanel.StatusBadgeColor = busy ? Color.FromArgb(223, 184, 92) : Color.FromArgb(68, 230, 138);
            _heroPanel.Invalidate();
        }

        void RefreshChrome()
        {
            if (InvokeRequired) { BeginInvoke(new Action(RefreshChrome)); return; }
            Invalidate();
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.ClearTypeGridFit;

            // 1. Main Shell Background + subtle 2004 tiled steel grid
            using (var br = new SolidBrush(_theme.ShellBg)) g.FillRectangle(br, ClientRectangle);
            using (var pGrid = new Pen(Color.FromArgb(_theme.IsLight ? 10 : 8, 255, 255, 255)))
            {
                for (int y = BODY_Y; y < FOOTER_Y; y += 4)
                    g.DrawLine(pGrid, 1, y, W - 2, y);
            }

            // 2. Top Utility Micro-Bar (0..28)
            var utilRect = new Rectangle(1, 1, W - 2, UTIL_H - 1);
            using (var bUtil = new SolidBrush(_theme.UtilBg)) g.FillRectangle(bUtil, utilRect);
            Color ledCol = _serverOnline == true ? _theme.LedGreen : (_serverOnline == false ? _theme.LedRed : _theme.Gold);
            // Glow behind LED
            using (var bGlow = new SolidBrush(Color.FromArgb(70, ledCol))) g.FillRectangle(bGlow, 10, 8, 11, 11);
            using (var bLed = new SolidBrush(ledCol)) g.FillRectangle(bLed, 12, 10, 7, 7);

            string topStatus = _serverOnline == true ? "SERVER ONLINE" : (_serverOnline == false ? "SERVER OFFLINE" : "CHECKING SERVER...");
            using (var fUtilB = new Font("Tahoma", 8f, FontStyle.Bold))
            using (var fUtil = new Font("Consolas", 8f, FontStyle.Regular))
            using (var bUtilFg = new SolidBrush(_theme.UtilInk))
            using (var bWhite = new SolidBrush(Color.FromArgb(236, 234, 228)))
            using (var bGoldU = new SolidBrush(Color.FromArgb(248, 223, 160)))
            {
                string brandUtil = "RAN REBIRTH OFFICIAL";
                g.DrawString(brandUtil, fUtilB, bWhite, 26, 7);
                int brandW = TextRenderer.MeasureText(brandUtil, fUtilB).Width;
                g.DrawString("· 64-BIT EDITION · " + topStatus, fUtil, bUtilFg, 26 + brandW + 4, 7);

                var sfR = new StringFormat { Alignment = StringAlignment.Far };
                g.DrawString("PATCH " + _patchVersionText, fUtil, bGoldU, new Rectangle(W - 350, 7, 184, 16), sfR);
            }
            using (var pDiv = new Pen(_theme.BorderMain)) g.DrawLine(pDiv, 1, UTIL_H - 1, W - 2, UTIL_H - 1);

            // 3. Metallic Glossy Beveled Header Bar (28..84)
            var headRect = new Rectangle(1, UTIL_H, W - 2, HEADER_H - 2);
            GfxUtil.FillGlossy4(g, headRect, _theme.NavGrad[0], _theme.NavGrad[1], _theme.NavGrad[2], _theme.NavGrad[3]);
            using (var pHi = new Pen(_theme.BevelHi)) g.DrawLine(pHi, 1, UTIL_H, W - 2, UTIL_H);

            // Brand logo + text
            if (_logoMark != null)
            {
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                g.DrawImage(_logoMark, 12, UTIL_H + 7, 40, 40);
            }
            using (var fBrand = new Font("Georgia", 13.5f, FontStyle.Bold))
            using (var fSub = new Font("Consolas", 7.5f, FontStyle.Bold))
            using (var bSh = new SolidBrush(_theme.IsLight ? Color.White : Color.FromArgb(190, 0, 0, 0)))
            using (var bGold = new SolidBrush(_theme.IsLight ? Color.FromArgb(22, 29, 46) : _theme.GoldHi))
            using (var bSap = new SolidBrush(_theme.SapphireHi))
            {
                g.DrawString(_cfg.serverName.ToUpperInvariant(), fBrand, bSh, 61, UTIL_H + 10);
                g.DrawString(_cfg.serverName.ToUpperInvariant(), fBrand, bGold, 60, UTIL_H + 9);
                g.DrawString("OFFICIAL LAUNCHER", fSub, bSap, 61, UTIL_H + 32);
            }
            // Brand right divider
            using (var pDiv = new Pen(_theme.Divider)) g.DrawLine(pDiv, 247, UTIL_H, 247, UTIL_H + HEADER_H - 2);
            // Gold 2px bottom accent border under header
            using (var pGold = new Pen(_theme.BorderGold, 2)) g.DrawLine(pGold, 1, HERO_Y - 1, W - 2, HERO_Y - 1);

            // 4. Body Left Win-Box: SERVER STATUS LCD MONITOR (x=14, y=BODY_Y+12, w=268, h=132)
            var statusBox = new Rectangle(14, BODY_Y + 12, 268, 132);
            DrawWinBox(g, statusBox, "SERVER STATUS", false, _serverOnline == true ? "ON" : (_serverOnline == false ? "OFF" : "..."),
                _serverOnline == true ? Color.FromArgb(13, 47, 33) : Color.FromArgb(54, 40, 12),
                _serverOnline == true ? Color.FromArgb(46, 184, 118) : _theme.BorderGold,
                _serverOnline == true ? Color.FromArgb(122, 242, 178) : _theme.GoldHi);

            // Inset LCD inside SERVER STATUS box
            var lcdRect = new Rectangle(statusBox.X + 8, statusBox.Y + 34, statusBox.Width - 16, statusBox.Height - 42);
            using (var bLcd = new SolidBrush(_theme.BoxInset)) g.FillRectangle(bLcd, lcdRect);
            using (var pLcd = new Pen(_theme.Divider)) g.DrawRectangle(pLcd, lcdRect);

            DrawLcdRow(g, lcdRect, 0, "LOGIN SERVER", _serverOnlineText, ledCol);
            DrawLcdRow(g, lcdRect, 1, "PATCH VERSION", _patchVersionText, _theme.Gold);
            DrawLcdRow(g, lcdRect, 2, "ENGINE / ARCH", "64-BIT / DIRECTX", _theme.Ink);
            DrawLcdRow(g, lcdRect, 3, "SECURITY", "SHA-256 VERIFY", _theme.LedGreen);

            // 5. Body Right Win-Box: OFFICIAL NOTICE & PATCH LOG (x=294, y=BODY_Y+12, w=612, h=172)
            var newsWin = new Rectangle(294, BODY_Y + 12, 612, 172);
            DrawWinBox(g, newsWin, "ประกาศข่าวสาร & สถานะการอัปเดต", true, "SHA-256",
                Color.FromArgb(14, 36, 71), Color.FromArgb(54, 136, 240), Color.FromArgb(153, 205, 255));
            // Inset border around TextBox
            var logFrame = new Rectangle(newsWin.X + 8, newsWin.Y + 32, newsWin.Width - 16, newsWin.Height - 39);
            using (var bLog = new SolidBrush(_theme.BoxInset)) g.FillRectangle(bLog, logFrame);
            using (var pLog = new Pen(_theme.Divider)) g.DrawRectangle(pLog, logFrame);

            // 6. Bottom Footer Command Deck (FOOTER_Y .. H)
            var footRect = new Rectangle(1, FOOTER_Y, W - 2, FOOTER_H - 1);
            GfxUtil.FillGlossy4(g, footRect, _theme.BarGrad[0], _theme.BarGrad[1], _theme.BarGrad[2], _theme.BarGrad[3]);
            using (var pTop = new Pen(_theme.BorderGold)) g.DrawLine(pTop, 1, FOOTER_Y, W - 2, FOOTER_Y);
            using (var pHi = new Pen(_theme.BevelHi)) g.DrawLine(pHi, 1, FOOTER_Y + 1, W - 2, FOOTER_Y + 1);

            using (var fLbl = new Font("Tahoma", 8.5f, FontStyle.Regular))
            using (var fPct = new Font("Consolas", 8.5f, FontStyle.Bold))
            using (var bInk = new SolidBrush(_theme.Ink))
            using (var bInk2 = new SolidBrush(_theme.Ink2))
            using (var bGold = new SolidBrush(_theme.Gold))
            using (var bSap = new SolidBrush(_theme.SapphireHi))
            {
                var sfR = new StringFormat { Alignment = StringAlignment.Far };
                // File progress text
                g.DrawString(_fileStatusText, fLbl, bInk, new Rectangle(18, FOOTER_Y + 10, 520, 16));
                g.DrawString(_filePct + "%", fPct, bSap, new Rectangle(536, FOOTER_Y + 10, 70, 16), sfR);
                // Total progress text
                g.DrawString(_totalStatusText, fLbl, bInk2, new Rectangle(18, FOOTER_Y + 48, 520, 16));
                g.DrawString(_totalPct + "%", fPct, bGold, new Rectangle(536, FOOTER_Y + 48, 70, 16), sfR);
            }

            // 7. Crisp outer portal frame border
            using (var pOuter = new Pen(_theme.BorderMain))
                g.DrawRectangle(pOuter, 0, 0, W - 1, H - 1);
        }

        void DrawWinBox(Graphics g, Rectangle box, string title, bool bluePip, string tagText, Color tagBg, Color tagBorder, Color tagFg)
        {
            using (var bBox = new SolidBrush(_theme.BoxBg)) g.FillRectangle(bBox, box);
            var titleBar = new Rectangle(box.X + 1, box.Y + 1, box.Width - 2, 26);
            GfxUtil.FillGlossy4(g, titleBar, _theme.BarGrad[0], _theme.BarGrad[1], _theme.BarGrad[2], _theme.BarGrad[3]);
            using (var pSep = new Pen(_theme.BorderMain))
                g.DrawLine(pSep, box.X + 1, titleBar.Bottom, box.Right - 2, titleBar.Bottom);

            GfxUtil.DrawPipSquare(g, box.X + 10, box.Y + 10,
                bluePip ? _theme.SapphireHi : _theme.GoldHi,
                bluePip ? _theme.Sapphire : _theme.Gold);

            using (var fT = new Font("Tahoma", 8.5f, FontStyle.Bold))
            using (var bT = new SolidBrush(_theme.Ink))
                g.DrawString(title, fT, bT, box.X + 24, box.Y + 7);

            if (!string.IsNullOrEmpty(tagText))
            {
                using (var fTag = new Font("Consolas", 7.5f, FontStyle.Bold))
                {
                    int tw = Math.Max(34, TextRenderer.MeasureText(tagText, fTag).Width + 8);
                    var tr = new Rectangle(box.Right - tw - 8, box.Y + 6, tw, 16);
                    using (var bBg = new SolidBrush(tagBg)) g.FillRectangle(bBg, tr);
                    using (var pBd = new Pen(tagBorder)) g.DrawRectangle(pBd, tr);
                    using (var bFg = new SolidBrush(tagFg))
                    {
                        var sf = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center };
                        g.DrawString(tagText, fTag, bFg, tr, sf);
                    }
                }
            }

            GfxUtil.DrawBevelBorder(g, box, _theme.BorderMain, _theme.BevelHi, _theme.BevelLo);
        }

        void DrawLcdRow(Graphics g, Rectangle lcd, int row, string key, string val, Color valColor)
        {
            int rowH = 21;
            int y = lcd.Y + 4 + row * rowH;
            if (row > 0)
            {
                using (var pDot = new Pen(Color.FromArgb(40, _theme.BorderMain)))
                    g.DrawLine(pDot, lcd.X + 8, y - 1, lcd.Right - 8, y - 1);
            }
            using (var fK = new Font("Consolas", 8f, FontStyle.Regular))
            using (var fV = new Font("Consolas", 8f, FontStyle.Bold))
            using (var bK = new SolidBrush(_theme.Ink3))
            using (var bV = new SolidBrush(valColor))
            {
                var sfR = new StringFormat { Alignment = StringAlignment.Far };
                g.DrawString(key, fK, bK, lcd.X + 8, y + 3);
                g.DrawString(val, fV, bV, new Rectangle(lcd.X + 95, y + 3, lcd.Width - 103, 16), sfR);
            }
        }

        async void CheckServerAsync()
        {
            if (string.IsNullOrWhiteSpace(_cfg.loginHost) || _cfg.loginPort <= 0)
            {
                _serverOnline = null;
                _serverOnlineText = "OFFLINE MODE";
                RefreshChrome();
                return;
            }
            _serverOnline = null;
            _serverOnlineText = "CHECKING...";
            RefreshChrome();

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
            _serverOnline = online;
            _serverOnlineText = online ? "● ONLINE" : "● OFFLINE";
            RefreshChrome();
        }

        void SetProgress(int filePct, string fileText, int totalPct, string totalText)
        {
            if (InvokeRequired)
            {
                BeginInvoke(new Action<int, string, int, string>(SetProgress), filePct, fileText, totalPct, totalText);
                return;
            }
            _filePct = Math.Max(0, Math.Min(100, filePct));
            _totalPct = Math.Max(0, Math.Min(100, totalPct));
            _fileStatusText = fileText;
            _totalStatusText = totalText;
            _fileBar.Value = _filePct;
            _totalBar.Value = _totalPct;
            Invalidate(new Rectangle(0, FOOTER_Y, W, FOOTER_H));
        }

        async Task RunPatchAsync(bool forceHash)
        {
            if (_busy) return;
            SetUiBusy(true);
            _cts = new CancellationTokenSource();
            var ct = _cts.Token;

            try
            {
                SetProgress(0, "กำลังเชื่อมต่อเซิร์ฟเวอร์แพตช์...", 0, "กำลังโหลด manifest.json...");

                if (string.IsNullOrWhiteSpace(_cfg.manifestUrl))
                {
                    Log("ยังไม่ได้ตั้งค่า manifestUrl ใน launcher.json — ข้ามการอัปเดตอัตโนมัติ");
                    _patchVersionText = "OFFLINE";
                    SetProgress(100, "พร้อมเข้าเกม", 100, "พร้อมใช้งาน");
                    RefreshChrome();
                    return;
                }

                string json;
                using (var wc = new WebClient { Encoding = Encoding.UTF8 })
                {
                    wc.Headers[HttpRequestHeader.UserAgent] = "GSLauncher/2.0";
                    json = await wc.DownloadStringTaskAsync(new Uri(_cfg.manifestUrl));
                }

                var serializer = new JavaScriptSerializer { MaxJsonLength = 64 * 1024 * 1024 };
                var manifest = serializer.Deserialize<PatchManifest>(json);
                if (manifest == null || manifest.files == null)
                    throw new InvalidDataException("manifest.json ไม่ถูกต้อง");

                _patchVersionText = string.IsNullOrEmpty(manifest.version) ? "LATEST" : manifest.version;
                RefreshChrome();

                if (manifest.news != null && manifest.news.Length > 0)
                {
                    _newsBox.Clear();
                    foreach (string n in manifest.news)
                    {
                        AppendColored("» ", _theme.Gold);
                        AppendColored(n + Environment.NewLine, _theme.Ink);
                    }
                    AppendColored(Environment.NewLine, _theme.Ink);
                    _tickerPanel.TickerText = "▶ " + string.Join("   ·   ", manifest.news);
                    _tickerPanel.ResetScroll();
                }

                Log("ตรวจสอบไฟล์ทั้งหมด " + manifest.files.Length + " ไฟล์" + (forceHash ? " (ตรวจ SHA-256 เต็มรูปแบบ)" : "") + "...");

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
                    SetProgress(pct, "กำลังตรวจสอบ: " + entry.path, pct,
                        string.Format("ตรวจสอบไฟล์แล้ว {0}/{1} ไฟล์", checkedCount, manifest.files.Length));
                }

                if (toDownload.Count == 0)
                {
                    SetProgress(100, "ไฟล์เกมเป็นเวอร์ชันล่าสุดแล้ว", 100, "ตรวจสอบครบทุกไฟล์ — พร้อมเข้าเกม!");
                    Log("ไฟล์ทั้งหมดตรงกับแพตช์ล่าสุดแล้ว กดปุ่ม GAME START ได้เลย!");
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

                    SetProgress(0, string.Format("กำลังโหลด ({0}/{1}): {2}", i + 1, toDownload.Count, entry.path),
                        _totalPct, _totalStatusText);

                    var sw = Stopwatch.StartNew();
                    long fileDone = 0;
                    await DownloadFileAsync(fileUrl, tempPath, (done, len) =>
                    {
                        fileDone = done;
                        int fpct = len > 0 ? (int)Math.Min(100, Math.Round(done * 100.0 / len)) : 0;
                        int tpct = (int)Math.Min(100, Math.Round((downloadedBytes + done) * 100.0 / Math.Max(1, totalBytes)));
                        double speed = sw.Elapsed.TotalSeconds > 0.2 ? (done / 1048576.0) / sw.Elapsed.TotalSeconds : 0;
                        SetProgress(fpct,
                            string.Format("กำลังโหลด ({0}/{1}): {2} — {3:F1} MB/s", i + 1, toDownload.Count, entry.path, speed),
                            tpct,
                            string.Format("ความคืบหน้ารวม: {0} / {1}", FormatSize(downloadedBytes + done), FormatSize(totalBytes)));
                    }, ct);

                    if (!string.IsNullOrEmpty(entry.sha256))
                    {
                        string gotHash = await Task.Run(() => ComputeSha256(tempPath), ct);
                        if (!string.Equals(gotHash, entry.sha256, StringComparison.OrdinalIgnoreCase))
                        {
                            File.Delete(tempPath);
                            throw new IOException("SHA-256 ไม่ตรงสำหรับไฟล์ " + entry.path);
                        }
                    }

                    if (File.Exists(targetPath)) File.Delete(targetPath);
                    File.Move(tempPath, targetPath);

                    downloadedBytes += Math.Max(fileDone, entry.size);
                    Log("อัปเดตสำเร็จ: " + entry.path);
                }

                SetProgress(100, "อัปเดตแพตช์เสร็จสมบูรณ์!", 100, "อัปเดตครบ " + toDownload.Count + " ไฟล์ — พร้อมเข้าเกม!");
                Log("อัปเดตแพตช์ครบทั้งหมดแล้ว กดปุ่ม GAME START ได้เลย!");
            }
            catch (OperationCanceledException)
            {
                Log("ยกเลิกการอัปเดต");
            }
            catch (Exception ex)
            {
                Log("เชื่อมต่อแพตช์เซิร์ฟเวอร์ไม่ได้: " + ex.Message);
                Log("หากไฟล์เกมพร้อมอยู่แล้ว สามารถกดปุ่ม GAME START ได้ทันที");
                _patchVersionText = "LOCAL";
                SetProgress(100, "โหมดออฟไลน์ — สามารถกดเข้าเกมได้ทันที", 100, "ตรวจสอบที่อยู่ patchBaseUrl ได้ที่ 'ตั้งค่า Launcher'");
                RefreshChrome();
            }
            finally
            {
                SetUiBusy(false);
            }
        }

        static async Task DownloadFileAsync(string url, string destPath, Action<long, long> onProgress, CancellationToken ct)
        {
            var req = (HttpWebRequest)WebRequest.Create(url);
            req.UserAgent = "GSLauncher/2.0";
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

            var form = new LauncherForm(appDir, cfg);
            foreach (string a in args)
            {
                if (string.Equals(a, "--silver", StringComparison.OrdinalIgnoreCase))
                    form.EnableSilverMode();
            }
            Application.Run(form);
        }
    }
}
