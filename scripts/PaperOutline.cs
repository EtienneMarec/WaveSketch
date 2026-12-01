using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;

// Extracts the outline of the sheet of paper from a photo (transparent or black background).
public static class PaperOutline
{
    public static string Analyse (string path, int step, double epsilon, string outHeader)
    {
        var sb = new StringBuilder();
        using (var bmp = new Bitmap (path))
        {
            int W = bmp.Width, H = bmp.Height;
            var data = bmp.LockBits (new Rectangle (0, 0, W, H), ImageLockMode.ReadOnly, PixelFormat.Format32bppArgb);
            var bytes = new byte[data.Stride * H];
            Marshal.Copy (data.Scan0, bytes, 0, bytes.Length);
            bmp.UnlockBits (data);
            int stride = data.Stride;

            // Alpha / brightness histogram, to know how to separate the background.
            long transparent = 0, opaqueDark = 0, opaqueLight = 0;
            for (int y = 0; y < H; y += 4)
                for (int x = 0; x < W; x += 4)
                {
                    int i = y * stride + x * 4;
                    int b = bytes[i], g = bytes[i + 1], r = bytes[i + 2], a = bytes[i + 3];
                    if (a < 128) transparent++;
                    else if (r + g + b < 150) opaqueDark++;
                    else opaqueLight++;
                }
            sb.AppendLine (string.Format ("image {0}x{1}; samples: transparent={2} dark={3} light={4}", W, H, transparent, opaqueDark, opaqueLight));

            bool useAlpha = transparent > opaqueDark;
            sb.AppendLine ("background separated by: " + (useAlpha ? "transparency" : "brightness"));

            // Reduced grid: one cell = step x step pixels; "paper" if most of it is.
            int gw = W / step, gh = H / step;
            var mask = new bool[gw, gh];
            for (int gy = 0; gy < gh; gy++)
                for (int gx = 0; gx < gw; gx++)
                {
                    int paper = 0, total = 0;
                    for (int y = gy * step; y < (gy + 1) * step; y += 2)
                        for (int x = gx * step; x < (gx + 1) * step; x += 2)
                        {
                            int i = y * stride + x * 4;
                            int b = bytes[i], g = bytes[i + 1], r = bytes[i + 2], a = bytes[i + 3];
                            bool isPaper = useAlpha ? a >= 128 : (r + g + b > 300);
                            if (isPaper) paper++;
                            total++;
                        }
                    mask[gx, gy] = paper * 2 > total;
                }

            // Largest connected component (flood fill from the centre), holes filled.
            var inside = new bool[gw, gh];
            var queue = new Queue<int>();
            int sx = gw / 2, sy = gh / 2;
            // look for a "paper" starting point near the centre
            for (int r = 0; r < 50 && !mask[sx, sy]; r++) { sx = gw / 2 + r; }
            queue.Enqueue (sy * gw + sx); inside[sx, sy] = true;
            // In brightness mode the black ink is inside: fill the outside instead.
            if (!useAlpha)
            {
                var outside = new bool[gw, gh];
                var q2 = new Queue<int>();
                for (int x = 0; x < gw; x++) { q2.Enqueue (x); q2.Enqueue ((gh - 1) * gw + x); }
                for (int y = 0; y < gh; y++) { q2.Enqueue (y * gw); q2.Enqueue (y * gw + gw - 1); }
                while (q2.Count > 0)
                {
                    int c = q2.Dequeue(); int x = c % gw, y = c / gw;
                    if (x < 0 || y < 0 || x >= gw || y >= gh || outside[x, y] || mask[x, y]) continue;
                    outside[x, y] = true;
                    q2.Enqueue (c + 1); q2.Enqueue (c - 1); q2.Enqueue (c + gw); q2.Enqueue (c - gw);
                }
                for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) inside[x, y] = !outside[x, y];
            }
            else
            {
                while (queue.Count > 0)
                {
                    int c = queue.Dequeue(); int x = c % gw, y = c / gw;
                    foreach (var n in new[] { c + 1, c - 1, c + gw, c - gw })
                    {
                        int nx = n % gw, ny = n / gw;
                        if (n < 0 || n >= gw * gh || Math.Abs (nx - x) > 1) continue;
                        if (!inside[nx, ny] && mask[nx, ny]) { inside[nx, ny] = true; queue.Enqueue (n); }
                    }
                }
            }

            // Bounding box
            int minX = gw, minY = gh, maxX = 0, maxY = 0, count = 0;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++)
                if (inside[x, y]) { count++; minX = Math.Min (minX, x); maxX = Math.Max (maxX, x); minY = Math.Min (minY, y); maxY = Math.Max (maxY, y); }
            sb.AppendLine (string.Format ("sheet: {0} cells, px box = x {1}..{2}, y {3}..{4} (W/H ratio = {5:F3})",
                count, minX * step, (maxX + 1) * step, minY * step, (maxY + 1) * step, (double) (maxX - minX + 1) / (maxY - minY + 1)));

