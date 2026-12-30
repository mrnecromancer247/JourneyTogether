# Starts test copies side by side in small windows: .\run.ps1 [-Copies 2] [-Friends 1-2_2-1]  (who invites whom on @invite)
param([int]$Copies = 2, [string]$Friends = "", [string]$Exe = "Journey.exe.unpacked.exe", [int]$First = 1, [string]$GameArgs = " ", [int]$W = 1280, [int]$H = 720)
$root = Split-Path (Split-Path $PSScriptRoot); $rt = Join-Path $root 'runtime'
$seed = Join-Path $rt 'save1\Annapurna Interactive\Journey\Steam\Journey.cfg'
for ($i = $First; $i -le $Copies; $i++) {
    $dir = Join-Path $rt "save$i\Annapurna Interactive\Journey\Steam"; $cfg = Join-Path $dir 'Journey.cfg'
    New-Item -ItemType Directory -Force $dir | Out-Null
    if (-not (Test-Path $cfg) -and (Test-Path $seed)) { Copy-Item $seed $cfg }
    if (Test-Path $cfg) {
        $t = [IO.File]::ReadAllText($cfg)
        $t = [regex]::Replace($t, '<Screen [^>]*/>', "<Screen Anisotrophy=`"4`" FXAA=`"true`" FullScreen=`"false`" Height=`"$H`" MultiSampleCount=`"1`" VSync=`"$(if ("$env:JT_FREE" -split "," -contains "$i") {"false"} else {"true"})`" Width=`"$W`"/>")
        [IO.File]::WriteAllText($cfg, $t)
    }
    $env:JT_INSTANCE = "$i"; $env:JT_DIR = $rt
    $env:JT_INVITE = ""; foreach ($f in $Friends -split "_") { $q = $f -split "-"; if ($q[0] -eq "$i") { $env:JT_INVITE = $q[1] } }
    $p = Start-Process (Join-Path $root "test\$Exe") -WorkingDirectory (Join-Path $root 'test') -ArgumentList $GameArgs -PassThru
    [IO.File]::WriteAllText("$rt\pid$i", "$($p.Id)"); "copy $i pid $($p.Id)"
}
$env:JT_INSTANCE = $null; $env:JT_INVITE = $null; $env:JT_DIR = $null
