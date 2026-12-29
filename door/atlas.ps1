# The door to AtlasVI (atlas.ps1): asks for a map's folder, then opens that map in its own copy of the game, with the island editor.
# Your real game, its mods and your saves are only read (the save is copied to game\data), never changed.
#   -Test: for test runs only (the exe runs under another name, no questions, the lock is left alone)
#   -Map: the map's folder, so that it does not ask;  -Check: only looks at the map, starts nothing (-Borrow: tries the port's saves and settings too);  -Paths: another file than paths.ini;  -Status: started by the launcher's window, which reads this file
#   -Play: only play on the map, without the editor (AtlasVI Travel);  -After: first wait until the program with this number is gone
param([switch]$Test, [string]$Map = '', [switch]$Check, [string]$Paths = '', [switch]$Borrow, [string]$Status = '', [switch]$Play, [int]$After = 0)
$ErrorActionPreference = 'Stop'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Lock = Join-Path $Here 'test.lock' # while this file is there, a test game has the word
function Say([string]$Text, [string]$Color = 'White') { Write-Host ('   ' + $Text) -ForegroundColor $Color }
# To the launcher's window: busy, open (the game runs), stop (what went wrong), done
function Report([string]$What, [string]$Text) { if ($Status) { try { [IO.File]::AppendAllText($Status, "$What|$Text`r`n") } catch { } } }
function Stop-Here([string]$Text) {
    Report 'stop' $Text
    Write-Host ''; Say $Text 'Yellow'; Write-Host ''
    if (-not $Test -and -not $Status) { [void](Read-Host '   Press Enter to close this window') }
    exit 1
}
# A map is a folder with map.ini in it: name, world (common, commoncrc, platform, stream, heights.txt), scripts and the editor's own files.
function Read-Map([string]$Folder) {
    $Folder = $Folder.Trim().Trim('"', "'").Trim(); if (-not $Folder) { return @{ why = 'No folder was given.' } }
    if ([IO.Path]::GetFileName($Folder) -eq 'map.ini') { $Folder = [IO.Path]::GetDirectoryName($Folder) }
    if (-not [IO.Path]::IsPathRooted($Folder)) { return @{ why = 'Please give the whole path, like D:\AtlasVI\maps\New Island' } }
    if (-not (Test-Path -LiteralPath $Folder -PathType Container)) { return @{ why = "This folder is not there: $Folder" } }
    $kit = 'This belongs to the Building Kit and must stay as it is. Open a copy of it instead.'; $inKit = '[\\/]Building Kit([\\/]|$)' # the Empty Canvas is the one original of every new map
    if ([IO.Path]::GetFullPath($Folder) -match $inKit) { return @{ why = $kit } }
    $ini = Join-Path $Folder 'map.ini'; if (-not (Test-Path -LiteralPath $ini)) { return @{ why = 'There is no map.ini in that folder, so it is not ready for AtlasVI yet.' } }
    $v = @{}; foreach ($l in [IO.File]::ReadAllLines($ini)) { $e = $l.IndexOf('='); if ($e -gt 0 -and $l[0] -ne ';') { $v[$l.Substring(0, $e).Trim()] = $l.Substring($e + 1).Trim() } }
    $full = { param($p) if ([IO.Path]::IsPathRooted($p)) { $p } else { [IO.Path]::GetFullPath((Join-Path $Folder $p)) } }
    $m = @{ why = ''; ini = $ini; folder = $Folder; name = $(if ($v['name']) { $v['name'] } else { Split-Path -Leaf $Folder }); world = & $full $(if ($v['world']) { $v['world'] } else { 'world' }); scripts = & $full $(if ($v['scripts']) { $v['scripts'] } else { 'scripts' }); pools = ''; textures = $(if ($v['textures']) { & $full $v['textures'] } else { '' }); floor = $v['floor']; bare = $v['bare_map'] -eq '1' }
    foreach ($f in 'stream', 'heights.txt', 'common', 'commoncrc', 'platform') { if (-not (Test-Path -LiteralPath (Join-Path $m.world $f))) { return @{ why = "A piece of the map $($m.name) is missing: $(Join-Path $m.world $f)" } } }
    if (-not [IO.Directory]::EnumerateFileSystemEntries((Join-Path $m.world 'stream')).GetEnumerator().MoveNext()) { return @{ why = "The world of the map $($m.name) is empty: $(Join-Path $m.world 'stream')" } }
    if (-not $v['heights'] -and -not $v['floor']) { return @{ why = "map.ini of $($m.name) has no line heights= or floor=" } }
    foreach ($k in 'tiles', 'edits') { if (-not $v[$k]) { return @{ why = "map.ini of $($m.name) has no line $k=" } } }
    if ((& $full $v['edits']) -match $inKit) { return @{ why = $kit } }
    foreach ($k in 'heights', 'allow', 'tiles', 'guide', 'twins', 'library', 'textures') { if ($v[$k] -and -not (Test-Path -LiteralPath (& $full $v[$k]))) { return @{ why = "A piece of the map $($m.name) is missing: $(& $full $v[$k])" } } }
    $p = Join-Path $m.world 'pools.txt'; if (Test-Path -LiteralPath $p) { $m.pools = [IO.File]::ReadAllText($p).Trim(); if (-not (Test-Path -LiteralPath $m.pools)) { return @{ why = "The colors of the map $($m.name) are missing: $($m.pools)" } } }
    return $m
}
# paths.ini, next to 'Open AtlasVI.cmd': where the game is, where the maps are, and the maps from other places.
function Read-Paths([string]$File) {
    $o = @{ game = ''; port = ''; saves = ''; folder = ''; last = ''; maps = @() }; $part = ''
    if (Test-Path -LiteralPath $File) {
        foreach ($l in [IO.File]::ReadAllLines($File)) {
            $l = $l.Trim(); if (-not $l -or $l[0] -eq ';') { continue }; if ($l[0] -eq '[') { $part = $l.Trim('[', ']', ' ').ToLower(); continue }
            $e = $l.IndexOf('='); if ($e -lt 1) { continue }; $k = $l.Substring(0, $e).Trim().ToLower(); $v = $l.Substring($e + 1).Trim().Trim('"'); if (-not $v) { continue }
            $v = $v.Replace('/', '\'); if ($part -eq 'game' -and $k -eq 'path') { $o.game = $v } elseif ($part -eq 'port' -and $k -eq 'folder') { $o.port = $v } elseif ($part -eq 'port' -and $k -eq 'saves') { $o.saves = $v } elseif ($part -eq 'maps' -and $k -eq 'folder') { $o.folder = $v } elseif ($part -eq 'maps' -and $k -eq 'last') { $o.last = $v } elseif ($part -eq 'maps' -and $k -match '^\d+$' -and $o.maps -notcontains $v) { $o.maps += $v }
        }
    }
    if (-not $o.folder) { $o.folder = [IO.Path]::GetFullPath((Join-Path $Here '..\maps')) }
    if (-not $o.port) { $o.port = Join-Path $env:LOCALAPPDATA 'AmericasLauncher\sources\vodka\target\release' }; if (-not $o.saves) { $o.saves = Join-Path $env:LOCALAPPDATA 'larp\data' }
    if (-not $o.game) { try { $o.game = "$((Get-Content -Raw -Encoding UTF8 (Join-Path $env:LOCALAPPDATA 'AmericasLauncher\config.json') | ConvertFrom-Json).GameExe)" } catch { } } # the AmericasLauncher knows where the game is
    return $o
}
# The add-ons somebody owns, as they switched them on in the AmericasLauncher; nothing there = none
function Read-Owned([string]$File) {
    try { $t = "$((Get-Content -Raw -Encoding UTF8 -LiteralPath $File -ErrorAction Stop | ConvertFrom-Json).runners.vodka.env.LARP_OWNED)"; if ($t -match '^[0-9A-Za-z]+(,[0-9A-Za-z]+)*$') { return $t } } catch { }
    return ''
}
function Write-Paths([string]$File, $O) {
    $t = @('; The paths AtlasVI uses. You can change them here or in the launcher.', '', '[game]', "path=$($O.game)", '', '[port]', '; the port you play with: its settings are read from here at every start, never changed', "folder=$($O.port)", '; its saves', "saves=$($O.saves)", '', '[maps]', '; every map in this folder is in the list by itself', "folder=$($O.folder)", '; the map you opened last', "last=$($O.last)", '; maps from other places (1=path, 2=path ...)'); $n = 0; foreach ($f in $O.maps) { $n++; $t += "$n=$f" }
    $keep = $false; if (Test-Path -LiteralPath $File) { foreach ($l in [IO.File]::ReadAllLines($File)) { if ($l.Trim().StartsWith('[')) { $keep = 'game', 'port', 'maps' -notcontains $l.Trim().Trim('[', ']', ' '); if ($keep) { $t += '' } }; if ($keep -and $l.Trim()) { $t += $l } } } # the launcher's look and parts that belong to other tools stay
    try { [IO.File]::WriteAllLines($File, $t, (New-Object Text.UTF8Encoding $true)) } catch { Say 'paths.ini could not be written.' 'Yellow' }
}
# Saves and settings belong to the port. AtlasVI only borrows a copy for one game: the saves lie outside AtlasVI's folder, and everything is gone again afterwards.
$Joiner = @'
using System; using System.Collections.Generic; using System.IO; using System.Runtime.InteropServices;
public static class AtlasJoin {
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern bool CreateHardLink(string to, string from, IntPtr no);
    // Makes the folder `to` hold links to all files of `map` and of the folders in `more`, which are parted by | (`more` wins). Only what differs is touched. The number of changes, or -1 when links cannot be made here.
    public static int Join(string map, string more, string to) {
        var want = new Dictionary<string, FileInfo>(StringComparer.OrdinalIgnoreCase); Directory.CreateDirectory(to); int n = 0;
        foreach (var f in new DirectoryInfo(map).EnumerateFiles("*", SearchOption.AllDirectories)) want[f.Name] = f;
        foreach (var m in more.Split('|')) foreach (var f in new DirectoryInfo(m).EnumerateFiles()) if (f.Extension != ".txt") want[f.Name] = f;
        foreach (var f in new DirectoryInfo(to).EnumerateFiles()) { FileInfo w; if (want.TryGetValue(f.Name, out w) && w.Length == f.Length && w.LastWriteTimeUtc == f.LastWriteTimeUtc) want.Remove(f.Name); else { f.Delete(); n++; } }
        foreach (var w in want) { if (!CreateHardLink(Path.Combine(to, w.Key), w.Value.FullName, IntPtr.Zero)) return -1; n++; }
        return n;
    }
    // The map's list with the lines of the road and house pieces; what the map says about the same numbers is left out.
    public static void Lines(string map, string more, string to) {
        var add = new List<string>(); foreach (var m in more.Split('|')) add.AddRange(File.ReadAllLines(Path.Combine(m, "lines.txt"))); var mine = new HashSet<string>(StringComparer.OrdinalIgnoreCase); foreach (var l in add) { var p = l.Split(' '); if (p.Length > 1 && p[0] != "U") mine.Add(p[1]); }
        using (var o = new StreamWriter(to, false, new System.Text.UTF8Encoding(false))) { o.NewLine = "\n"; foreach (var l in File.ReadLines(map)) { if (l.Length >= 18 && l[1] == ' ' && mine.Contains(l.Substring(2, 16))) continue; if (l.Length > 0) o.WriteLine(l); } foreach (var l in add) if (l.Length > 0) o.WriteLine(l); }
    }
}
'@
$Reader = @'
using System; using System.IO; using System.Linq; using System.Threading; using System.Threading.Tasks;
public static class AtlasStart {
    // Where one arrives on a map that began as open sea: on its own land, the nearest dry and even spot to the usual start (x, y). "" = there is land at the start already, or nowhere. Read from the plan that was built last (terrain.bin: 64 x 64 numbers a field, added to the sea floor).
    public static string Find(string built, float floor, float x, float y) {
        string plan = Path.Combine(built, "plan.json"), bin = Path.Combine(built, "terrain.bin"); if (!File.Exists(plan) || !File.Exists(bin)) return "";
        var m = System.Text.RegularExpressions.Regex.Match(File.ReadAllText(plan), "\"terrain\"\\s*:\\s*\\{[^}]*?\"fields\"\\s*:\\s*\\[(.*?)\\]\\s*\\}", System.Text.RegularExpressions.RegexOptions.Singleline); if (!m.Success) return "";
        var f = System.Text.RegularExpressions.Regex.Matches(m.Groups[1].Value, "\\[\\s*(-?\\d+)\\s*,\\s*(-?\\d+)\\s*\\]"); byte[] b = File.ReadAllBytes(bin); if (b.Length < f.Count * 16384) return ""; double best = 1e18; string o = "";
        for (int n = 0; n < f.Count; ++n) { int i = int.Parse(f[n].Groups[1].Value) * 64, j = int.Parse(f[n].Groups[2].Value) * 64, at = n * 16384; Func<int, int, float> h = (p, q) => floor + BitConverter.ToSingle(b, at + (q * 64 + p) * 4);
            if (x >= i && x < i + 64 && y >= j && y < j + 64 && h((int)x - i, (int)y - j) > 1) return "";
            for (int q = 6; q < 60; q += 6) for (int p = 6; p < 60; p += 6) { float z = h(p, q); if (z < 1.5f || Math.Abs(h(p - 4, q) - z) > 1 || Math.Abs(h(p + 4, q) - z) > 1 || Math.Abs(h(p, q - 4) - z) > 1 || Math.Abs(h(p, q + 4) - z) > 1) continue; double d = Math.Sqrt((i + p - x) * (double)(i + p - x) + (j + q - y) * (double)(j + q - y)) + (z < 4 ? 60 : 0); if (d < best) { best = d; o = (i + p) + " " + (j + q); } } }
        return o;
    }
}
public static class AtlasRead {
    // The map loader looks into every file of the map (tens of thousands on a big one) while the game already waits for a key; with a disk that has not seen them lately that takes 20 seconds, and whoever presses a key before gets the game's old land. Read once before the game opens, Windows has them ready and it takes one or two.
    public static int Once(string folder) {
        int n = 0; Parallel.ForEach(Directory.EnumerateFiles(folder), new ParallelOptions { MaxDegreeOfParallelism = 12 }, () => new byte[16], (f, s, b) => { try { using (var q = new FileStream(f, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete, 1)) q.Read(b, 0, 16); Interlocked.Increment(ref n); } catch (IOException) { } catch (UnauthorizedAccessException) { } return b; }, b => { });
        return n;
    }
}
'@
$Borrowed = 'bindings.ini', 'vise.ini', 'ViceHook.ini', 'RTX40MFG-UI.ini', 'RTX40MFG-UI-layout.ini', 'plugins\vise-menu-settings.json'
$Rooms = Join-Path ([IO.Path]::GetTempPath()) 'AtlasVI'
function Has-Save([string]$Folder) { # did the player get past the game's first questions and its legal terms with this port? The answers lie in <number>\saves\<player>\<room>: SettingsProfileSettings~... and Player~... Where it cannot be told: yes
    if (-not (Test-Path -LiteralPath $Folder -PathType Container)) { return $false }
    try { foreach ($t in [IO.Directory]::GetDirectories($Folder)) { $s = Join-Path $t 'saves'; if ([IO.Directory]::Exists($s)) { foreach ($p in [IO.Directory]::GetDirectories($s)) { foreach ($r in [IO.Directory]::GetDirectories($p)) { if ([IO.Directory]::GetDirectories($r, 'SettingsProfileSettings*').Length -and [IO.Directory]::GetDirectories($r, 'Player*').Length) { return $true } } } } }; return $false } catch { return $true }
}
function Need-Save($O) { # a map opens with a copy of the save. Without one the game would ask its first questions in that copy, at every start again, and its legal terms are for the player to read in their own game
    if (Has-Save $O.saves) { return }; $its = Port-Note $O 'dataDir'; if ($its -and (Has-Save $its)) { $O.saves = $its; return } # AtlasVI was set up before the game was started for the first time: the port's launcher knows the place by now
    Say "AtlasVI looked for it in $($O.saves)" 'DarkGray'; Stop-Here 'Your port has no save yet. Play the game with it first until you can walk around. If you did, check "Its saves" under Settings.'
}
function Borrow-Port($O) {
    if (-not (Test-Path -LiteralPath $O.port -PathType Container)) { Stop-Here "The port you play with is not there: $($O.port)  (paths.ini, [port] folder=)" }
    if (-not (Test-Path -LiteralPath $O.saves -PathType Container)) { Stop-Here "The port's saves are not there: $($O.saves)  (paths.ini, [port] saves=)" }
    Return-Port
    foreach ($f in $Borrowed) { $from = Join-Path $O.port $f; if (Test-Path -LiteralPath $from) { Copy-Item -LiteralPath $from -Destination (Join-Path $Here $f) -Force } }
    $room = Join-Path $Rooms (Get-Date -Format 'yyyy-MM-dd_HH-mm-ss-fff'); [void](New-Item -ItemType Directory -Force $Rooms); $script:Held = [IO.File]::Open("$room.used", 'Create', 'Write', 'None'); [void](New-Item -ItemType Directory -Force $room) # held open as long as this start lives: another start leaves the copy alone
    [void](robocopy.exe $O.saves.TrimEnd('\') $room /E /R:1 /W:1 /NJH /NJS /NFL /NDL /NP); if ($LASTEXITCODE -ge 8) { Return-Port; Stop-Here 'Your saves could not be copied for this map. Is the disk full, or does another program use them?' }
    return $room
}
function Set-PlainPictures([string]$Room) { # frame generation puts made-up pictures between the game's own. The editor's menu is missing in those, and ground that moves under the brush is guessed wrongly: both flicker. So it is off while one builds, only in this copy of the settings; F10 can turn it on again
    foreach ($f in @(Get-ChildItem -LiteralPath $Room -Recurse -File -Filter 'settings.ini' -ErrorAction SilentlyContinue)) {
        try { $t = [IO.File]::ReadAllText($f.FullName); $n = [regex]::Replace($t, '(?m)^([ \t]*frame_generation[ \t]*=)[^\r\n]*', '$1 off'); if ($n -ne $t) { [IO.File]::WriteAllText($f.FullName, $n); Say 'Frame generation is off while you build, so nothing flickers. Your own setting stays as it is.' 'DarkGray' } } catch { }
    }
}
$Ports = 'vodka-continued.exe', 'vodka.exe' # the programs AtlasVI can start. Where both lie in one folder, the newer project is the one that is played with
$Tried = '0.9.7', '1.2.0', '1.2.1' # the versions of VISE AtlasVI was tested with, the newest last
function Vise-Version([string]$Folder) { try { return "$(([IO.File]::ReadAllText((Join-Path $Folder 'vise-bundle.json')) | ConvertFrom-Json).version)" } catch { return '' } }
$ViseMust = 'vise_core.dll', 'xinput1_4.dll', 'vise-bundle.json', 'plugins\vise-luau.asi', 'plugins\vise-vfs.asi'
function Port-Program([string]$Folder) { foreach ($n in $Ports) { if (Test-Path -LiteralPath (Join-Path $Folder $n) -PathType Leaf) { return $n } }; return '' }
function Port-Mark([string]$Folder) { $n = Port-Program $Folder; if ($n) { $i = Get-Item -LiteralPath (Join-Path $Folder $n); "$n|$($i.Length)|$($i.LastWriteTimeUtc.Ticks)" } } # which program it is: another one is noticed by this
function Port-Note($O, [string]$Name) { # what the launcher of VODKA and Vodka Continued wrote down, when it is the one that starts this port: it has places of its own for saves and shaders
    foreach ($f in (Join-Path $O.port 'launcher-config.json'), (Join-Path $env:APPDATA 'app.skuza.vodka\launcher-config.json')) { # beside it when it is kept in one folder
        try { $n = (Get-Content -Raw -Encoding UTF8 -LiteralPath $f -ErrorAction Stop | ConvertFrom-Json).paths; if ([IO.Path]::GetFullPath((Split-Path -Parent $n.larpExe)).TrimEnd('\') -eq [IO.Path]::GetFullPath($O.port).TrimEnd('\')) { return "$($n.$Name)" } } catch { }
    }
    return ''
}
function Newer-Vise($O) { # the port has a newer VISE than AtlasVI's copy, all of it, and one that was tested. One nobody has tried stays out, and what works here stays
    if (-not (Port-Program $O.port)) { return $false }; foreach ($f in $ViseMust) { if (-not (Test-Path -LiteralPath (Join-Path $O.port $f))) { return $false } }
    $h = Vise-Version $Here; return ($h -and [array]::IndexOf($Tried, (Vise-Version $O.port)) -gt [array]::IndexOf($Tried, $h))
}
function Fill-Door($O, [switch]$Again, [switch]$NewVise) { # the first start on a PC: AtlasVI's own copy of the port, without the player's mods. Only read from the port, nothing is changed there. Again: the port is another one now, VISE stays as it is. NewVise: only VISE
    $prog = Port-Program $O.port; $mark = Port-Mark $O.port; $game = 'D3D12', 'dlss', 'dlss-int8', 'fsr', 'mfg', 'shader-replace', 'streamline', 'xess', 'RTXMFG-Universal.json', 'shader-replace.sha256', $prog # the program last: only a full copy has it
    $vise = 'profiles', 'scripts\lib', 'plugins\locales', 'plugins\vise-luau.asi', 'plugins\vise-menu.asi', 'plugins\vise-mnk.asi', 'plugins\vise-textures.asi', 'plugins\vise-vfs.asi', 'ViceHook.dll', 'vise_core.dll', 'xinput1_4.dll', 'vise-bundle.json'
    if (-not (Test-Path -LiteralPath $O.port -PathType Container)) { Stop-Here "The port you play with is not there: $($O.port)  (set it in the launcher's Settings)" }
    if (-not $prog) { Stop-Here "There is no vodka-continued.exe and no vodka.exe in $($O.port). AtlasVI works with Vodka Continued and with VODKA." }
    if ($Again) { $vise = @() } else {
    foreach ($f in $ViseMust) { if (-not (Test-Path -LiteralPath (Join-Path $O.port $f))) { Stop-Here 'VISE is not in your port yet, and AtlasVI needs it. Get it from github.com/letilav0/VISE, put it in as its page says, then open AtlasVI again.' } }
    $v = Vise-Version $O.port; if ($Tried -notcontains $v) { Say "Your VISE is $v. AtlasVI was only tested with VISE $($Tried -join ' and ')." 'Yellow' } }
    if ($NewVise) { $game = @(); $t = "Your port has a newer VISE ($v), AtlasVI takes it along"; Report 'busy' "$t..."; Say "$t..." } else {
    $t = if ($Again) { 'Your port is a new one: getting a copy of it ready' } else { 'First start: getting a copy of your port ready' }; Report 'busy' "$t (about 600 MB)..."; Say "$t, without your mods (about 600 MB)..." }
    foreach ($f in $vise + $game) { # vise-bundle.json is the last of VISE: a copy that broke off is made again at the next start
        $from = Join-Path $O.port $f; $to = Join-Path $Here $f; if (-not (Test-Path -LiteralPath $from)) { continue }
        if (Test-Path -LiteralPath $from -PathType Container) { [void](robocopy.exe $from $to $(if ($game -contains $f) { '/MIR' } else { '/E' }) /MT:8 /R:1 /W:1 /NJH /NJS /NFL /NDL /NP); if ($LASTEXITCODE -ge 8) { Stop-Here "This could not be copied from your port: $f. Is the disk full?" } }
        else { [void](New-Item -ItemType Directory -Force (Split-Path -Parent $to)); Copy-Item -LiteralPath $from -Destination "$to.part" -Force; Move-Item -LiteralPath "$to.part" -Destination $to -Force }
    }
    if ($NewVise) { return }
    $ini = Join-Path $Here 'vise.ini'; if (-not (Test-Path -LiteralPath $ini)) { [IO.File]::WriteAllText($ini, "[vise]`r`nenable_overlay = true`r`ntick_hz = 60`r`ngame_tick = frame`r`nlog_level = info`r`nenable_luau_watch = true`r`n`r`n[luau]`r`nmax_scripts = 32`r`n") }
    foreach ($n in $Ports) { if ($n -ne $prog) { Remove-Item -LiteralPath (Join-Path $Here $n) -Force -ErrorAction SilentlyContinue } }; [IO.File]::WriteAllText((Join-Path $Here 'port.txt'), $mark)
    Say 'The copy is ready.' 'Green'
}
function Clear-Live($M) { # what was built while the game ran: the map has it already, these were only links and notes for that one game
    $d = Join-Path $M.folder 'live'; if (-not (Test-Path -LiteralPath $d -PathType Container)) { return }
    Get-ChildItem -LiteralPath $d -Directory | Where-Object { $_.Name -match '^\d{4}-\d\d-\d\d_\d\d-\d\d-\d\d-\d{3}(-\w+)?$' } | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Recurse -Force -ErrorAction SilentlyContinue }
    if (-not (Get-ChildItem -LiteralPath $d -Force)) { Remove-Item -LiteralPath $d -Force -ErrorAction SilentlyContinue }
}
function Keep-Notes([string]$From, [string]$To) { # what the map's builder said at every Build of this game: Clear-Live takes the rest away
    try { foreach ($b in @(Get-ChildItem -LiteralPath $From -Directory -ErrorAction Stop)) { foreach ($f in 'build.log', 'steps.txt') { $q = Join-Path $b.FullName $f; if (Test-Path -LiteralPath $q) { $t = Join-Path $To "builds\$($b.Name)"; [void](New-Item -ItemType Directory -Force $t); Copy-Item -LiteralPath $q $t -ErrorAction SilentlyContinue } } } } catch { }
}
# Only one editor at a time, also when there are two copies of AtlasVI on the PC: two of them could save over each other, and two games need more memory than most PCs have.
function Open-Games { Get-Process -Name vodka, vodka-continued, vodka-test, game_scarlett_master -ErrorAction SilentlyContinue }
function Stop-Open($Games) { # says which one it is: a game that lies beside this script's twin was started by AtlasVI
    $ours = @($Games | Where-Object { $_.Path -and (Test-Path -LiteralPath (Join-Path (Split-Path -Parent $_.Path) 'atlas.ps1')) })
    Stop-Here $(if ($ours.Count) { 'AtlasVI is open already. Only one editor can run at a time: go back to its game, or close it first.' } else { 'A game is still open. Close it first, then try again.' })
}
function Take-Turn { # one start at a time. Both files stay open as long as this start lives: one belongs to this copy, the other one to all copies on the PC
    $script:Opening = @(); [void](New-Item -ItemType Directory -Force $Rooms)
    foreach ($f in (Join-Path $Here 'open.lock'), (Join-Path $Rooms 'open.lock')) { try { $script:Opening += [IO.File]::Open($f, 'OpenOrCreate', 'Write', 'None') } catch { Stop-Here 'AtlasVI is already opening a map. Wait for its game, or close its window first.' } }
}
function End-Turn { foreach ($f in $script:Opening) { $f.Dispose() }; $script:Opening = @() }
function Free-Room([string]$Room) { # true when no other start uses this copy of the saves
    $u = "$Room.used"; if (-not (Test-Path -LiteralPath $u)) { return $true }; try { [IO.File]::Open($u, 'Open', 'Write', 'None').Dispose(); return $true } catch { return $false }
}
function Return-Port { # also what a game before left behind, if this window was closed too early
    if ($script:Held) { $script:Held.Dispose(); $script:Held = $null }
    foreach ($f in $Borrowed) { $t = Join-Path $Here $f; if (Test-Path -LiteralPath $t) { Remove-Item -LiteralPath $t -Force -ErrorAction SilentlyContinue } }
    if (Test-Path -LiteralPath $Rooms) { Get-ChildItem -LiteralPath $Rooms -Directory | Where-Object { $_.Name -match '^\d{4}-\d\d-\d\d_\d\d-\d\d-\d\d-\d{3}$' } | Where-Object { Free-Room $_.FullName } | ForEach-Object { Remove-Item -LiteralPath $_.FullName -Recurse -Force -ErrorAction SilentlyContinue; if (-not (Test-Path -LiteralPath $_.FullName)) { Remove-Item -LiteralPath "$($_.FullName).used" -Force -ErrorAction SilentlyContinue } } }
}
function Port-Name([string]$Folder) { # what one starts to play without the editor: a program we know, else the biggest one in the port's folder, by the name it gives itself
    $n = Port-Program $Folder; if ($n) { return $(if ($n -eq 'vodka.exe') { 'VODKA' } else { 'Vodka Continued' }) }
    $e = Get-ChildItem -LiteralPath $Folder -Filter *.exe -File -ErrorAction SilentlyContinue | Sort-Object Length -Descending | Select-Object -First 1; if (-not $e) { return '' }
    $n = "$($e.VersionInfo.ProductName)".Trim(); if ($n -and $n.Length -lt 40) { $n } else { $e.BaseName }
}
function Live-Place($M) { # where a build made in the game lands: in the map's own folder. A builder of an older kind only writes beside itself
    $live = Join-Path $M.folder 'live'; $line = [IO.File]::ReadAllLines((Join-Path $M.folder 'map.ini')) | Where-Object { $_ -match '^\s*builder\s*=\s*\S' } | Select-Object -Last 1; if (-not $line) { return $live }
    $home_ = Split-Path -Parent ([IO.Path]::GetFullPath([IO.Path]::Combine($M.folder, ($line -replace '^\s*builder\s*=\s*', '').Trim()))); $old = Join-Path $home_ 'build_edits.py'
    if ((Test-Path -LiteralPath $old) -and [IO.File]::ReadAllText($old).Contains('the out folder must lie in work')) { return (Join-Path $home_ 'live') }
    return $live
}
function Find-Python { # the program that runs the map's builder: AtlasVI's own one, else the one of this PC. The empty answer means there is none
    $own = Join-Path (Split-Path -Parent $Here) 'Building Kit\Canvas tools\python\python.exe'; if (Test-Path -LiteralPath $own) { return $own }
    foreach ($c in 'py.exe', 'python.exe') { try { $e = Get-Command $c -CommandType Application -ErrorAction Stop | Select-Object -First 1; $w = if ($c -eq 'py.exe') { & $e.Source -3 -I -c 'import sys;print(sys.executable)' } else { & $e.Source -I -c 'import sys;print(sys.executable)' }; if ($LASTEXITCODE -eq 0 -and $w -and (Test-Path -LiteralPath "$w")) { return "$w" } } catch { } }
    return ''
}
function Get-Maps($O) { # the ready ones: first those in the maps folder, then the others
    $all = @(); if (Test-Path -LiteralPath $O.folder) { $all += @(Get-ChildItem -LiteralPath $O.folder -Directory | Sort-Object Name | Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'map.ini') } | ForEach-Object { $_.FullName }) }
    foreach ($f in $O.maps) { if ($all -notcontains $f) { $all += $f } }; foreach ($f in $all) { $t = Read-Map $f; if (-not $t.why) { $t } }
}
function Show-Maps($List, $Last) { $n = 0; foreach ($t in $List) { $n++; if ($n -gt 9) { break }; if ($Last -and $t.folder -eq $Last.folder) { Say "  $n   $($t.name)   (last time)" 'Green' } else { Say "  $n   $($t.name)" } } }
function Choose-Map($List, $Last) { # opens the last map by itself; a number takes another one, N asks for a new one, F for the maps folder
    Say 'Your maps:' 'Cyan'; Show-Maps $List $Last; Write-Host ''; if ([Console]::IsInputRedirected) { return $Last }
    Say 'Press a number for that map, N for a new map, or F to set the maps folder.'; while ([Console]::KeyAvailable) { [void][Console]::ReadKey($true) }
    for ($left = 50; $left -gt 0; $left--) {
        if ($left % 10 -eq 0) { Write-Host -NoNewline ("`r   $($Last.name) opens in $($left / 10)...  ") -ForegroundColor Green }
        while ([Console]::KeyAvailable) {
            $k = [Console]::ReadKey($true); if ($k.Key -eq 'Enter') { Write-Host ''; return $Last }; if ($k.Key -eq 'N' -or $k.Key -eq 'F') { Write-Host ''; Write-Host ''; return "$($k.Key)" }
            $d = [int]$k.KeyChar - 48; if ($d -ge 1 -and $d -le 9 -and $d -le @($List).Count) { Write-Host ''; return @($List)[$d - 1] }
        }
        Start-Sleep -Milliseconds 100
    }
    Write-Host ''; return $Last
}
function Ask-Map($List) {
    Say 'Which map do you want to open first?' 'Cyan'; $n = @($List).Count
    if ($n) { Show-Maps $List $null; Write-Host ''; Say 'Type a number, or the path of a map (you can drag its folder in here).' } else { Say 'Type the path of its folder, or drag the folder into this window.' }
    Say 'F sets the folder where your maps are.'
    while ($true) {
        Write-Host ''; $answer = Read-Host '   Map'; $t = "$answer".Trim(); if ($t -eq 'F') { return 'F' }; if ($t -match '^[1-9]$' -and [int]$t -le $n) { return @($List)[[int]$t - 1] }
        $m = Read-Map $t; if (-not $m.why) { return $m }
        Say $m.why 'Yellow'; if ($null -eq $answer) { exit 1 }
    }
}
function Ask-Folder([string]$Now) { # Enter alone keeps it
    Say 'Where are your maps?' 'Cyan'; Say "Now: $Now"; Say 'Type the path of the folder, or drag it in here. Enter keeps it.'
    while ($true) {
        Write-Host ''; $t = "$(Read-Host '   Maps folder')".Trim().Trim('"', "'").Trim(); if (-not $t) { return $Now }
        if ([IO.Path]::IsPathRooted($t) -and (Test-Path -LiteralPath $t -PathType Container)) { return [IO.Path]::GetFullPath($t) }; Say "This folder is not there: $t" 'Yellow'
    }
}
if (-not $Status) { Clear-Host }
Write-Host ''
Say '~ ~ ~   A T L A S  V I   ~ ~ ~' 'Cyan'
Say 'shape your own island' 'DarkCyan'
Write-Host ''
try {
    if ($After) { Say 'One moment, the game closes first...'; Wait-Process -Id $After -Timeout 60 -ErrorAction SilentlyContinue; Start-Sleep -Milliseconds 500 }
    # 1. Is anything in the way?
    if (-not $Check) { $open = Open-Games; if ($open) { Stop-Open $open }; Take-Turn }
    $mine = $env:ATLASVI_MY_LOCK -eq '1' # the lock may be held for the person who plays
    if ((Test-Path $Lock) -and -not $Test -and -not $Check -and -not $mine) { Stop-Here 'A test is running (door\test.lock). Try again when it is over.' }
    $loader = Get-Item -LiteralPath (Join-Path $Here 'plugins\AtlasVILoader.asi') -ErrorAction SilentlyContinue; $tell = 'ATLASVI_LOADER' # AtlasVI Loader, the plugin that loads a map: it reads ATLASVI_LOADER_LIST and so on
    if (-not $loader) { # its name before: what it is told is named after its file, IslandWorld.asi reads ISLAND_WORLD_LIST
        $loader = Get-ChildItem -Path (Join-Path $Here 'plugins\*World.asi') -File -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -First 1
        if (-not $loader) { Stop-Here 'A piece of AtlasVI is missing: AtlasVI Loader, the plugin that loads maps. Please get AtlasVI again.' }
        $tell = ($loader.BaseName -creplace '(?<=[a-z])(?=[A-Z])', '_').ToUpperInvariant()
    }
    if (-not $Paths) { $Paths = [IO.Path]::GetFullPath((Join-Path $Here '..\paths.ini')) }
    $o = Read-Paths $Paths
    if (-not $Check -and (Test-Path -LiteralPath $o.port -PathType Container)) { Need-Save $o }
    if (-not $Check) { # the copy follows the port: who changes to another one gets it here too. A copy that was put here by hand (no port.txt) stays
        $was = Join-Path $Here 'port.txt'; $now = Port-Mark $o.port
        if (-not (Port-Program $Here)) { Fill-Door $o } elseif ($now -and (Test-Path -LiteralPath $was) -and [IO.File]::ReadAllText($was).Trim() -ne $now) { Fill-Door $o -Again }
        if ((Test-Path -LiteralPath $was) -and (Newer-Vise $o)) { Fill-Door $o -NewVise }
    }
    $prog = Port-Program $Here
    foreach ($f in $(if ($prog) { $prog } else { 'vodka-continued.exe' }), 'plugins\IslandSculptor.asi') {
        if (-not (Test-Path (Join-Path $Here $f))) { Stop-Here "A piece of AtlasVI is missing: $f. Please get AtlasVI again." }
    }
    while (-not $o.game -or -not (Test-Path -LiteralPath $o.game -PathType Leaf)) {
        if ($Test -or $Status -or [Console]::IsInputRedirected) { Stop-Here "The game was not found: $($o.game)" }
        if ($o.game) { Say "The game is not there: $($o.game)" 'Yellow' }; Say 'Where is the game? Type the path of its .exe, or drag the file in here.' 'Cyan'; $o.game = "$(Read-Host '   Game')".Trim().Trim('"', "'").Trim(); Write-Host ''
    }
    $game = $o.game
    $free = [math]::Round((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB, 1)
    if ($free -lt 11 -and -not $Status -and -not $Play -and -not $Test -and -not $Check) {
        Say "Your PC is a little full right now (only $free GB of memory free)." 'Yellow'
        Say 'Closing the browser and other programs makes the island run smoother.' 'Yellow'
        [void](Read-Host '   Press Enter to go on')
    }
    # 2. Which map?
    $m = $null
    if ($Map) { $Map = $Map.Replace('/', '\').TrimEnd('\'); $m = Read-Map $Map; if ($m.why) { Stop-Here $m.why } }
    while (-not $m) {
        $list = @(Get-Maps $o); $lastMap = $list | Where-Object { $_.folder -eq $o.last } | Select-Object -First 1; $a = 'N'
        if ($lastMap) { $a = Choose-Map $list $lastMap } elseif ($o.last -and (Read-Map $o.last).why) { Say "The map you used last is not there any more: $($o.last)" 'Yellow'; Write-Host '' }
        if ($a -eq 'N') { $a = Ask-Map $list }
        if ($a -eq 'F') { Write-Host ''; $o.folder = Ask-Folder $o.folder; Write-Paths $Paths $o; Write-Host '' } else { $m = $a }
    }
    $o.last = $m.folder; if (@(Get-Maps $o | ForEach-Object { $_.folder }) -notcontains $m.folder) { $o.maps += $m.folder }
    Write-Host ''; Say "Map: $($m.name)" 'Green'; Write-Host ''
    if ($Check) { Say "folder $($m.folder)"; Say "world $($m.world)"; if ($Borrow) { $data = Borrow-Port $o; Say "borrowed $data"; Get-ChildItem -LiteralPath $data -Name | ForEach-Object { Say "  $_" }; foreach ($f in $Borrowed) { Say "  $f $(Test-Path -LiteralPath (Join-Path $Here $f))" }; Return-Port; Say "left $(Test-Path -LiteralPath $data) $(@($Borrowed | Where-Object { Test-Path -LiteralPath (Join-Path $Here $_) }).Count)" }; if (-not $Test) { Write-Paths $Paths $o }; exit 0 }
    if (-not $Test -and -not $Status) { Write-Paths $Paths $o } # the launcher's window keeps paths.ini itself
    Report 'busy' "Putting $($m.name) in place..."
    # The map's own pieces take the place of the last map's.
    foreach ($f in 'common', 'commoncrc', 'platform') { [void](robocopy.exe (Join-Path $m.world $f) (Join-Path $Here "mods\$f") /MIR /R:1 /W:1 /NJH /NJS /NFL /NDL /NP); if ($LASTEXITCODE -ge 8) { Stop-Here 'The map could not be put in place. Please open an issue on GitHub.' } }
    # Pictures the map brings along (textures= in map.ini, today the green leaves): VISE's own plugin for them reads this folder. A map without any gets none of the last map's.
    $skins = Join-Path $Here 'mods\textures'
    if ($m.textures) { [void](robocopy.exe $m.textures $skins /MIR /R:1 /W:1 /NJH /NJS /NFL /NDL /NP); if ($LASTEXITCODE -ge 8) { Say 'The pictures of this map could not be put in place, so the leaves may look brown.' 'Yellow' } }
    elseif (Test-Path -LiteralPath $skins) { Remove-Item -LiteralPath $skins -Recurse -Force }
    foreach ($f in 'scripts', 'plugins', 'logs') { [void](New-Item -ItemType Directory -Force (Join-Path $Here $f)) }
    Get-ChildItem (Join-Path $Here 'scripts') -Filter *.luau -File | Remove-Item
    if (Test-Path -LiteralPath $m.scripts) { Get-ChildItem -LiteralPath $m.scripts -Filter *.luau -File | Copy-Item -Destination (Join-Path $Here 'scripts') }
    # The script that brings one to the starting spot is a copy in every map. When the canvas tools have a newer one, the newer one runs, with this map's own spot. The map's file stays as it is.
    $kitScript = Join-Path (Split-Path -Parent $Here) 'Building Kit\Canvas tools\own\empty_map.luau'; $mine = Join-Path $Here 'scripts\empty_map.luau'
    if ($tell -eq 'ATLASVI_LOADER' -and (Test-Path -LiteralPath $kitScript) -and (Test-Path -LiteralPath $mine)) {
        $old = [IO.File]::ReadAllText($mine); $young = [IO.File]::ReadAllText($kitScript); $v1 = [regex]::Match($old, '\A-- [^\n]*?(\d+\.\d+\.\d+)'); $v2 = [regex]::Match($young, '\A-- [^\n]*?(\d+\.\d+\.\d+)'); $spot = [regex]::Match($old, '(?m)^local MID = \{[^}\r\n]*\}')
        if ($v1.Success -and $v2.Success -and $spot.Success -and [version]$v2.Groups[1].Value -gt [version]$v1.Groups[1].Value) { [IO.File]::WriteAllText($mine, ([regex]'(?m)^local MID = \{[^}\r\n]*\}').Replace($young, $spot.Value.Replace('$', '$$'), 1)); Say "The map's script runs in its newer version $($v2.Groups[1].Value)" }
    }
    if ($m.floor) { # a map that began as open sea: one arrives on its own land, if it has some. Only the copy of the script is changed
        foreach ($f in Get-ChildItem (Join-Path $Here 'scripts') -Filter *.luau -File) {
            $t = [IO.File]::ReadAllText($f.FullName); if ($t -notmatch '(?m)^local MID = \{ x = (-?[\d.]+), y = (-?[\d.]+), z = ([\d.]+) \}') { continue }; $was = $Matches[0]; $c = [Globalization.CultureInfo]::InvariantCulture; $mx = [float]::Parse($Matches[1], $c); $my = [float]::Parse($Matches[2], $c); $mz = $Matches[3]
            try { if (-not ('AtlasStart' -as [type])) { Add-Type -TypeDefinition $Reader }; $spot = [AtlasStart]::Find((Join-Path $m.world 'built'), [float]::Parse($m.floor, $c), $mx, $my) } catch { $spot = '' }
            if ($spot) { $q = $spot.Split(' '); [IO.File]::WriteAllText($f.FullName, $t.Replace($was, "local MID = { x = $($q[0]).0, y = $($q[1]).0, z = $mz }")); Say "You arrive on your own land ($spot)" }
        }
    }
    # The map's files, the editor's blank road pieces and the Library's houses, side by side: links to the same files, so they take no room. Nothing in the map's own folder changes.
    $stream = Join-Path $m.world 'stream'; $heights = Join-Path $m.world 'heights.txt'; $strips = $null; $solids = $null
    $pieces = Join-Path (Split-Path -Parent $Here) 'Building Kit\Road pieces'
    if (-not (Test-Path -LiteralPath (Join-Path $pieces 'strips.txt'))) { # made together with the ground: its ground.ini says where
        $g = Join-Path (Split-Path -Parent $Here) 'Building Kit\Ground\ground.ini'
        if (Test-Path -LiteralPath $g) { foreach ($l in [IO.File]::ReadAllLines($g)) { if ($l -match '^\s*roads\s*=\s*(.+?)\s*$') { $pieces = [IO.Path]::GetFullPath([IO.Path]::Combine((Split-Path -Parent $g), $Matches[1])) } } }
    }
    $more = @(); $road = Join-Path $pieces 'strips.txt'; if (Test-Path -LiteralPath $road) { $more += $pieces }
    $houses = Join-Path (Split-Path -Parent $Here) 'Building Kit\House pieces'; if ($Test -and $env:ATLASVI_TEST_HOUSES) { $houses = $env:ATLASVI_TEST_HOUSES }; if (Test-Path -LiteralPath (Join-Path $houses 'lines.txt')) { $more += $houses } # whole houses for the Library, on every map
    if ($more.Count) {
        Add-Type -TypeDefinition $Joiner; $to = Join-Path $Here ('joined\' + ($m.name -replace '[^\w \-]', '_')); $n = [AtlasJoin]::Join($stream, ($more -join '|'), (Join-Path $to 'stream'))
        if ($n -ge 0) { [AtlasJoin]::Lines($heights, ($more -join '|'), (Join-Path $to 'heights.txt')); $stream = Join-Path $to 'stream'; $heights = Join-Path $to 'heights.txt'; if ($more[0] -eq $pieces) { $strips = $road }; Say "Road pieces and houses are ready ($n files put in place)" }
        else { Say 'The road pieces and houses cannot stand beside this map (another drive?). Roads are drawn by the editor only.' 'Yellow' }
        # the unseen, solid twins of the road pieces: they make roads and bridges firm. They come with the houses; made by an older version they lie in a folder of their own
        $firm = Join-Path $houses 'solids.txt'
        $solid = Join-Path (Split-Path -Parent $Here) 'Building Kit\Road solids'; $add = Join-Path $solid 'addon'
        if ($strips -and ($more -contains $houses) -and (Test-Path -LiteralPath $firm)) { $solids = $firm; Say 'Roads and bridges are solid' }
        elseif ($strips -and (Test-Path -LiteralPath (Join-Path $solid 'solids.txt')) -and (Test-Path -LiteralPath $add) -and [AtlasJoin]::Join($add, $add, (Join-Path $stream 'addon')) -ge 0) { $solids = Join-Path $solid 'solids.txt'; Say 'Roads and bridges are solid' }
    }
    [IO.File]::WriteAllText((Join-Path $Here 'vise-vfs.ini'), "[vfs]`r`nstream_dir = `"$stream`"`r`n")
    # 3. A copy of the port's saves and settings, for this one game only.
    Report 'busy' 'Reading your save and settings from your port...'
    $data = Borrow-Port $o; if (-not $Play) { Set-PlainPictures $data }
    # 4. The start.
    $stamp = Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'
    $logs = Join-Path $Here "logs\$stamp"
    [void](New-Item -ItemType Directory -Force $logs)
    Get-ChildItem Env: | Where-Object { $_.Name -like 'LARP_*' -and -not $Test -and $env:ATLASVI_MY_LOCK -ne '1' } | ForEach-Object { Remove-Item "Env:$($_.Name)" }
    $env:LARP_RT = 'hardware'; $env:LARP_RAIN_FIX = '1'; $env:LARP_NO_MODS = '0'
    if (-not $env:LARP_CACHE_DIR) { $c = Port-Note $o 'cacheDir'; if ($c -and (Test-Path -LiteralPath $c -PathType Container)) { $env:LARP_CACHE_DIR = $c } } # the shaders that are made already
    foreach ($u in @(@('LARP_DLSS_PATH', 'dlss', 'nvngx_dlss.dll'), @('LARP_FSR_PATH', 'fsr', 'amd_fidelityfx_loader_dx12.dll'), @('LARP_XESS_PATH', 'xess', 'libxess.dll'))) { $f = Join-Path $Here $u[1]; if (Test-Path -LiteralPath (Join-Path $f $u[2])) { Set-Item "Env:$($u[0])" $f } } # where the port finds DLSS, FSR and XeSS. Without them nothing smooths the picture while the camera moves
    $own = Read-Owned (Join-Path $env:LOCALAPPDATA 'AmericasLauncher\launch-options.json'); if ($own) { $env:LARP_OWNED = $own }
    $env:LARP_DATA_DIR = $data
    $env:LARP_MODS_DIR = Join-Path $Here 'nativemods'
    # What the editor is told: that this save is only a copy (money, character and the like work on nothing else), how the port is called, and which maps there are.
    if ($Status) { $env:ATLASVI_STATUS = $Status } else { Remove-Item Env:ATLASVI_STATUS -ErrorAction SilentlyContinue } # where the game tells the launcher's window what it is doing
    if ($Play) { $env:ATLASVI_PLAY = '1' } else { Remove-Item Env:ATLASVI_PLAY -ErrorAction SilentlyContinue }
    $env:ATLASVI_BORROWED = '1'; $env:ATLASVI_PORT = Port-Name $o.port; $next = Join-Path $Here 'next-map.txt'; Remove-Item -LiteralPath $next -ErrorAction SilentlyContinue
    $env:ATLASVI_NEXT = $next; $env:ATLASVI_MAPS = Join-Path $logs 'maps.txt'; if (-not $list) { $list = @(Get-Maps $o) }; [IO.File]::WriteAllLines($env:ATLASVI_MAPS, [string[]]@($list | ForEach-Object { "$($_.name)`t$(if ($_.folder -eq $m.folder) { '*' })$($_.folder)" }))
    $env:ATLASVI_ASSETS = Join-Path (Split-Path -Parent $Here) 'Building Kit\Assets' # what the editor can place, the same for every map
    Set-Item "Env:${tell}_LIST" $heights
    $py = Find-Python; if ($py) { $env:ATLASVI_PYTHON = $py } else { Remove-Item Env:ATLASVI_PYTHON -ErrorAction SilentlyContinue } # for the Build button
    if ($strips) { $env:ATLASVI_STRIPS = $strips } else { Remove-Item Env:ATLASVI_STRIPS -ErrorAction SilentlyContinue }
    if ($solids) { $env:ATLASVI_ROAD_SOLIDS = $solids } else { Remove-Item Env:ATLASVI_ROAD_SOLIDS -ErrorAction SilentlyContinue }
    Remove-Item "Env:${tell}_POOLS", "Env:${tell}_BARE_MAP" -ErrorAction SilentlyContinue
    if ($m.pools) { Set-Item "Env:${tell}_POOLS" $m.pools }
    if ($m.bare) { Set-Item "Env:${tell}_BARE_MAP" '2' }
    Set-Item "Env:${tell}_PLACES" (Join-Path $logs 'places.txt')
    Clear-Live $m; $live = Live-Place $m; [void](New-Item -ItemType Directory -Force $live); $env:ATLASVI_LIVE = $live
    $env:SCULPTOR_ISLAND = $m.ini; if (-not $Test) { Remove-Item Env:SCULPTOR_EDITS -ErrorAction SilentlyContinue }
    $exe = Join-Path $Here $(if ($Test) { 'vodka-test.exe' } else { $prog })
    if ($Test) { Copy-Item (Join-Path $Here $prog) $exe -Force }
    if (Test-Path -LiteralPath $stream) { Report 'busy' "Reading your map's files..."; try { if (-not ('AtlasRead' -as [type])) { Add-Type -TypeDefinition $Reader }; $w = [Diagnostics.Stopwatch]::StartNew(); $n = [AtlasRead]::Once($stream); Say ("Your map's files are read ({0} in {1:n1} s)" -f $n, $w.Elapsed.TotalSeconds) } catch { Say "The map's files could not be read ahead: $($_.Exception.Message)" 'Yellow' } }
    Remove-Item (Join-Path $Here 'vise.log') -ErrorAction SilentlyContinue
    $open = Open-Games; if ($open) { Return-Port; Clear-Live $m; Stop-Open $open } # opened while this map was being made ready
    $p = Start-Process -FilePath $exe -ArgumentList 'run', ('"' + $game + '"'), '--execute', '--', '-skipToIIS' -WorkingDirectory $Here -NoNewWindow -PassThru `
        -RedirectStandardOutput (Join-Path $logs 'vodka.log') -RedirectStandardError (Join-Path $logs 'vodka-err.log')
    [void]$p.Handle   # so that the exit code can be read later
    Report 'open' $m.name
    Say 'The game opens. The map needs about 4 minutes to get ready.' 'Green'
    Say 'When the game asks, press a button to start, like always.' 'Green'
    Write-Host ''
    if (-not $Play) {
    Say 'On the map:' 'Cyan'
    Say '  B            opens and closes AtlasVI'
    Say '  O            noclip on and off'
    Write-Host ''
    Say 'In AtlasVI:' 'Cyan'
    Say '  left mouse        use the tool        1 to 7  choose a tool'
    Say '  hold right mouse  look around         W A S D, Q, E  fly'
    Say '  Ctrl + S saves    Ctrl + Z undoes     Ctrl + Shift + Z redoes'
    Write-Host ''
    }
    Say 'Your real game and your saves stay as they are.' 'DarkGray'
    if ($Play) { Say 'You play with a copy of your save, so nothing of this trip goes into your story.' 'DarkGray' } else { Say 'What you build is kept when you save it.' 'DarkGray' }
    Say 'To go home, just close the game. Leave this window open.' 'DarkGray'
    $p.WaitForExit()
    Copy-Item (Join-Path $Here 'vise.log') (Join-Path $logs 'vise.log') -ErrorAction SilentlyContinue
    $code = $p.ExitCode; Return-Port; Start-Sleep -Milliseconds 500; Keep-Notes $live $logs; Clear-Live $m
    "exit code $code" | Out-File -Encoding ascii (Join-Path $logs 'end.txt')
    if (Test-Path -LiteralPath $next) { # chosen in the editor: on to another map
        $to = [IO.File]::ReadAllText($next).Trim(); Remove-Item -LiteralPath $next -ErrorAction SilentlyContinue; $q = Read-Map $to
        if ($q.why) { Stop-Here $q.why } else {
            Say "On to $($q.name)..." 'Green'; Report 'busy' "On to $($q.name)..."; Start-Sleep -Seconds 2
            End-Turn; $again = @{ Map = $to; Paths = $Paths }; if ($Status) { $again.Status = $Status }; if ($Test) { $again.Test = $true; if ($env:SCULPTOR_EDITS) { $env:SCULPTOR_EDITS += '-2' } }; & $MyInvocation.MyCommand.Path @again; exit $LASTEXITCODE
        }
    }
    if ($code -eq 0 -or $null -eq $code) { Report 'done' $m.name } else { Report 'stop' "The game stopped by itself. The notes about it are in $logs" }
    Write-Host ''
    if ($code -eq 0 -or $null -eq $code) { Say 'Bye bye! See you soon on the island.' 'Cyan' }
    else { Say 'The game stopped by itself. Its notes are saved in' 'Yellow'; Say "$logs" 'Yellow' }
    if (-not $Test -and -not $Status) { Start-Sleep -Seconds $(if ($code -eq 0 -or $null -eq $code) { 5 } else { 60 }) }
    exit 0
} catch {
    Stop-Here ('Something went wrong: ' + $_.Exception.Message)
}
