param([string]$Executable = "$PSScriptRoot\bin\CryptionRCC.exe")
$ErrorActionPreference = 'Stop'
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class CryptResources {
 [DllImport("kernel32.dll",CharSet=CharSet.Unicode)] public static extern IntPtr LoadLibraryEx(string p,IntPtr h,uint f);
 [DllImport("kernel32.dll")] public static extern bool FreeLibrary(IntPtr h);
 [DllImport("kernel32.dll",EntryPoint="FindResourceW")] public static extern IntPtr FindResource(IntPtr h,IntPtr n,IntPtr t);
 [DllImport("kernel32.dll")] public static extern IntPtr LoadResource(IntPtr h,IntPtr r);
 [DllImport("kernel32.dll")] public static extern IntPtr LockResource(IntPtr r);
 [DllImport("kernel32.dll")] public static extern uint SizeofResource(IntPtr h,IntPtr r);
}
'@
$module = [CryptResources]::LoadLibraryEx($Executable,[IntPtr]::Zero,2)
if ($module -eq [IntPtr]::Zero) { throw 'Cannot load resource' }
try {
    foreach ($dialogId in @(101,102,103)) {
        $resource = [CryptResources]::FindResource($module,[IntPtr]$dialogId,[IntPtr]5)
        if ($resource -eq [IntPtr]::Zero) { throw "Missing dialog $dialogId" }
        $bytes = [byte[]]::new([CryptResources]::SizeofResource($module,$resource))
        [Runtime.InteropServices.Marshal]::Copy([CryptResources]::LockResource([CryptResources]::LoadResource($module,$resource)),$bytes,0,$bytes.Length)
        $stream = [IO.MemoryStream]::new($bytes)
        $reader = [IO.BinaryReader]::new($stream)
        function Read-String {
            $first = $reader.ReadUInt16()
            if ($first -eq 65535) { return '#' + $reader.ReadUInt16() }
            $value = ''
            while ($first -ne 0) { $value += [char]$first; $first = $reader.ReadUInt16() }
            return $value
        }
        if ($reader.ReadUInt16() -ne 1 -or $reader.ReadUInt16() -ne 65535) { throw 'Expected DIALOGEX' }
        $null = $reader.ReadUInt32(); $null = $reader.ReadUInt32(); $style = $reader.ReadUInt32(); $count = $reader.ReadUInt16()
        $null = $reader.ReadInt16(); $null = $reader.ReadInt16(); $dialogWidth = $reader.ReadInt16(); $dialogHeight = $reader.ReadInt16()
        $null = Read-String; $null = Read-String; $title = Read-String
        if ($style -band 64) { $null = $reader.ReadUInt16(); $null = $reader.ReadUInt16(); $null = $reader.ReadByte(); $null = $reader.ReadByte(); $null = Read-String }
        $items = @{}
        for ($i = 0; $i -lt $count; $i++) {
            $stream.Position = ($stream.Position + 3) -band -4
            $null = $reader.ReadUInt32(); $null = $reader.ReadUInt32(); $itemStyle = $reader.ReadUInt32()
            $x=$reader.ReadInt16(); $y=$reader.ReadInt16(); $width=$reader.ReadInt16(); $height=$reader.ReadInt16(); $id=$reader.ReadUInt32()
            $class=Read-String; $caption=Read-String; $extra=$reader.ReadUInt16()
            if ($extra) { $null=$reader.ReadBytes($extra) }
            $items[$id]=[pscustomobject]@{style=$itemStyle;caption=$caption;class=$class}
            if ($x -lt 0 -or $y -lt 0 -or $x+$width -gt $dialogWidth -or ($class -ne '#133' -and $y+$height -gt $dialogHeight)) { throw "Out-of-bounds control $id" }
        }
        $edits = if ($dialogId -eq 103) { @(1018) } else { @(1002,1003) }
        foreach ($id in $edits) { if (!$items.ContainsKey([uint32]$id) -or ($items[[uint32]$id].style -band 2048)) { throw "Path $id missing/read-only" } }
        if ($dialogId -eq 103 -and ($items[[uint32]1019].caption -ne 'Browse...' -or !$items.ContainsKey([uint32]1) -or !$items.ContainsKey([uint32]2))) { throw 'Folder path dialog buttons missing' }
        Write-Output "PASS $title`: editable path fields and controls within $dialogWidth x $dialogHeight"
        $reader.Dispose(); $stream.Dispose()
    }
} finally { [CryptResources]::FreeLibrary($module) | Out-Null }