            // Trace the outer outline (Moore neighbourhood).
            Func<int, int, bool> at = (x, y) => x >= 0 && y >= 0 && x < gw && y < gh && inside[x, y];
            int startX = -1, startY = -1;
            for (int y = 0; y < gh && startX < 0; y++) for (int x = 0; x < gw; x++) if (inside[x, y]) { startX = x; startY = y; break; }
            int[] dx = { 1, 1, 0, -1, -1, -1, 0, 1 }, dy = { 0, 1, 1, 1, 0, -1, -1, -1 };
            var contour = new List<PointF>();
            int cx = startX, cy = startY, dir = 7;
            for (int guard = 0; guard < gw * gh * 4; guard++)
            {
                contour.Add (new PointF (cx + 0.5f, cy + 0.5f));
                int sd = (dir + 6) % 8; bool found = false;
                for (int k = 0; k < 8; k++)
                {
                    int d = (sd + k) % 8;
                    if (at (cx + dx[d], cy + dy[d])) { cx += dx[d]; cy += dy[d]; dir = d; found = true; break; }
                }
                if (!found || (cx == startX && cy == startY && contour.Count > 2)) break;
            }
            sb.AppendLine ("outline: " + contour.Count + " points before simplification");

            var simplified = Simplify (contour, epsilon);
            sb.AppendLine ("after simplification (epsilon " + epsilon + " cell): " + simplified.Count + " points");

            // Largest (axis-aligned) rectangle entirely inside the sheet: histogram method.
            var heights = new int[gw];
            int bestArea = 0, bx = 0, by = 0, bw = 0, bh = 0;
            for (int y = 0; y < gh; y++)
            {
                for (int x = 0; x < gw; x++) heights[x] = inside[x, y] ? heights[x] + 1 : 0;
                var stack = new Stack<int>();
                for (int x = 0; x <= gw; x++)
                {
                    int h = x < gw ? heights[x] : 0;
                    while (stack.Count > 0 && heights[stack.Peek()] >= h)
                    {
                        int top = stack.Pop(); int height = heights[top];
                        int left = stack.Count > 0 ? stack.Peek() + 1 : 0;
                        int width = x - left; int area = width * height;
                        if (area > bestArea) { bestArea = area; bx = left; by = y - height + 1; bw = width; bh = height; }
                    }
                    stack.Push (x);
                }
            }

            double bwid = maxX - minX + 1, bhei = maxY - minY + 1;
            sb.AppendLine (string.Format (CultureInfo.InvariantCulture,
                "largest inner rectangle (normalised): x {0:F3} y {1:F3} w {2:F3} h {3:F3}",
                (bx - minX) / bwid, (by - minY) / bhei, bw / bwid, bh / bhei));

            // C++ header
            var h2 = new StringBuilder();
            h2.AppendLine ("// Generated from the photo of the sketch (outline of the torn sheet).");
            h2.AppendLine ("// Coordinates normalised in the bounding box of the sheet: x and y from 0 to 1.");
            h2.AppendLine (string.Format (CultureInfo.InvariantCulture, "constexpr float kSheetAspectRatio = {0:F4}f; // width / height", bwid / bhei));
            h2.AppendLine (string.Format (CultureInfo.InvariantCulture,
                "constexpr float kSheetInnerRect[4] = {{ {0:F4}f, {1:F4}f, {2:F4}f, {3:F4}f }}; // largest rectangle inside the sheet (x, y, w, h)",
                (bx - minX) / bwid, (by - minY) / bhei, bw / bwid, bh / bhei));
            h2.AppendLine ("constexpr float kSheetOutline[][2] = {");
            foreach (var p in simplified)
                h2.AppendLine (string.Format (CultureInfo.InvariantCulture, "    {{ {0:F4}f, {1:F4}f }},", (p.X - minX) / bwid, (p.Y - minY) / bhei));
            h2.AppendLine ("};");
            File.WriteAllText (outHeader, h2.ToString(), new UTF8Encoding (false));
        }
        return sb.ToString();
    }

    static List<PointF> Simplify (List<PointF> pts, double eps)
    {
        if (pts.Count < 3) return new List<PointF> (pts);
        var keep = new bool[pts.Count]; keep[0] = keep[pts.Count - 1] = true;
        var stack = new Stack<int[]>(); stack.Push (new[] { 0, pts.Count - 1 });
        while (stack.Count > 0)
        {
            var s = stack.Pop(); int a = s[0], b = s[1]; double best = 0; int idx = -1;
            for (int i = a + 1; i < b; i++)
            {
                double d = Dist (pts[i], pts[a], pts[b]);
                if (d > best) { best = d; idx = i; }
            }
            if (best > eps && idx > 0) { keep[idx] = true; stack.Push (new[] { a, idx }); stack.Push (new[] { idx, b }); }
        }
        var res = new List<PointF>();
        for (int i = 0; i < pts.Count; i++) if (keep[i]) res.Add (pts[i]);
        return res;
    }

    static double Dist (PointF p, PointF a, PointF b)
    {
        double vx = b.X - a.X, vy = b.Y - a.Y, len = Math.Sqrt (vx * vx + vy * vy);
        if (len < 1e-9) return Math.Sqrt ((p.X - a.X) * (p.X - a.X) + (p.Y - a.Y) * (p.Y - a.Y));
        return Math.Abs (vx * (a.Y - p.Y) - (a.X - p.X) * vy) / len;
    }
}
