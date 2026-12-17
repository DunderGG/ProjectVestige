// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Cut, scale and recolour steps for the HUD layers made from the AI-generated sources
// (Art/HUD/Source/*-Codex.png frames, Art/Icons/CompassLocations/Source landmarks).
// Pixels come from those images: the card rim is their own rim profile swept round a rounded rectangle, rivets are
// copied back, lamps are the frame's own holder recoloured. Nothing is painted from outside the sources except the
// shared orange of the lit tubes.
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public static class AiArt
{
    public class Pix
    {
        public int W, H; public byte[] B; // BGRA
        public Pix(int w, int h) { W = w; H = h; B = new byte[w * h * 4]; }
        public static Pix From(Bitmap bmp)
        {
            Pix p = new Pix(bmp.Width, bmp.Height);
            BitmapData d = bmp.LockBits(new Rectangle(0, 0, p.W, p.H), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            Marshal.Copy(d.Scan0, p.B, 0, p.B.Length); bmp.UnlockBits(d); return p;
        }
        public Bitmap ToBitmap()
        {
            Bitmap bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb);
            BitmapData d = bmp.LockBits(new Rectangle(0, 0, W, H), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
            Marshal.Copy(B, 0, d.Scan0, B.Length); bmp.UnlockBits(d); return bmp;
        }
        // Bilinear sample, colour weighted by alpha. Returns straight colour and alpha 0..1.
        public void Get(float x, float y, out float b, out float g, out float r, out float a)
        {
            if (x < 0) x = 0; if (y < 0) y = 0; if (x > W - 1.001f) x = W - 1.001f; if (y > H - 1.001f) y = H - 1.001f;
            int x0 = (int)x, y0 = (int)y; float fx = x - x0, fy = y - y0;
            b = g = r = a = 0;
            for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++)
            {
                float w = (i == 0 ? 1 - fx : fx) * (j == 0 ? 1 - fy : fy); int k = ((y0 + j) * W + x0 + i) * 4;
                float al = B[k + 3] / 255f;
                b += B[k] * w * al; g += B[k + 1] * w * al; r += B[k + 2] * w * al; a += al * w;
            }
            if (a > 0.0001f) { b /= a; g /= a; r /= a; }
        }
    }

    static float Sat(float x) { return x < 0f ? 0f : (x > 1f ? 1f : x); }
    static float Smooth(float a, float b, float x) { float t = Sat((x - a) / (b - a)); return t * t * (3f - 2f * t); }
    static float Mix(float a, float b, float t) { return a + (b - a) * t; }
    public static float RoundSd(float px, float py, float cx, float cy, float hw, float hh, float rad)
    {
        float qx = Math.Abs(px - cx) - hw + rad, qy = Math.Abs(py - cy) - hh + rad; float ox = Math.Max(qx, 0f), oy = Math.Max(qy, 0f);
        return Math.Min(Math.Max(qx, qy), 0f) + (float)Math.Sqrt(ox * ox + oy * oy) - rad;
    }

    public static Bitmap Resize(Bitmap src, int w, int h, Rectangle sr)
    {
        Bitmap b = new Bitmap(w, h, PixelFormat.Format32bppArgb);
        using (Graphics g = Graphics.FromImage(b))
        {
            g.InterpolationMode = InterpolationMode.HighQualityBicubic; g.PixelOffsetMode = PixelOffsetMode.HighQuality; g.SmoothingMode = SmoothingMode.HighQuality;
            using (ImageAttributes ia = new ImageAttributes()) { ia.SetWrapMode(WrapMode.TileFlipXY); g.DrawImage(src, new Rectangle(0, 0, w, h), sr.X, sr.Y, sr.Width, sr.Height, GraphicsUnit.Pixel, ia); }
        }
        return b;
    }

    // The shared tube: one deep orange ramp with a bright core, used by every lit tube (cards and pill frames).
    public static readonly int[] TubeRamp = { 0xC23800, 0xEE5400, 0xFF7410, 0xFF9A24, 0xFFC04A, 0xFFE59A };
    public static void TubeRgb(float u, float endFade, out float r, out float g, out float b)
    {
        float v = (1f - u * u * 0.9f) * (0.8f + 0.2f * endFade);
        float t = Sat(v) * (TubeRamp.Length - 1); int i = Math.Min((int)t, TubeRamp.Length - 2); float f = t - i;
        r = Mix((TubeRamp[i] >> 16) & 255, (TubeRamp[i + 1] >> 16) & 255, f); g = Mix((TubeRamp[i] >> 8) & 255, (TubeRamp[i + 1] >> 8) & 255, f); b = Mix(TubeRamp[i] & 255, TubeRamp[i + 1] & 255, f);
    }

    // Card frame (448 x 192 at 1 texel = 1 unit): the rim profile of the source's straight top and bottom edge is swept
    // round a rounded rectangle. Sides are one constant profile, so the stretch cells have no lighting step.
    public static Bitmap CardFrame(Bitmap srcBmp, int w, int h, int pad, float scale, float radius)
    {
        Pix s = Pix.From(srcBmp); const int D = 70;
        float[,] top = new float[D, 3], bot = new float[D, 3];
        int c0 = s.W / 2 - 40, c1 = s.W / 2 + 40;
        int ty = 0; while (s.B[(ty * s.W + s.W / 2) * 4 + 3] < 250) ty++;
        int by = s.H - 1; while (s.B[(by * s.W + s.W / 2) * 4 + 3] < 250) by--;
        for (int k = 0; k < D; k++) for (int c = 0; c < 3; c++)
        {
            float a = 0, b2 = 0; for (int x = c0; x < c1; x++) { a += s.B[((ty + k) * s.W + x) * 4 + c]; b2 += s.B[((by - k) * s.W + x) * 4 + c]; }
            top[k, c] = a / (c1 - c0); bot[k, c] = b2 / (c1 - c0);
        }
        Pix o = new Pix(w, h);
        float cx = w / 2f, cy = h / 2f, hw = w / 2f - pad, hh = h / 2f - pad;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
        {
            float px = x + 0.5f, py = y + 0.5f; float sd = RoundSd(px, py, cx, cy, hw, hh, radius);
            float cov = Sat(0.5f - sd); if (cov <= 0f) continue;
            float gy = RoundSd(px, py + 1f, cx, cy, hw, hh, radius) - RoundSd(px, py - 1f, cx, cy, hw, hh, radius);
            float depth = Math.Max(0f, -sd - 0.5f) / scale;                       // source pixels from the outer edge
            float wb = Sat(0.5f + 0.25f * gy); wb = 0.5f + (wb - 0.5f) * (1f - Smooth(20f, 48f, depth));
            float dk = Math.Min(depth, D - 1.001f); int k0 = (int)dk; float f = dk - k0;
            int k = (y * w + x) * 4;
            for (int c = 0; c < 3; c++)
            {
                float t = Mix(top[k0, c], top[k0 + 1, c], f), b3 = Mix(bot[k0, c], bot[k0 + 1, c], f);
                o.B[k + c] = (byte)Math.Max(0, Math.Min(255, Mix(t, b3, wb)));
            }
            o.B[k + 3] = (byte)(cov * 255f);
        }
        // The source's own rivets, copied back (centre 82.5, 55 from the outer corner, radius 11 source pixels).
        float[][] corners = { new float[] { 82.5f, 55f, 0, 0 }, new float[] { 82.5f, 55f, 1, 0 }, new float[] { 82.5f, 55f, 0, 1 }, new float[] { 82.5f, 55f, 1, 1 } };
        foreach (float[] c in corners)
        {
            float sx = c[2] == 0 ? c[0] : s.W - c[0], sy = c[3] == 0 ? c[1] : s.H - c[1];
            float dx0 = c[2] == 0 ? pad + c[0] * scale : w - pad - c[0] * scale, dy0 = c[3] == 0 ? pad + c[1] * scale : h - pad - c[1] * scale;
            float R = 11f * scale;
            for (int y = (int)(dy0 - R - 2); y <= (int)(dy0 + R + 2); y++) for (int x = (int)(dx0 - R - 2); x <= (int)(dx0 + R + 2); x++)
            {
                float dd = (float)Math.Sqrt((x + 0.5f - dx0) * (x + 0.5f - dx0) + (y + 0.5f - dy0) * (y + 0.5f - dy0)); float cov = Sat((R + 0.8f - dd) / 1.6f);
                if (cov <= 0f) continue;
                float b, g, r, a; s.Get(sx + (x + 0.5f - dx0) / scale, sy + (y + 0.5f - dy0) / scale, out b, out g, out r, out a);
                int k = (y * w + x) * 4;
                o.B[k] = (byte)Mix(o.B[k], b, cov); o.B[k + 1] = (byte)Mix(o.B[k + 1], g, cov); o.B[k + 2] = (byte)Mix(o.B[k + 2], r, cov);
            }
        }
        return o.ToBitmap();
    }

    // Soft drop shadow under a frame (the frame art has none); the image must keep a transparent margin.
    public static Bitmap Shadow(Bitmap fr, float alpha, int blur, int dy)
    {
        Pix s = Pix.From(fr); int W = s.W, H = s.H;
        float[] a = new float[W * H], t = new float[W * H];
        for (int i = 0; i < W * H; i++) a[i] = s.B[i * 4 + 3] / 255f;
        for (int pass = 0; pass < 3; pass++)
        {
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = 0; for (int k = -blur; k <= blur; k++) { int xx = x + k; if (xx < 0 || xx >= W) continue; v += a[y * W + xx]; } t[y * W + x] = v / (2 * blur + 1); }
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = 0; for (int k = -blur; k <= blur; k++) { int yy = y + k; if (yy < 0 || yy >= H) continue; v += t[yy * W + x]; } a[y * W + x] = v / (2 * blur + 1); }
        }
        Pix o = new Pix(W, H);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
        {
            int ys = y - dy; float sa = (ys >= 0 && ys < H) ? a[ys * W + x] * alpha : 0f;
            int k = (y * W + x) * 4; float fa = s.B[k + 3] / 255f;
            float outA = fa + sa * (1 - fa);
            if (outA <= 0.0001f) continue;
            float sb = 10, sg = 20, sr = 40;
            o.B[k] = (byte)((s.B[k] * fa + sb * sa * (1 - fa)) / outA); o.B[k + 1] = (byte)((s.B[k + 1] * fa + sg * sa * (1 - fa)) / outA); o.B[k + 2] = (byte)((s.B[k + 2] * fa + sr * sa * (1 - fa)) / outA); o.B[k + 3] = (byte)(outA * 255f);
        }
        return o.ToBitmap();
    }

    static bool Cream(Pix p, int x, int y)
    {
        int k = (y * p.W + x) * 4; float r = p.B[k + 2], g = p.B[k + 1], b = p.B[k];
        return p.B[k + 3] > 200 && r > 205 && g > 170 && b > 130 && (r - b) > 38;
    }

    // Measures a tube's glass: the columns and rows where most of the search box is cream enamel.
    public static void SlotBox(Pix p, int x0, int y0, int x1, int y1, out int sx0, out int sy0, out int sx1, out int sy1)
    {
        int[] cx = new int[p.W], cy = new int[p.H]; int mx = 1, my = 1;
        for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) if (Cream(p, x, y)) { cx[x]++; cy[y]++; }
        for (int x = x0; x < x1; x++) mx = Math.Max(mx, cx[x]); for (int y = y0; y < y1; y++) my = Math.Max(my, cy[y]);
        sx0 = x1; sx1 = x0; sy0 = y1; sy1 = y0;
        for (int x = x0; x < x1; x++) if (cx[x] >= 0.5f * mx) { sx0 = Math.Min(sx0, x); sx1 = Math.Max(sx1, x + 1); }
        for (int y = y0; y < y1; y++) if (cy[y] >= 0.5f * my) { sy0 = Math.Min(sy0, y); sy1 = Math.Max(sy1, y + 1); }
    }

    // Bloom shared by all six tubes: the lit mask blurred, tinted deep orange. Returns alpha 0..1 per pixel.
    public static float[] Bloom(float[] lit, int W, int H, int R)
    {
        float[] bl = (float[])lit.Clone(), tmp = new float[W * H];
        for (int pass = 0; pass < 3; pass++)
        {
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = 0; for (int k = -R; k <= R; k++) { int xx = x + k; if (xx >= 0 && xx < W) v += bl[y * W + xx]; } tmp[y * W + x] = v / (2 * R + 1); }
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float v = 0; for (int k = -R; k <= R; k++) { int yy = y + k; if (yy >= 0 && yy < H) v += tmp[yy * W + x]; } bl[y * W + x] = v / (2 * R + 1); }
        }
        for (int i = 0; i < W * H; i++) bl[i] = Math.Min(1f, bl[i] * 3.6f) * 0.95f;
        return bl;
    }

    // Lamp: the frame's own holder (rounded mask around the bounding box), unlit bezel and lit glow as aligned 96 x 192 layers.
    public static void Lamp(Bitmap orig, int bx0, int by0, int bx1, int by1, out Bitmap bezel, out Bitmap glow, out Bitmap comp)
    {
        Pix o = Pix.From(orig); int hw = bx1 - bx0, hh = by1 - by0;
        Pix bz = new Pix(96, 192), gl = new Pix(96, 192);
        int ox = (96 - hw) / 2 - bx0, oy = (192 - hh) / 2 - by0;
        int sx0, sy0, sx1, sy1; SlotBox(o, bx0, by0, bx1, by1, out sx0, out sy0, out sx1, out sy1);
        float lcx = (sx0 + sx1) / 2f, lcy = (sy0 + sy1) / 2f, lhw = (sx1 - sx0) / 2f, lhh = (sy1 - sy0) / 2f;
        float[] litA = new float[96 * 192];
        for (int y = by0; y < by1; y++) for (int x = bx0; x < bx1; x++)
        {
            int tx = x + ox, ty = y + oy;
            float sleeve = RoundSd(x + 0.5f, y + 0.5f, (bx0 + bx1) / 2f, (by0 + by1) / 2f, hw / 2f, hh / 2f, hw * 0.35f);
            float cs = Sat(0.5f - sleeve); if (cs <= 0f) continue;
            int k = (y * o.W + x) * 4;
            float lsd = RoundSd(x + 0.5f, y + 0.5f, lcx, lcy, lhw, lhh, lhw);
            float cl = Sat(0.5f - lsd);
            float u = Math.Min(1f, Math.Abs(x + 0.5f - lcx) / lhw);
            float endFade = Smooth(sy0, sy0 + 10, y) * (1f - Smooth(sy1 - 10, sy1, y));
            float rr, gg, bb; TubeRgb(u, endFade, out rr, out gg, out bb);
            float sh = 0.30f + 0.35f * (1f - u * u);
            int ti = (ty * 96 + tx) * 4;
            // bezel: the holder, glass dark amber
            float br = Mix(o.B[k + 2], 28 + 110 * sh, cl), bg = Mix(o.B[k + 1], 20 + 60 * sh, cl), bbb = Mix(o.B[k], 12 + 30 * sh, cl);
            bz.B[ti] = (byte)bbb; bz.B[ti + 1] = (byte)bg; bz.B[ti + 2] = (byte)br; bz.B[ti + 3] = (byte)(cs * 255f);
            if (cl > 0f) { gl.B[ti] = (byte)bb; gl.B[ti + 1] = (byte)gg; gl.B[ti + 2] = (byte)rr; gl.B[ti + 3] = (byte)(cl * 255f); litA[ty * 96 + tx] = cl; }
        }
        float[] bl = Bloom(litA, 96, 192, 9);
        for (int i = 0; i < 96 * 192; i++)
        {
            if (litA[i] > 0.5f) continue; float a = bl[i]; if (a < 0.01f) continue;
            int k = i * 4; if (gl.B[k + 3] != 0) continue;
            gl.B[k] = 8; gl.B[k + 1] = 100; gl.B[k + 2] = 255; gl.B[k + 3] = (byte)(a * 255f);
        }
        bezel = bz.ToBitmap(); glow = gl.ToBitmap();
        Bitmap cb = new Bitmap(96, 192, PixelFormat.Format32bppArgb);
        using (Graphics g = Graphics.FromImage(cb)) { g.DrawImage(bezel, 0, 0); g.DrawImage(glow, 0, 0); }
        comp = cb;
    }
}

