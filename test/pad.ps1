# A virtual controller for the "pad" test. Needs DS4Windows (its ViGEm library and driver). Only the right stick and R3 are used, for about four seconds.
param([string]$Dll = (Join-Path (Split-Path (Get-Process DS4Windows).Path) 'Nefarius.ViGEm.Client.dll'))
Add-Type -Path $Dll
$c = [Nefarius.ViGEm.Client.ViGEmClient]::new(); $p = $c.CreateXbox360Controller(); $X = [Nefarius.ViGEm.Client.Targets.Xbox360.Xbox360Axis]::RightThumbX; $R3 = [Nefarius.ViGEm.Client.Targets.Xbox360.Xbox360Button]::RightThumb
$stick = { param($v) $p.SetAxisValue($X, [int16]$v); $p.SubmitReport() }; $click = { $p.SetButtonState($R3, $true); $p.SubmitReport(); Start-Sleep -Milliseconds 120; $p.SetButtonState($R3, $false); $p.SubmitReport() }
$p.Connect(); try { Start-Sleep -Milliseconds 2600; & $stick 20000; Start-Sleep -Milliseconds 700; & $stick 0; Start-Sleep -Milliseconds 200; & $click; & $stick 20000; Start-Sleep -Milliseconds 900; & $stick 0; Start-Sleep -Milliseconds 700; & $click; Start-Sleep -Milliseconds 300 } finally { $p.Disconnect(); $c.Dispose() }
