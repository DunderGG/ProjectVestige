// Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Shaded HUD pieces with no AI source (tab, selection ring, slot well, clock pill, key cap, meters, heading marker).
// Shapes are signed-distance rounded boxes or small masks, shaded per pixel from the distance to the edge. The brass,
// chrome and parchment ramps are sampled from the rim of Art/HUD/Source/StatusFrame-Codex.png.
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

public class Img
{
    public int W, H;
    public float[] P;
    public Img(int w, int h) { W = w; H = h; P = new float[w * h * 4]; }

    public void Over(int x, int y, float r, float g, float b, float a)
    {
        if (x < 0 || y < 0 || x >= W || y >= H || a <= 0f) return;
        int i = (y * W + x) * 4;
        float k = 1f - a;
        P[i] = r * a + P[i] * k; P[i + 1] = g * a + P[i + 1] * k; P[i + 2] = b * a + P[i + 2] * k; P[i + 3] = a + P[i + 3] * k;
    }

    public void Save(string path) { Bitmap b = ToBitmap(); b.Save(path, ImageFormat.Png); b.Dispose(); }

    // Fades the image to 0 at its border (zero at `inner` texels in, full after `ramp` more), so a glow is never cut square.
    public void EdgeRamp(int inner, int ramp)
    {
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++)
        {
            int e = Math.Min(Math.Min(x, y), Math.Min(W - 1 - x, H - 1 - y)); float f = Math.Max(0f, Math.Min(1f, (e - inner + 1f) / ramp));
            int i = (y * W + x) * 4; P[i] *= f; P[i + 1] *= f; P[i + 2] *= f; P[i + 3] *= f;
        }
    }

    public Bitmap ToBitmap()
    {
        Bitmap bmp = new Bitmap(W, H, PixelFormat.Format32bppArgb);
        BitmapData bd = bmp.LockBits(new Rectangle(0, 0, W, H), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
        byte[] buf = new byte[W * H * 4];
        for (int p = 0; p < W * H; p++)
        {
            float a = P[p * 4 + 3];
            if (a <= 0.0005f) continue;
            buf[p * 4 + 0] = (byte)Math.Round(Math.Min(1f, P[p * 4 + 2] / a) * 255f);
            buf[p * 4 + 1] = (byte)Math.Round(Math.Min(1f, P[p * 4 + 1] / a) * 255f);
            buf[p * 4 + 2] = (byte)Math.Round(Math.Min(1f, P[p * 4 + 0] / a) * 255f);
            buf[p * 4 + 3] = (byte)Math.Round(Math.Min(1f, a) * 255f);
        }
        Marshal.Copy(buf, 0, bd.Scan0, buf.Length);
        bmp.UnlockBits(bd);
        return bmp;
    }
}

public class Band
{
    public float Thick; public int[] Ramp; public float Tilt; public float Spec; public float Dark;
    public Band(float thick, int[] ramp, float tilt, float spec, float dark) { Thick = thick; Ramp = ramp; Tilt = tilt; Spec = spec; Dark = dark; }
}

public static class Art
{
    static float Sat(float x) { return x < 0f ? 0f : (x > 1f ? 1f : x); }
    static float Mix(float a, float b, float t) { return a + (b - a) * t; }
    static float Smooth(float a, float b, float x) { float t = Sat((x - a) / (b - a)); return t * t * (3f - 2f * t); }
    const float LX = -0.45f, LY = -0.893f;

    public static readonly int[] Copper = { 0x6A4220, 0x9A6430, 0xC98A44, 0xEBA347, 0xFCBF61, 0xF3D5A0 };
    public static readonly int[] Chrome = { 0x8B5C39, 0xC9A27E, 0xE4C6A7, 0xFAF0E0, 0xFEFEFE };
    public static readonly int[] Brass = { 0x6A4220, 0xB17540, 0xEBA347, 0xFCBF61, 0xFFE0A0 };
    public static readonly int[] Dark = { 0x311400 };
    public static readonly int[] Groove = { 0x6B4626 };
    public static readonly int[] InnerLine = { 0x47290C };
    public static readonly int[] WellRim = { 0x8B5C39, 0xC98A44, 0xF0D1AB, 0xFBEBD2 };