public static class AiArt2
{
    static float Smooth(float a, float b, float x) { float t = Math.Max(0f, Math.Min(1f, (x - a) / (b - a))); return t * t * (3f - 2f * t); }
    static float Sat(float x) { return x < 0f ? 0f : (x > 1f ? 1f : x); }

    // Recolours each tube's measured glass (rounded mask) with the shared ramp and adds the shared bloom.
    public static Bitmap LitPill(Bitmap src, int[] bl, int[] br)
    {
        AiArt.Pix p = AiArt.Pix.From(src); int W = p.W, H = p.H; float[] lit = new float[W * H];
        foreach (int[] bx in new int[][] { bl, br })
        {
            int sx0, sy0, sx1, sy1; AiArt.SlotBox(p, bx[0], bx[1], bx[2], bx[3], out sx0, out sy0, out sx1, out sy1);
            float cx = (sx0 + sx1) / 2f, cy = (sy0 + sy1) / 2f, hw = (sx1 - sx0) / 2f, hh = (sy1 - sy0) / 2f;
            for (int y = sy0 - 1; y <= sy1; y++) for (int x = sx0 - 1; x <= sx1; x++)
            {
                float cov = Sat(0.5f - AiArt.RoundSd(x + 0.5f, y + 0.5f, cx, cy, hw, hh, hw)); if (cov <= 0f) continue;
                float u = Math.Min(1f, Math.Abs(x + 0.5f - cx) / hw); float endFade = Smooth(sy0, sy0 + 8, y) * (1f - Smooth(sy1 - 8, sy1, y));
                float r, g, b; AiArt.TubeRgb(u, endFade, out r, out g, out b); int k = (y * W + x) * 4;
                p.B[k] = (byte)(p.B[k] + (b - p.B[k]) * cov); p.B[k + 1] = (byte)(p.B[k + 1] + (g - p.B[k + 1]) * cov); p.B[k + 2] = (byte)(p.B[k + 2] + (r - p.B[k + 2]) * cov);
                lit[y * W + x] = cov;
            }
        }
        float[] bloom = AiArt.Bloom(lit, W, H, 7);
        for (int i = 0; i < W * H; i++)
        {
            int k = i * 4; if (p.B[k + 3] < 128 || lit[i] > 0.5f) continue; float a = Math.Min(0.8f, bloom[i]); if (a <= 0.01f) continue;
            p.B[k] = (byte)(p.B[k] + (8 - p.B[k]) * a * 0.55f); p.B[k + 1] = (byte)(p.B[k + 1] + (100 - p.B[k + 1]) * a * 0.55f); p.B[k + 2] = (byte)(p.B[k + 2] + (255 - p.B[k + 2]) * a * 0.55f);
        }
        return p.ToBitmap();
    }

