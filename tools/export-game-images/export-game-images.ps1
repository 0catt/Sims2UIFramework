param(
    [string]$GameFolder = "",
    [string]$OutFolder = "",
    [switch]$NoOpen
)

$ErrorActionPreference = "Stop"

$SteamAppId = "3314070"

function Test-GameFolder([string]$folder) {
    if (-not $folder) { return $null }
    $folder = $folder.Trim().Trim('"').TrimEnd('\', '/')
    for ($i = 0; $i -lt 4 -and $folder; $i++) {
        if (Test-Path -LiteralPath (Join-Path $folder "Base\TSData\Res\UI\ui.package")) { return $folder }
        $folder = Split-Path $folder -Parent
    }
    return $null
}

function Get-RegistryValue([string]$path, [string]$name) {
    try { return (Get-ItemProperty -Path $path -Name $name -ErrorAction Stop).$name } catch { return $null }
}

function Find-GameFolder {
    $steam = $null
    foreach ($key in @("HKCU:\Software\Valve\Steam", "HKLM:\SOFTWARE\WOW6432Node\Valve\Steam", "HKLM:\SOFTWARE\Valve\Steam")) {
        $steam = Get-RegistryValue $key "SteamPath"
        if (-not $steam) { $steam = Get-RegistryValue $key "InstallPath" }
        if ($steam) { break }
    }
    if ($steam) {
        $steam = $steam -replace "/", "\"
        $libraries = @($steam)
        $list = Join-Path $steam "steamapps\libraryfolders.vdf"
        if (Test-Path -LiteralPath $list) {
            foreach ($match in [regex]::Matches((Get-Content -LiteralPath $list -Raw), '"path"\s+"([^"]+)"')) {
                $libraries += ($match.Groups[1].Value -replace "\\\\", "\")
            }
        }
        foreach ($library in $libraries) {
            $manifest = Join-Path $library "steamapps\appmanifest_$SteamAppId.acf"
            if (-not (Test-Path -LiteralPath $manifest)) { continue }
            $match = [regex]::Match((Get-Content -LiteralPath $manifest -Raw), '"installdir"\s+"([^"]+)"')
            if ($match.Success) {
                $found = Test-GameFolder (Join-Path $library ("steamapps\common\" + $match.Groups[1].Value))
                if ($found) { return $found }
            }
        }
    }
    foreach ($root in @("HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows\CurrentVersion\Uninstall", "HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall", "HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall")) {
        $found = Test-GameFolder (Get-RegistryValue "$root\Steam App $SteamAppId" "InstallLocation")
        if ($found) { return $found }
    }
    foreach ($root in @("HKLM:\SOFTWARE\WOW6432Node\EA Games", "HKLM:\SOFTWARE\EA Games", "HKLM:\SOFTWARE\WOW6432Node\Electronic Arts", "HKLM:\SOFTWARE\Electronic Arts")) {
        foreach ($key in Get-ChildItem -Path $root -ErrorAction SilentlyContinue) {
            if ($key.PSChildName -notmatch "Sims 2") { continue }
            foreach ($name in @("Install Dir", "InstallLocation", "Folder")) {
                $found = Test-GameFolder (Get-RegistryValue $key.PSPath $name)
                if ($found) { return $found }
            }
        }
    }
    return $null
}

if ($GameFolder) { $GameFolder = Test-GameFolder $GameFolder } else { $GameFolder = Find-GameFolder }
while (-not $GameFolder) {
    Write-Host "Could not find The Sims 2 Legacy Collection."
    $answer = Read-Host "Paste the game's folder (the one with Base, EP1, ...), or press Enter to quit"
    if (-not $answer) { exit 1 }
    $GameFolder = Test-GameFolder $answer
    if (-not $GameFolder) { Write-Host "That folder does not contain Base\TSData\Res\UI\ui.package." }
}
if (-not $OutFolder) { $OutFolder = $PSScriptRoot }

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;

public static class Sims2GameImages
{
    const uint ImageType = 0x856DDBAC;
    const uint LayoutType = 0x00000000;
    const uint DirectoryType = 0xE86B1EEF;
    const uint ObjectType = 0x4F424A44;

    class Resource { public uint Type, Group, Instance; public byte[] Data; }

    class Image
    {
        public string Key, File, Pack, Source, ObjectName;
        public int Width, Height;
    }

    class Use
    {
        public Dictionary<string, int> Kinds = new Dictionary<string, int>();
        public Dictionary<string, int> Names = new Dictionary<string, int>();
        public Dictionary<string, int> Sizes = new Dictionary<string, int>();
        public HashSet<uint> Layouts = new HashSet<uint>();
    }

    static readonly Regex Element = new Regex("<LEGACY ([^>]*)>", RegexOptions.Compiled);
    static readonly Regex Attribute = new Regex("(\\w+)=(\"[^\"]*\"|\\{[^}]*\\}|\\([^)]*\\)|\\S+)", RegexOptions.Compiled);
    static readonly Regex KeyPattern = new Regex("^\\{[0-9a-f]{8},[0-9a-f]{8}\\}$", RegexOptions.Compiled);
    static readonly Regex Number = new Regex("-?\\d+", RegexOptions.Compiled);

    static uint U32(byte[] b, int at) { return BitConverter.ToUInt32(b, at); }

    static List<Resource> ReadPackage(string path)
    {
        byte[] b;
        using (var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
        {
            b = new byte[stream.Length];
            int read = 0;
            while (read < b.Length) { int n = stream.Read(b, read, b.Length - read); if (n <= 0) break; read += n; }
        }
        var list = new List<Resource>();
        if (b.Length < 96 || b[0] != 'D' || b[1] != 'B' || b[2] != 'P' || b[3] != 'F') return list;
        int count = (int)U32(b, 0x24), indexAt = (int)U32(b, 0x28);
        int step = U32(b, 0x3C) == 2 ? 24 : 20;
        var entries = new List<uint[]>();
        for (int k = 0; k < count; k++)
        {
            int p = indexAt + k * step;
            uint type = U32(b, p), group = U32(b, p + 4), instance = U32(b, p + 8);
            int extra = step == 24 ? 4 : 0;
            entries.Add(new uint[] { type, group, instance, U32(b, p + 12 + extra), U32(b, p + 16 + extra) });
        }
        var compressed = new HashSet<string>();
        foreach (var e in entries)
        {
            if (e[0] != DirectoryType) continue;
            int dirStep = step == 24 ? 20 : 16;
            for (long q = e[3]; q + dirStep <= e[3] + e[4]; q += dirStep)
                compressed.Add(U32(b, (int)q) + "/" + U32(b, (int)q + 4) + "/" + U32(b, (int)q + 8));
        }
        foreach (var e in entries)
        {
            if (e[0] != ImageType && e[0] != LayoutType && e[0] != ObjectType) continue;
            var data = new byte[e[4]];
            Buffer.BlockCopy(b, (int)e[3], data, 0, data.Length);
            if (compressed.Contains(e[0] + "/" + e[1] + "/" + e[2]) && data.Length > 9 && data[4] == 0x10 && data[5] == 0xFB)
            {
                try { data = Qfs(data); } catch { }
            }
            list.Add(new Resource { Type = e[0], Group = e[1], Instance = e[2], Data = data });
        }
        return list;
    }

    static byte[] Qfs(byte[] d)
    {
        int size = (d[6] << 16) | (d[7] << 8) | d[8];
        var output = new byte[size];
        int o = 0, i = 9, n = d.Length;
        while (i < n && o < size)
        {
            int c = d[i], plain, copy = 0, offset = 0;
            if (c < 0x80)
            {
                int b1 = d[i + 1]; i += 2;
                plain = c & 3; copy = ((c & 0x1C) >> 2) + 3; offset = ((c & 0x60) << 3) + b1 + 1;
            }
            else if (c < 0xC0)
            {
                int b1 = d[i + 1], b2 = d[i + 2]; i += 3;
                plain = (b1 >> 6) & 3; copy = (c & 0x3F) + 4; offset = ((b1 & 0x3F) << 8) + b2 + 1;
            }
            else if (c < 0xE0)
            {
                int b1 = d[i + 1], b2 = d[i + 2], b3 = d[i + 3]; i += 4;
                plain = c & 3; copy = ((c & 0x0C) << 6) + b3 + 5; offset = ((c & 0x10) << 12) + (b1 << 8) + b2 + 1;
            }
            else if (c < 0xFC)
            {
                plain = ((c & 0x1F) << 2) + 4; i += 1;
            }
            else
            {
                plain = c & 3; i += 1;
                for (int k = 0; k < plain && o < size; k++) output[o++] = d[i + k];
                break;
            }
            for (int k = 0; k < plain && o < size; k++) output[o++] = d[i + k];
            i += plain;
            for (int k = 0; k < copy && o < size; k++, o++) output[o] = output[o - offset];
        }
        return output;
    }

    static string Format(byte[] d)
    {
        if (d.Length > 8 && d[0] == 0x89 && d[1] == 'P' && d[2] == 'N' && d[3] == 'G') return "png";
        if (d.Length > 2 && d[0] == 0xFF && d[1] == 0xD8) return "jpg";
        if (d.Length > 26 && d[0] == 'B' && d[1] == 'M') return "bmp";
        if (d.Length > 18 && (d[2] == 2 || d[2] == 10 || d[2] == 3)) return "tga";
        return null;
    }

    static int[] Size(byte[] d, string format)
    {
        if (format == "png") return new int[] { (d[16] << 24) | (d[17] << 16) | (d[18] << 8) | d[19], (d[20] << 24) | (d[21] << 16) | (d[22] << 8) | d[23] };
        if (format == "bmp") return new int[] { BitConverter.ToInt32(d, 18), Math.Abs(BitConverter.ToInt32(d, 22)) };
        if (format == "tga") return new int[] { BitConverter.ToUInt16(d, 12), BitConverter.ToUInt16(d, 14) };
        if (format == "jpg")
        {
            int at = 2;
            while (at + 9 < d.Length)
            {
                int marker = d[at + 1], length = (d[at + 2] << 8) | d[at + 3];
                if (marker == 0xC0 || marker == 0xC1 || marker == 0xC2)
                    return new int[] { (d[at + 7] << 8) | d[at + 8], (d[at + 5] << 8) | d[at + 6] };
                at += 2 + length;
            }
        }
        return new int[] { 0, 0 };
    }

    static bool SaveTga(byte[] d, string path)
    {
        int idLength = d[0], type = d[2], width = BitConverter.ToUInt16(d, 12), height = BitConverter.ToUInt16(d, 14);
        int bits = d[16], descriptor = d[17];
        if (d[1] != 0 || width == 0 || height == 0) return false;
        int bytes = bits / 8;
        if ((type == 2 || type == 10) && bytes != 3 && bytes != 4) return false;
        if (type == 3 && bytes != 1) return false;
        var pixels = new byte[width * height * 4];
        int at = 18 + idLength, count = width * height, done = 0;
        Action<int> put = delegate (int source)
        {
            int target = done * 4;
            if (bytes == 1) { pixels[target] = pixels[target + 1] = pixels[target + 2] = d[source]; pixels[target + 3] = 255; }
            else
            {
                pixels[target] = d[source]; pixels[target + 1] = d[source + 1]; pixels[target + 2] = d[source + 2];
                pixels[target + 3] = bytes == 4 ? d[source + 3] : (byte)255;
            }
            done++;
        };
        if (type == 10)
        {
            while (done < count && at < d.Length)
            {
                int header = d[at++], run = (header & 0x7F) + 1;
                if ((header & 0x80) != 0) { for (int k = 0; k < run && done < count; k++) put(at); at += bytes; }
                else { for (int k = 0; k < run && done < count; k++) { put(at); at += bytes; } }
            }
        }
        else
        {
            if (at + count * bytes > d.Length) return false;
            for (int k = 0; k < count; k++) put(at + k * bytes);
        }
        using (var bitmap = new Bitmap(width, height, PixelFormat.Format32bppArgb))
        {
            var locked = bitmap.LockBits(new Rectangle(0, 0, width, height), ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
            bool topDown = (descriptor & 0x20) != 0;
            for (int row = 0; row < height; row++)
            {
                int sourceRow = topDown ? row : height - 1 - row;
                Marshal.Copy(pixels, sourceRow * width * 4, locked.Scan0 + row * locked.Stride, width * 4);
            }
            bitmap.UnlockBits(locked);
            bitmap.Save(path, ImageFormat.Png);
        }
        return true;
    }

    static string Kind(Dictionary<string, string> a)
    {
        string clsid, style, edge;
        a.TryGetValue("clsid", out clsid);
        a.TryGetValue("style", out style);
        a.TryGetValue("edgeimage", out edge);
        if (clsid == "GZWinBtn") return style == "radiocheck" ? "checkbox or radio" : "button";
        return edge == "yes" ? "nine-slice" : "picture";
    }

    static void Count(Dictionary<string, int> counter, string key)
    {
        int value;
        counter.TryGetValue(key, out value);
        counter[key] = value + 1;
    }

    static IEnumerable<string> Top(Dictionary<string, int> counter)
    {
        return counter.OrderByDescending(p => p.Value).Select(p => p.Key);
    }

    static string Names(Use use)
    {
        var seen = new HashSet<string>();
        var names = new List<string>();
        foreach (var name in Top(use.Names))
        {
            if (seen.Add(name.ToLowerInvariant())) names.Add(name);
            if (names.Count == 3) break;
        }
        return string.Join(", ", names);
    }

    static string H(string text) { return WebUtility.HtmlEncode(text ?? ""); }

    public static string Run(string gameFolder, string outFolder)
    {
        string imageFolder = Path.Combine(outFolder, "images");
        Directory.CreateDirectory(imageFolder);
        var packs = new List<string> { "Base" };
        for (int n = 1; n <= 9; n++) packs.Add("EP" + n);
        for (int n = 1; n <= 9; n++) packs.Add("SP" + n);

        var images = new Dictionary<string, Image>();
        var uses = new Dictionary<string, Use>();
        int skipped = 0;
        foreach (string pack in packs)
        {
          foreach (string source in new[] { "UI", "Objects" })
          {
            string path = source == "UI" ? Path.Combine(gameFolder, pack, "TSData", "Res", "UI", "ui.package")
                : Path.Combine(gameFolder, pack, "TSData", "Res", "Objects", "objects.package");
            if (!File.Exists(path)) continue;
            Console.WriteLine("Reading " + pack + " " + source.ToLowerInvariant() + "...");
            var resources = ReadPackage(path);
            var objectNames = new Dictionary<uint, string>();
            foreach (var r in resources)
            {
                if (r.Type != ObjectType || r.Data.Length < 64) continue;
                int end = Array.IndexOf(r.Data, (byte)0);
                if (end < 0 || end > 64) end = 64;
                string objectName = Encoding.GetEncoding(28591).GetString(r.Data, 0, end).Trim();
                if (objectName.Length > 0 && !objectNames.ContainsKey(r.Group)) objectNames[r.Group] = objectName;
            }
            foreach (var r in resources)
            {
                if (r.Type == ObjectType) continue;
                if (source == "Objects" && r.Type != ImageType) continue;
                if (r.Type == ImageType)
                {
                    string key = "{" + r.Group.ToString("x8") + "," + r.Instance.ToString("x8") + "}";
                    Image earlier;
                    images.TryGetValue(key, out earlier);
                    string format = Format(r.Data);
                    if (format == null) { skipped++; continue; }
                    int[] size = Size(r.Data, format);
                    string file = string.Format("{0:x8}_{1:x8}.{2}", r.Group, r.Instance, format == "tga" ? "png" : format);
                    string target = Path.Combine(imageFolder, file);
                    bool saved;
                    if (format == "tga") { try { saved = SaveTga(r.Data, target); } catch { saved = false; } }
                    else { File.WriteAllBytes(target, r.Data); saved = true; }
                    if (!saved) { skipped++; continue; }
                    if (earlier != null && earlier.File != file) File.Delete(Path.Combine(imageFolder, earlier.File));
                    string owner;
                    objectNames.TryGetValue(r.Group, out owner);
                    string kindOfSource = source == "UI" ? "UI" : owner != null && owner.StartsWith("Memory") ? "Memory icons" : "Object images";
                    if (owner != null && owner.StartsWith("Memory - ")) owner = owner.Substring(9);
                    images[key] = new Image { Key = key, File = file, Pack = earlier != null ? earlier.Pack : pack, Width = size[0], Height = size[1],
                        Source = earlier != null ? earlier.Source : kindOfSource,
                        ObjectName = earlier != null && earlier.ObjectName != null ? earlier.ObjectName : owner };
                }
                else
                {
                    string text = Encoding.GetEncoding(28591).GetString(r.Data);
                    if (!text.Contains("<LEGACY")) continue;
                    foreach (Match element in Element.Matches(text))
                    {
                        var a = new Dictionary<string, string>();
                        foreach (Match m in Attribute.Matches(element.Groups[1].Value))
                            a[m.Groups[1].Value] = m.Groups[2].Value.Trim('"');
                        string image;
                        if (!a.TryGetValue("image", out image) || !KeyPattern.IsMatch(image)) continue;
                        Use use;
                        if (!uses.TryGetValue(image, out use)) { use = new Use(); uses[image] = use; }
                        Count(use.Kinds, Kind(a));
                        use.Layouts.Add(r.Instance);
                        string area;
                        if (a.TryGetValue("area", out area))
                        {
                            var numbers = Number.Matches(area);
                            if (numbers.Count == 4)
                                Count(use.Sizes, (int.Parse(numbers[2].Value) - int.Parse(numbers[0].Value)) + " x " +
                                    (int.Parse(numbers[3].Value) - int.Parse(numbers[1].Value)));
                        }
                        foreach (string field in new[] { "tiptext", "caption" })
                        {
                            string name;
                            if (a.TryGetValue(field, out name))
                            {
                                name = name.Replace("\n", " ").Trim();
                                if (name.Length > 0) Count(use.Names, name);
                            }
                        }
                    }
                }
            }
          }
        }

        var html = new StringBuilder();
        html.Append("<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n<title>The Sims 2 game images</title>\n<style>\n");
        html.Append("body{font-family:Segoe UI,Arial,sans-serif;margin:0;background:#f4f5f7;color:#222}");
        html.Append("header{position:sticky;top:0;background:#fff;border-bottom:1px solid #ccd;padding:12px 20px;display:flex;gap:12px;align-items:center;flex-wrap:wrap;z-index:1}");
        html.Append("h1{font-size:20px;margin:0 12px 0 0}input,select,button{font:inherit;padding:5px 9px}");
        html.Append("table{border-collapse:collapse;margin:12px 20px;background:#fff}");
        html.Append("th,td{border:1px solid #dde;padding:6px 10px;text-align:left;vertical-align:middle;font-size:14px}");
        html.Append("th{background:#eef0f5;position:sticky;top:58px}");
        html.Append("td.preview{background:repeating-conic-gradient(#ddd 0% 25%,#fff 0% 50%) 50%/16px 16px;text-align:center}");
        html.Append("td.preview img{max-width:220px;max-height:160px;image-rendering:pixelated}");
        html.Append("tr.selected td{background-color:#dff5df}code{font-size:13px}#count{color:#555}\n</style>\n</head>\n<body>\n<header>\n");
        html.Append("<h1>The Sims 2 game images</h1>\n<input id=\"search\" type=\"search\" placeholder=\"Search key, name or pack\" size=\"34\">\n");
        html.Append("<select id=\"pack\"><option value=\"\">All packs</option>");
        foreach (string pack in packs)
            if (images.Values.Any(i => i.Pack == pack)) html.Append("<option>" + pack + "</option>");
        html.Append("</select>\n<select id=\"source\"><option value=\"\">All sources</option><option>UI</option><option>Memory icons</option><option>Object images</option></select>\n");
        html.Append("<button id=\"export\" disabled>Export selected</button>\n<span id=\"count\"></span>\n</header>\n");
        html.Append("<table>\n<thead><tr><th></th><th>Preview</th><th>Key</th><th>Name</th><th>Image size</th><th>Usually drawn at</th><th>Used as</th><th>Source</th><th>Pack</th><th>Layouts</th></tr></thead>\n<tbody>\n");
        foreach (string pack in packs)
        {
            foreach (var image in images.Values.Where(i => i.Pack == pack).OrderBy(i => i.Key, StringComparer.Ordinal))
            {
                Use use;
                uses.TryGetValue(image.Key, out use);
                string names = use != null ? Names(use) : "";
                if (names.Length == 0 && image.ObjectName != null) names = image.ObjectName;
                string kinds = use != null ? string.Join(", ", Top(use.Kinds)) : "";
                string drawn = use != null && use.Sizes.Count > 0 ? Top(use.Sizes).First() : "";
                int layouts = use != null ? use.Layouts.Count : 0;
                html.Append("<tr data-key=\"" + H(image.Key) + "\" data-name=\"" + H(names) + "\" data-pack=\"" + H(image.Pack) + "\" data-source=\"" + H(image.Source) + "\">");
                html.Append("<td><input type=\"checkbox\"></td>");
                html.Append("<td class=\"preview\"><img loading=\"lazy\" src=\"images/" + H(image.File) + "\" alt=\"\"></td>");
                html.Append("<td><code>" + H(image.Key) + "</code></td><td>" + H(names) + "</td>");
                html.Append("<td>" + image.Width + " x " + image.Height + "</td><td>" + H(drawn) + "</td><td>" + H(kinds) + "</td><td>" + H(image.Source) + "</td>");
                html.Append("<td>" + H(image.Pack) + "</td><td>" + layouts + "</td></tr>\n");
            }
        }
        html.Append("</tbody>\n</table>\n<script>\n");
        html.Append(@"const rows = Array.from(document.querySelectorAll('tbody tr'));
const search = document.getElementById('search'), pack = document.getElementById('pack'), source = document.getElementById('source');
const exportButton = document.getElementById('export'), count = document.getElementById('count');
function update() {
  const text = search.value.toLowerCase(), wanted = pack.value, wantedSource = source.value;
  let shown = 0;
  for (const row of rows) {
    const match = (!wanted || row.dataset.pack === wanted) && (!wantedSource || row.dataset.source === wantedSource) &&
      (row.dataset.key + ' ' + row.dataset.name + ' ' + row.dataset.pack).toLowerCase().includes(text);
    row.style.display = match ? '' : 'none';
    if (match) shown++;
  }
  const selected = rows.filter(r => r.classList.contains('selected')).length;
  exportButton.disabled = selected === 0;
  count.textContent = shown + ' of ' + rows.length + ' images' + (selected ? ', ' + selected + ' selected' : '');
}
for (const row of rows) {
  const box = row.querySelector('input');
  box.addEventListener('change', () => { row.classList.toggle('selected', box.checked); update(); });
}
search.addEventListener('input', update);
pack.addEventListener('change', update);
source.addEventListener('change', update);
function field(text) { return '""' + text.replace(/""/g, '""""') + '""'; }
exportButton.addEventListener('click', () => {
  const lines = ['name,key,pack'];
  for (const row of rows.filter(r => r.classList.contains('selected')))
    lines.push([row.dataset.name, row.dataset.key, row.dataset.pack].map(field).join(','));
  const now = new Date(), pad = (n, size) => String(n).padStart(size || 2, '0');
  const stamp = now.getFullYear() + pad(now.getMonth() + 1) + pad(now.getDate()) + '_' + pad(now.getHours()) +
    pad(now.getMinutes()) + pad(now.getSeconds()) + '_' + pad(now.getMilliseconds(), 3);
  const link = document.createElement('a');
  link.href = URL.createObjectURL(new Blob([lines.join('\n') + '\n'], { type: 'text/csv' }));
  link.download = 'sims2_images_' + stamp + '.csv';
  link.click();
  URL.revokeObjectURL(link.href);
});
update();
");
        html.Append("</script>\n</body>\n</html>\n");
        File.WriteAllText(Path.Combine(outFolder, "index.html"), html.ToString(), new UTF8Encoding(false));
        return images.Count + " images exported" + (skipped > 0 ? " (" + skipped + " could not be read)" : "");
    }
}
'@

Write-Host "Game folder: $GameFolder"
Write-Host "Output folder: $OutFolder"
$summary = [Sims2GameImages]::Run($GameFolder, $OutFolder)
Write-Host $summary
$page = Join-Path $OutFolder "index.html"
if (-not $NoOpen) {
    Write-Host "Opening $page"
    Start-Process $page
}