    static float Hash(int x, int y)
    {
        unchecked { uint h = (uint)(x * 374761393 + y * 668265263); h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xFFFF) / 65535f; }
    }
    static float Noise(float x, float y)
    {
        int xi = (int)Math.Floor(x), yi = (int)Math.Floor(y); float fx = x - xi, fy = y - yi;
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
        return Mix(Mix(Hash(xi, yi), Hash(xi + 1, yi), fx), Mix(Hash(xi, yi + 1), Hash(xi + 1, yi + 1), fx), fy);
    }

    public static void Rgb(int c, out float r, out float g, out float b) { r = ((c >> 16) & 255) / 255f; g = ((c >> 8) & 255) / 255f; b = (c & 255) / 255f; }

    public static void Ramp(int[] c, float t, out float r, out float g, out float b)
    {
        if (c.Length == 1) { Rgb(c[0], out r, out g, out b); return; }
        t = Sat(t) * (c.Length - 1); int i = (int)t; if (i >= c.Length - 1) i = c.Length - 2; float f = t - i;
        float r0, g0, b0, r1, g1, b1; Rgb(c[i], out r0, out g0, out b0); Rgb(c[i + 1], out r1, out g1, out b1);
        r = Mix(r0, r1, f); g = Mix(g0, g1, f); b = Mix(b0, b1, f);
    }

    public static float SdRound(float px, float py, float cx, float cy, float hw, float hh, float rad)
    {
        float qx = Math.Abs(px - cx) - hw + rad, qy = Math.Abs(py - cy) - hh + rad;
        float ox = Math.Max(qx, 0f), oy = Math.Max(qy, 0f);
        return Math.Min(Math.Max(qx, qy), 0f) + (float)Math.Sqrt(ox * ox + oy * oy) - rad;
    }

    // Interior kinds: 0 parchment panel, 1 dark recessed well, 2 vertical gradient (kp = top, bottom RGB hex + shadow),
    // 3 pale enamel track, 4 dark glass pill (clock), 5 key cap, 6 tab (parchment, no vignette)
    static void Interior(int kind, float pd, float lit, float px, float py, float[] kp, out float r, out float g, out float b)
    {
        float n = (Noise(px * 0.9f, py * 0.9f) - 0.5f) * 0.02f;
        switch (kind)
        {
            case 0:
            case 6:
                {
                    float e = kind == 0 ? (float)Math.Exp(-pd / 24f) * 1.5f : 0.15f * (float)Math.Exp(-pd / 10f);
                    float r0, g0, b0, r1, g1, b1; Rgb(0xF0D1B1, out r0, out g0, out b0); Rgb(0xE0B88E, out r1, out g1, out b1);
                    r = Mix(r0, r1, Sat(e) * 0.8f); g = Mix(g0, g1, Sat(e) * 0.8f); b = Mix(b0, b1, Sat(e) * 0.8f);
                    // soft grain so large cream areas do not read as flat vector fill
                    float grain = (Noise(px * 0.18f, py * 0.18f) - 0.5f) * 0.045f;
                    float sh = (float)Math.Exp(-pd / 4.2f) * (0.15f + 0.55f * Sat(lit));
                    float k = 1f - sh * 0.75f + n + grain;
                    r *= k; g *= k * 0.995f; b *= k * 0.98f;
                    return;
                }
            case 1:
                {
                    float r0, g0, b0, r1, g1, b1; Rgb(0x5E4E40, out r0, out g0, out b0); Rgb(0x3F3329, out r1, out g1, out b1);
                    float t = Sat(py / Math.Max(1f, kp[0]));
                    r = Mix(r0, r1, t); g = Mix(g0, g1, t); b = Mix(b0, b1, t);
                    float sh = (float)Math.Exp(-pd / 5f) * (0.25f + 0.75f * Sat(lit));
                    float lt = (float)Math.Exp(-pd / 3f) * Sat(-lit) * 0.25f;
                    float k = 1f - sh * 0.55f + lt + n * 2f;
                    r *= k; g *= k; b *= k;
                    return;
                }
            case 2:
                {
                    float r0, g0, b0, r1, g1, b1; Rgb((int)kp[0], out r0, out g0, out b0); Rgb((int)kp[1], out r1, out g1, out b1);
                    float t = Sat(pd / Math.Max(1f, kp[2]));
                    r = Mix(r0, r1, t); g = Mix(g0, g1, t); b = Mix(b0, b1, t);
                    float hi = (float)Math.Exp(-Math.Abs(pd - kp[2] * 0.22f) / 1.0f) * 0.14f * Sat(kp[3]);
                    r += hi; g += hi; b += hi;
                    return;
                }
            case 3:
                {
                    float r0, g0, b0; Rgb(0xEFE0BC, out r0, out g0, out b0);
                    float sh = (float)Math.Exp(-pd / 2.2f) * (0.2f + 0.6f * Sat(lit));
                    float k = 1f - sh * 0.5f + n;
                    r = r0 * k; g = g0 * k; b = b0 * k;
                    return;
                }
            case 4:
                {
                    float r0, g0, b0, r1, g1, b1; Rgb(0x4A2A14, out r0, out g0, out b0); Rgb(0x1E1008, out r1, out g1, out b1);
                    float t = Sat(py / Math.Max(1f, kp[0]));
                    r = Mix(r0, r1, t); g = Mix(g0, g1, t); b = Mix(b0, b1, t);
                    float glow = (float)Math.Exp(-pd / 5f) * 0.55f;   // faint orange inner glow, like the concept's lit pill
                    r += glow * 0.95f; g += glow * 0.42f; b += glow * 0.05f;
                    return;
                }
            case 7:
                {
                    float r0, g0, b0, r1, g1, b1; Rgb(0xFAF1D6, out r0, out g0, out b0); Rgb(0xE6D3A6, out r1, out g1, out b1);
                    float t = Sat(py / Math.Max(1f, kp[0]));
                    r = Mix(r0, r1, t); g = Mix(g0, g1, t); b = Mix(b0, b1, t);
                    if (py > kp[0] - 4.5f) { float l = Sat((py - (kp[0] - 4.5f)) / 4.5f); r = Mix(0.93f, 0.74f, l); g = Mix(0.78f, 0.56f, l); b = Mix(0.5f, 0.3f, l); }
                    return;
                }
            default:
                {
                    float r0, g0, b0, r1, g1, b1; Rgb(0x6A5238, out r0, out g0, out b0); Rgb(0x2C1F14, out r1, out g1, out b1);
                    float t = Sat(py / Math.Max(1f, kp[0]));
                    r = Mix(r0, r1, t); g = Mix(g0, g1, t); b = Mix(b0, b1, t);
                    float hi = (float)Math.Exp(-pd / 2f) * Sat(lit) * 0.18f;
                    r += hi; g += hi; b += hi;
                    return;
                }
        }
    }

    static void Shade(float din, float lit, float px, float py, Band[] bands, int kind, float[] kp, out float r, out float g, out float b)
    {
        float total = 0f; foreach (Band bd in bands) total += bd.Thick;
        Interior(kind, Math.Max(0f, din - total), lit, px, py, kp, out r, out g, out b);
        float[] ends = new float[bands.Length]; float s = 0f;
        float[] starts = new float[bands.Length];
        for (int i = 0; i < bands.Length; i++) { starts[i] = s; s += bands[i].Thick; ends[i] = s; }
        for (int i = bands.Length - 1; i >= 0; i--)
        {
            float w = Sat(ends[i] - din + 0.5f);
            if (w <= 0f) continue;
            Band bd = bands[i];
            float u = Sat((din - starts[i]) / bd.Thick);
            float facing = 1f - 2f * u;
            float lit01 = 0.5f + 0.5f * lit;
            float v = 0.5f + 0.34f * bd.Tilt * lit * facing + 0.1f * bd.Tilt;
            float sp = (float)Math.Exp(-Math.Pow((u - 0.24f) / 0.11f, 2.0));
            float sp2 = (float)Math.Exp(-Math.Pow((u - 0.82f) / 0.09f, 2.0));
            v += bd.Spec * sp * (0.5f + 0.5f * lit01) + 0.45f * bd.Spec * sp2 * (0.35f + 0.65f * (1f - lit01));
            float edgeDark = 1f - (float)Math.Sin(Math.PI * u); v -= bd.Dark * edgeDark * edgeDark;
            float br, bg, bb; Ramp(bd.Ramp, v, out br, out bg, out bb);
            r = Mix(r, br, w); g = Mix(g, bg, w); b = Mix(b, bb, w);
        }
    }

    // A rounded box with banded rims and an interior kind. pad leaves room for a soft shadow.
    public static Img Box(int w, int h, float rad, float pad, Band[] bands, int kind, float[] kp, float shadowAlpha)
    {
        Img im = new Img(w, h);
        float cx = w / 2f, cy = h / 2f, hw = w / 2f - pad, hh = h / 2f - pad;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                float px = x + 0.5f, py = y + 0.5f;
                float sd = SdRound(px, py, cx, cy, hw, hh, rad);
                if (shadowAlpha > 0f)
                {
                    float sd2 = SdRound(px, py - 2f, cx, cy, hw, hh, rad);
                    float sa = shadowAlpha * (float)Math.Exp(-Math.Max(0f, sd2) / (pad * 0.45f)) * Sat(1f - (sd2 - 0f) / (pad + 2f));
                    if (sd2 > -1f) im.Over(x, y, 0.08f, 0.04f, 0.02f, sa * Sat(sd + 1f) );
                }
                float cov = Sat(0.5f - sd);
                if (cov <= 0f) continue;
                float gx = SdRound(px + 1f, py, cx, cy, hw, hh, rad) - SdRound(px - 1f, py, cx, cy, hw, hh, rad);
                float gy = SdRound(px, py + 1f, cx, cy, hw, hh, rad) - SdRound(px, py - 1f, cx, cy, hw, hh, rad);
                float gl = (float)Math.Sqrt(gx * gx + gy * gy); if (gl < 1e-4f) { gx = 0; gy = -1; gl = 1; }
                float lit = (gx * LX + gy * LY) / gl;
                float r, g, b; Shade(-sd, lit, px - (cx - hw), py - (cy - hh), bands, kind, kp, out r, out g, out b);
                im.Over(x, y, Sat(r), Sat(g), Sat(b), cov);
            }
        return im;
    }

    public static void Rivet(Img im, float cx, float cy, float rad)
    {
        int x0 = (int)(cx - rad - 4), x1 = (int)(cx + rad + 4), y0 = (int)(cy - rad - 4), y1 = (int)(cy + rad + 4);
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++)
            {
                float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
                float dd = (float)Math.Sqrt(dx * dx + dy * dy);
                float sdx = dx - 0.8f, sdy = dy - 1.4f;
                float sdd = (float)Math.Sqrt(sdx * sdx + sdy * sdy);
                float sa = Sat(rad + 1.6f - sdd) * 0.35f * Sat(sdd - rad + 3f);
                if (sa > 0f && dd > rad) im.Over(x, y, 0.2f, 0.1f, 0.04f, sa);
                float cov = Sat(rad + 0.5f - dd);
                if (cov <= 0f) continue;
                float rr = dd / rad; float nz = (float)Math.Sqrt(Math.Max(0f, 1f - rr * rr));
                float lit = (dx / rad * -0.45f + dy / rad * -0.6f + nz * 0.66f);
                float r, g, b; Ramp(Brass, 0.18f + 0.95f * Sat(lit), out r, out g, out b);
                float ring = Sat(dd - (rad - 1.2f));
                float dr, dg, db; Rgb(0x3A2410, out dr, out dg, out db);
                r = Mix(r, dr, ring * 0.85f); g = Mix(g, dg, ring * 0.85f); b = Mix(b, db, ring * 0.85f);
                // screw slot
                float ld = Math.Abs((dx * 0.5f + dy * 0.86f)); // distance to a slot line at ~ -30 deg
                if (ld < 0.7f && dd < rad * 0.7f) { r *= 0.35f; g *= 0.3f; b *= 0.25f; }
                im.Over(x, y, r, g, b, cov);
            }
    }

    // Frame: pill or rounded card with copper ring, groove, chrome rim and parchment, rivets at the corners.
    public static Img Frame(int w, int h, float rad, float rivetInset)
    {
        float pad = 6f;
        Band[] bands = {
            new Band(1.4f, Dark, 0f, 0f, 0f),
            new Band(10.6f, Copper, 1f, 0.55f, 0.25f),
            new Band(1.4f, Groove, 0f, 0f, 0f),
            new Band(3.8f, Chrome, 1f, 0.2f, 0.12f),
            new Band(1.3f, InnerLine, 0f, 0f, 0f) };
        Img im = Box(w, h, rad, pad, bands, 0, new float[] { 0f }, 0.5f);
        float o = pad + rivetInset;
        Rivet(im, o, o, 5.8f); Rivet(im, w - o, o, 5.8f); Rivet(im, o, h - o, 5.8f); Rivet(im, w - o, h - o, 5.8f);
        return im;
    }

    // Fixed-size layers are painted at 2x (one texel = half a unit). 9-slice layers are painted at 1x.
    public static Img Well(int s)
    {
        float k = s / 96f;
        Band[] bands = {
            new Band(1.2f * k, Dark, 0f, 0f, 0f),
            new Band(4.6f * k, WellRim, 1f, 0.3f, 0.12f),
            new Band(1.0f * k, Dark, 0f, 0f, 0f) };
        return Box(s, s, 15f * k, 2f * k, bands, 1, new float[] { s }, 0.0f);
    }

    public static Img Selection(int s)
    {
        float k = 1.5f;
        Img im = new Img(s, s);
        float c = s / 2f, hw = s / 2f - 10f;
        for (int y = 0; y < s; y++)
            for (int x = 0; x < s; x++)
            {
                float px = x + 0.5f, py = y + 0.5f;
                float sd = SdRound(px, py, c, c, hw, hw, 28f) / k;
                float ring = Sat(2.6f - Math.Abs(sd));
                float inner = Sat(1.0f - Math.Abs(sd) / 1.2f);
                float glowOut = (float)Math.Exp(-Math.Max(0f, Math.Abs(sd) - 2.2f) / 6.5f) * 1.0f;
                float glowIn = sd < 0 ? (float)Math.Exp(-(-sd) / 6f) * 0.5f : 0f;
                float ga = Sat(glowOut + glowIn);
                im.Over(x, y, 1f, 0.62f, 0.10f, ga * 0.85f * Sat(1.1f - (Math.Abs(sd) - 12f) / 3f));
                float hot = Sat(1.0f - Math.Abs(sd) / 3.4f) * 0.6f; im.Over(x, y, 1f, 0.78f, 0.30f, hot);
                float r, g, b; Ramp(new int[] { 0xFFB838, 0xFFD870, 0xFFF4C8 }, 0.25f + 0.75f * inner, out r, out g, out b);
                im.Over(x, y, r, g, b, ring);
            }
        return im;
    }

    // 9-slice, painted at 1x: a dark pill with an orange-lit rim.
    public static Img ClockPill(int w, int h)
    {
        Band[] bands = {
            new Band(1.8f, Dark, 0f, 0f, 0f),
            new Band(5.2f, new int[] { 0x6B3410, 0xB4601C, 0xE98B2C, 0xFFC565 }, 1f, 0.35f, 0.1f),
            new Band(1.6f, Dark, 0f, 0f, 0f) };
        return Box(w, h, h / 2f - 2f, 2f, bands, 4, new float[] { h }, 0f);
    }

    // 9-slice, painted at 1x: light cream face for dark text, brass rim, thicker lip at the bottom for key depth.
    public static Img KeyCap(int w, int h)
    {
        Band[] bands = {
            new Band(0.9f, Dark, 0f, 0f, 0f),
            new Band(1.7f, Brass, 1f, 0.3f, 0.1f) };
        return Box(w, h, 6f, 1f, bands, 7, new float[] { h }, 0.0f);
    }

    public static Img MeterTrack(int w, int h)
    {
        Band[] bands = {
            new Band(1.0f, new int[] { 0x4A3820 }, 0f, 0f, 0f),
            new Band(1.0f, new int[] { 0x9A8660, 0xE8DAB4 }, 1f, 0.1f, 0f) };
        return Box(w, h, h / 2f - 1f, 1f, bands, 3, new float[] { 0f }, 0f);
    }

    // Light greys, so the widget can tint it green (growth) or amber-brown (stamina).
    public static Img MeterFill(int w, int h)
    {
        Band[] bands = {
            new Band(1.0f, new int[] { 0x7C7C7C }, 0f, 0f, 0f) };
        return Box(w, h, h / 2f - 1f, 1f, bands, 2, new float[] { 0xF6F6F6, 0xB4B4B4, h - 3f, 1f }, 0f);
    }

    // ---------- Tube lamp: bezel (collars, dark glass) and glow (lit interior and bloom) ----------
    const int TubeW = 96, TubeH = 192;
    const float TubeCx = 48f, TubeTop = 38f, TubeBot = 154f, TubeHalf = 12.5f;

    static float TubeSd(float px, float py)
    {
        return SdRound(px, py, TubeCx, (TubeTop + TubeBot) / 2f, TubeHalf, (TubeBot - TubeTop) / 2f, TubeHalf - 1.5f);
    }

    public static Img TubeBezel()
    {
        Img im = new Img(TubeW, TubeH);
        float cy = (TubeTop + TubeBot) / 2f;
        for (int y = 0; y < TubeH; y++)
            for (int x = 0; x < TubeW; x++)
            {
                float px = x + 0.5f, py = y + 0.5f;
                // outer brass sleeve around the glass
                float sleeve = SdRound(px, py, TubeCx, cy, TubeHalf + 3.4f, (TubeBot - TubeTop) / 2f + 1f, TubeHalf + 1.9f);
                float cs = Sat(0.5f - sleeve);
                if (cs > 0f)
                {
                    float u = (px - TubeCx) / (TubeHalf + 3.4f);
                    float v = 0.5f - 0.42f * u + 0.3f * (float)Math.Exp(-Math.Pow((u + 0.45f) / 0.18f, 2));
                    v -= 0.25f * (float)Math.Pow(Math.Abs(u), 3);
                    float r, g, b; Ramp(Brass, v, out r, out g, out b);
                    im.Over(x, y, r, g, b, cs);
                }
                float sd = TubeSd(px, py);
                float cg = Sat(0.5f - sd);
                if (cg > 0f)
                {
                    float u = (px - TubeCx) / TubeHalf;
                    float v = 0.5f - 0.5f * (float)Math.Pow(Math.Abs(u), 2);
                    float r, g, b; Ramp(new int[] { 0x1C0E06, 0x3A2212, 0x6A4224, 0x8A5C34 }, v + 0.15f, out r, out g, out b);
                    if (Math.Abs(u + 0.45f) < 0.12f && py > TubeTop + 6 && py < TubeBot - 6) { r += 0.15f; g += 0.12f; b += 0.09f; }
                    im.Over(x, y, r, g, b, cg);
                }
                // collars (top and bottom): horizontal cylinders
                foreach (float cc in new float[] { TubeTop - 5f, TubeBot + 5f })
                {
                    float sdc = SdRound(px, py, TubeCx, cc, 17.5f, 8.4f, 5.5f);
                    float cov = Sat(0.5f - sdc);
                    if (cov > 0f)
                    {
                        float vv = (py - (cc - 8.4f)) / 16.8f;
                        float v = 0.35f + 0.5f * (1f - vv) + 0.3f * (float)Math.Exp(-Math.Pow((vv - 0.28f) / 0.14f, 2)) - 0.25f * vv * vv;
                        float hu = (px - TubeCx) / 17.5f; v -= 0.18f * hu * hu;
                        float r, g, b; Ramp(Brass, v, out r, out g, out b);
                        float edge = Sat(-sdc - 0f); float e = Sat(1f - (-sdc) / 1.2f);
                        r = Mix(r, 0.18f, e * 0.8f); g = Mix(g, 0.1f, e * 0.8f); b = Mix(b, 0.05f, e * 0.8f);
                        im.Over(x, y, r, g, b, cov);
                    }
                }
                // end bolts
                foreach (float bc in new float[] { TubeTop - 19f, TubeBot + 19f })
                {
                    float sdb = SdRound(px, py, TubeCx, bc, 8.5f, 6.5f, 5f);
                    float cov = Sat(0.5f - sdb);
                    if (cov > 0f)
                    {
                        float vv = (py - (bc - 6.5f)) / 13f;
                        float v = 0.3f + 0.55f * (1f - vv) + 0.25f * (float)Math.Exp(-Math.Pow((vv - 0.3f) / 0.15f, 2));
                        float r, g, b; Ramp(Brass, v, out r, out g, out b);
                        float e = Sat(1f - (-sdb) / 1.1f);
                        r = Mix(r, 0.18f, e * 0.8f); g = Mix(g, 0.1f, e * 0.8f); b = Mix(b, 0.05f, e * 0.8f);
                        im.Over(x, y, r, g, b, cov);
                    }
                }
            }
        return im;
    }

    public static Img TubeGlow()
    {
        Img im = new Img(TubeW, TubeH);
        for (int y = 0; y < TubeH; y++)
            for (int x = 0; x < TubeW; x++)
            {
                float px = x + 0.5f, py = y + 0.5f;
                float sd = TubeSd(px, py);
                // bloom outside the tube
                float bloom = (float)Math.Exp(-Math.Max(0f, sd) / 9f) * 0.62f * Sat(1f - Math.Max(0f, sd) / 30f);
                bloom *= 0.55f + 0.45f * Sat(1f - Math.Abs(py - (TubeTop + TubeBot) / 2f) / 90f);
                if (sd > -1f) im.Over(x, y, 1f, 0.46f, 0.05f, bloom);
                float cov = Sat(0.5f - sd);
                if (cov <= 0f) continue;
                float u = Math.Abs(px - TubeCx) / TubeHalf;
                float v = 1f - u * u * 0.9f;
                float endFade = Sat((py - TubeTop) / 12f) * Sat((TubeBot - py) / 12f);
                v *= 0.82f + 0.18f * endFade;
                float r, g, b; Ramp(new int[] { 0xB83A04, 0xE55A0A, 0xFF8A1C, 0xFFBE3C, 0xFFE28A, 0xFFF6C8 }, v, out r, out g, out b);
                im.Over(x, y, r, g, b, cov);
                // glass highlight
                float hl = Sat(1f - Math.Abs(px - (TubeCx - 5.2f)) / 1.5f) * Sat((py - (TubeTop + 8f)) / 6f) * Sat((TubeTop + 78f - py) / 12f);
                im.Over(x, y, 1f, 1f, 0.92f, hl * 0.7f * cov);
            }
        return im;
    }

    public static Img TubeComposite(Img bezel, Img glow)
    {
        Img im = new Img(bezel.W, bezel.H);
        for (int p = 0; p < bezel.W * bezel.H; p++)
        {
            int x = p % bezel.W, y = p / bezel.W; int i = p * 4;
            float a = bezel.P[i + 3];
            if (a > 0f) im.Over(x, y, bezel.P[i] / a, bezel.P[i + 1] / a, bezel.P[i + 2] / a, a);
        }
        for (int p = 0; p < glow.W * glow.H; p++)
        {
            int x = p % glow.W, y = p / glow.W; int i = p * 4;
            float a = glow.P[i + 3];
            if (a > 0f) im.Over(x, y, glow.P[i] / a, glow.P[i + 1] / a, glow.P[i + 2] / a, a);
        }
        return im;
    }

    // ---------- Tab: a shape rising from the frame top with fillets that flare into the rim ----------
    public static Img Tab(int w, int h)
    {
        float xl = 26f, xr = w - 26f, f = 20f, topR = 20f, top = 4f;
        float[] mask = new float[w * h];
        int ss = 4;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                int hit = 0;
                for (int sy = 0; sy < ss; sy++)
                    for (int sx = 0; sx < ss; sx++)
                    {
                        float px = x + (sx + 0.5f) / ss, py = y + (sy + 0.5f) / ss;
                        bool inside = false;
                        // body with rounded top corners
                        if (px >= xl && px <= xr && py >= top)
                        {
                            float sd = SdRound(px, py, (xl + xr) / 2f, top + (h - top + 40f) / 2f, (xr - xl) / 2f, (h - top + 40f) / 2f, topR);
                            inside = sd <= 0f;
                        }
                        // concave flare at both feet
                        if (!inside && py >= h - f)
                        {
                            if (px >= xl - f && px < xl)
                            { float dx = px - (xl - f), dy = py - (h - f); inside = dx * dx + dy * dy >= f * f; }
                            else if (px > xr && px <= xr + f)
                            { float dx = px - (xr + f), dy = py - (h - f); inside = dx * dx + dy * dy >= f * f; }
                        }
                        if (inside) hit++;
                    }
                mask[y * w + x] = hit / (float)(ss * ss);
            }
        // inside distance: brute force over a small window
        int R = 24; float[] din = new float[w * h];
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                if (mask[y * w + x] <= 0f) { din[y * w + x] = 0f; continue; }
                float best = R;
                for (int dy = -R; dy <= R; dy++)
                    for (int dx = -R; dx <= R; dx++)
                    {
                        int xx = x + dx, yy = y + dy;
                        bool outside = xx < 0 || yy < 0 || xx >= w || yy >= h ? false : mask[yy * w + xx] < 0.5f;
                        // the bottom edge is open (it sits on the frame), so image borders do not count as edge
                        if (!outside) continue;
                        float d = (float)Math.Sqrt(dx * dx + dy * dy); if (d < best) best = d;
                    }
                din[y * w + x] = Math.Max(0.3f, best - 0.5f + mask[y * w + x]);
            }
        Band[] bands = {
            new Band(1.0f, Dark, 0f, 0f, 0f),
            new Band(5.0f, Copper, 1f, 0.5f, 0.2f),
            new Band(1.0f, Groove, 0f, 0f, 0f),
            new Band(2.0f, Chrome, 1f, 0.2f, 0.1f) };
        Img im = new Img(w, h);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                float m = mask[y * w + x]; if (m <= 0f) continue;
                int xa = Math.Min(w - 1, x + 1), xb = Math.Max(0, x - 1), ya = Math.Min(h - 1, y + 1), yb = Math.Max(0, y - 1);
                float gx = din[y * w + xa] - din[y * w + xb], gy = din[ya * w + x] - din[yb * w + x];
                float gl = (float)Math.Sqrt(gx * gx + gy * gy);
                float lit = 0f; if (gl > 1e-3f) lit = (-gx * LX - gy * LY) / gl;   // outward normal = -grad(din)
                float r, g, b; Shade(din[y * w + x], lit, x, y, bands, 6, new float[] { 0f }, out r, out g, out b);
                im.Over(x, y, Sat(r), Sat(g), Sat(b), m);
            }
        return im;
    }

    // ---------- Heading marker: orange glossy pointer ----------
    public static Img Marker(int w, int h)
    {
        Img im = new Img(w, h);
        float cx = w / 2f;
        float[] vx = { cx - 14f, cx + 14f, cx }; float[] vy = { 8f, 8f, h - 4f };
        // bloom
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
            {
                float px = x + 0.5f, py = y + 0.5f;
                float d = DistTri(px, py, vx, vy);
                float bl = (float)Math.Exp(-Math.Max(0f, d) / 6f) * 0.55f;
                if (d > -0.5f) im.Over(x, y, 1f, 0.5f, 0.08f, bl);
                float cov = Sat(0.5f - d);
                if (cov <= 0f) continue;
                float u = (px - cx) / 14f;           // -1..1 across
                float t = (py - 8f) / (h - 12f);    // 0 top .. 1 tip
                float v = 0.55f - 0.35f * u + 0.25f * (float)Math.Exp(-Math.Pow((u + 0.35f) / 0.2f, 2)) - 0.2f * t;
                float r, g, b; Ramp(new int[] { 0x6A2406, 0xB8480C, 0xF0780F, 0xFFB03A, 0xFFE59A }, v + 0.1f, out r, out g, out b);
                float e = Sat(1f - (-d) / 1.4f);
                r = Mix(r, 0.2f, e * 0.8f); g = Mix(g, 0.08f, e * 0.8f); b = Mix(b, 0.02f, e * 0.8f);
                im.Over(x, y, r, g, b, cov);
            }
        return im;
    }

    static float DistTri(float px, float py, float[] vx, float[] vy)
    {
        float dmin = 1e9f; float sign = 1f;
        for (int i = 0; i < 3; i++)
        {
            int j = (i + 1) % 3;
            float ex = vx[j] - vx[i], ey = vy[j] - vy[i];
            float wx = px - vx[i], wy = py - vy[i];
            float t = Sat((wx * ex + wy * ey) / (ex * ex + ey * ey));
            float dx = wx - ex * t, dy = wy - ey * t;
            dmin = Math.Min(dmin, dx * dx + dy * dy);
        }
        // inside test via cross products
        bool pos = false, neg = false;
        for (int i = 0; i < 3; i++)
        {
            int j = (i + 1) % 3;
            float c = (vx[j] - vx[i]) * (py - vy[i]) - (vy[j] - vy[i]) * (px - vx[i]);
            if (c > 0) pos = true; else neg = true;
        }
        if (!(pos && neg)) sign = -1f;
        return sign * (float)Math.Sqrt(dmin);
    }
}

public static class ArtEdge
{
    static float Sat(float x) { return x < 0f ? 0f : (x > 1f ? 1f : x); }
    // Soft window on all four borders for a sketch: alpha 0 at the border, full after `margin` texels (separate for x and y).
    public static void Fade(Bitmap bmp, float mx, float my)
    {
        BitmapData bd = bmp.LockBits(new Rectangle(0, 0, bmp.Width, bmp.Height), ImageLockMode.ReadWrite, PixelFormat.Format32bppArgb);
        byte[] buf = new byte[bd.Stride * bd.Height]; Marshal.Copy(bd.Scan0, buf, 0, buf.Length);
        for (int y = 0; y < bmp.Height; y++) for (int x = 0; x < bmp.Width; x++)
        {
            float fx = Sat(Math.Min(x, bmp.Width - 1 - x) / mx), fy = Sat(Math.Min(y, bmp.Height - 1 - y) / my);
            fx = fx * fx * (3f - 2f * fx); fy = fy * fy * (3f - 2f * fy);
            int i = y * bd.Stride + x * 4 + 3; buf[i] = (byte)(buf[i] * fx * fy);
        }
        Marshal.Copy(buf, 0, bd.Scan0, buf.Length); bmp.UnlockBits(bd);
    }
}