    // Paints rivets out with enamel copied from dx pixels to the side (feathered circle).
    public static Bitmap PaintOut(Bitmap src, float[][] centres, float radius, float dx)
    {
        AiArt.Pix p = AiArt.Pix.From(src); AiArt.Pix o = AiArt.Pix.From(src);
        foreach (float[] c in centres)
        {
            float d = c[0] < p.W / 2f ? dx : -dx;
            for (int y = (int)(c[1] - radius - 3); y <= (int)(c[1] + radius + 3); y++) for (int x = (int)(c[0] - radius - 3); x <= (int)(c[0] + radius + 3); x++)
            {
                float dd = (float)Math.Sqrt((x + 0.5f - c[0]) * (x + 0.5f - c[0]) + (y + 0.5f - c[1]) * (y + 0.5f - c[1]));
                float w = Sat((radius + 3f - dd) / 3f); if (w <= 0f) continue;
                float b, g, r, a; p.Get(x + 0.5f + d, y + 0.5f, out b, out g, out r, out a); int k = (y * p.W + x) * 4;
                o.B[k] = (byte)(o.B[k] + (b - o.B[k]) * w); o.B[k + 1] = (byte)(o.B[k + 1] + (g - o.B[k + 1]) * w); o.B[k + 2] = (byte)(o.B[k + 2] + (r - o.B[k + 2]) * w);
            }
        }
        return o.ToBitmap();
    }

    // Light warm grade of the grey outer rim, so the compass frame's steel reads as the same brass as the others.
    public static Bitmap WarmRim(Bitmap src, int band, float strength)
    {
        AiArt.Pix p = AiArt.Pix.From(src);
        for (int y = 0; y < p.H; y++) for (int x = 0; x < p.W; x++)
        {
            int e = Math.Min(Math.Min(x, y), Math.Min(p.W - 1 - x, p.H - 1 - y)); if (e >= band) continue;
            int k = (y * p.W + x) * 4; if (p.B[k + 3] < 200) continue; float r = p.B[k + 2], g = p.B[k + 1], b = p.B[k];
            float grey = 1f - Sat((Math.Max(r, Math.Max(g, b)) - Math.Min(r, Math.Min(g, b)) - 12f) / 50f); float w = grey * strength * (1f - e / (float)band * 0.4f);
            p.B[k + 2] = (byte)Math.Min(255f, r * (1f + 0.20f * w)); p.B[k + 1] = (byte)Math.Min(255f, g * (1f + 0.02f * w)); p.B[k] = (byte)(b * (1f - 0.24f * w));
        }
        return p.ToBitmap();
    }
}

public static class AiArt3
{
    public static Bitmap CropAlpha(Bitmap src, int thr)
    {
        AiArt.Pix p = AiArt.Pix.From(src); int x0 = p.W, y0 = p.H, x1 = 0, y1 = 0;
        for (int y = 0; y < p.H; y++) for (int x = 0; x < p.W; x++) if (p.B[(y * p.W + x) * 4 + 3] > thr) { x0 = Math.Min(x0, x); x1 = Math.Max(x1, x); y0 = Math.Min(y0, y); y1 = Math.Max(y1, y); }
        Bitmap b = new Bitmap(x1 - x0 + 1, y1 - y0 + 1, PixelFormat.Format32bppArgb);
        using (Graphics g = Graphics.FromImage(b)) g.DrawImage(src, new Rectangle(0, 0, b.Width, b.Height), x0, y0, b.Width, b.Height, GraphicsUnit.Pixel);
        return b;
    }

    // A cover cut from the frame's own enamel at the window's exact place, with only an alpha ramp: opaque at the
    // outer end, clear at the inner end. Drawn at 1:1 in the place it was cut from, it cannot show a colour step.
    public static Bitmap CoverCut(Bitmap frame, int x, int y, int w, int h, bool left)
    {
        AiArt.Pix p = AiArt.Pix.From(frame); AiArt.Pix o = new AiArt.Pix(w, h);
        for (int j = 0; j < h; j++) for (int i = 0; i < w; i++)
        {
            float t = left ? 1f - (i + 0.5f) / w : (i + 0.5f) / w; t = t * t * (3f - 2f * t);
            int ks = ((y + j) * p.W + x + i) * 4, k = (j * w + i) * 4;
            o.B[k] = p.B[ks]; o.B[k + 1] = p.B[ks + 1]; o.B[k + 2] = p.B[ks + 2]; o.B[k + 3] = (byte)(t * 255f);
        }
        return o.ToBitmap();
    }

    // Fades alpha to 0 at the image border (zero at `inner` texels from it, full after `ramp` more), so a glow is never cut square.
    public static Bitmap EdgeRamp(Bitmap src, int inner, int ramp)
    {
        AiArt.Pix p = AiArt.Pix.From(src);
        for (int y = 0; y < p.H; y++) for (int x = 0; x < p.W; x++)
        {
            int e = Math.Min(Math.Min(x, y), Math.Min(p.W - 1 - x, p.H - 1 - y)); float f = Math.Max(0f, Math.Min(1f, (e - inner + 1f) / ramp));
            int k = (y * p.W + x) * 4 + 3; p.B[k] = (byte)(p.B[k] * f);
        }
        return p.ToBitmap();
    }
}

public static class AiArt4
{
    // Sepia with chosen dark and light ends, so distant layers can be paler (haze) than near ones. `hatch` darkens
    // every third diagonal pixel of the shaded parts, which gives an engraved line texture at the final size.
    public static Bitmap Tone(Bitmap src, float contrast, float lift, int dark, int light, float alpha, float hatch)
    {
        AiArt.Pix p = AiArt.Pix.From(src);
        float dr = (dark >> 16) & 255, dg = (dark >> 8) & 255, db = dark & 255, lr = (light >> 16) & 255, lg = (light >> 8) & 255, lb = light & 255;
        for (int i = 0; i < p.W * p.H; i++)
        {
            int k = i * 4; if (p.B[k + 3] == 0) continue;
            float lum = (0.299f * p.B[k + 2] + 0.587f * p.B[k + 1] + 0.114f * p.B[k]) / 255f;
            lum = Math.Max(0f, Math.Min(1f, (lum - 0.5f) * contrast + 0.5f + lift));
            if (hatch > 0f && lum < 0.62f && ((i % p.W + i / p.W) % 3) == 0) lum *= (1f - hatch);
            p.B[k] = (byte)(db + (lb - db) * lum); p.B[k + 1] = (byte)(dg + (lg - dg) * lum); p.B[k + 2] = (byte)(dr + (lr - dr) * lum);
            p.B[k + 3] = (byte)(p.B[k + 3] * alpha);
        }
        return p.ToBitmap();
    }
}
