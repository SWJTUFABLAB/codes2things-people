$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$tools = Join-Path $here 'tools'
$outDir = Join-Path $here 'solidworks'
$tpl = 'C:\ProgramData\SOLIDWORKS\SOLIDWORKS 2023\templates\gb_assembly.asmdot'
if (-not (Test-Path $tpl)) { Write-Output ("template missing: " + $tpl); exit 1 }
Add-Type -TypeDefinition (Get-Content (Join-Path $tools 'sw_late.cs') -Raw)

$app = [SwLate]::CreateApp()
Write-Output ("rev=" + [SwLate]::CallString($app, "RevisionNumber"))
$asm = [SwLate]::CallDisp($app, "NewDocument", $tpl, 0, 0.0, 0.0)
Write-Output ("asm=" + $asm)
if ($asm -eq [IntPtr]::Zero) { exit 1 }
Write-Output ("asm title=" + [SwLate]::CallString($asm, "GetTitle") + " type=" + [SwLate]::CallInt($asm, "GetType"))

foreach ($n in @('body', 'rear_cover', 'screen_retainer', 'speaker_retainer')) {
  $p = Join-Path $outDir ($n + ".SLDPRT")
  $comp = [IntPtr]::Zero
  try {
    $comp = [SwLate]::CallDisp($asm, "AddComponent5", $p, 0, "", $false, "", 0.0, 0.0, 0.0)
  } catch {
    Write-Output ("  AddComponent5 error: " + $_.Exception.Message)
  }
  Write-Output ("  add " + $n + " -> comp=" + $comp)
  if ($comp -ne [IntPtr]::Zero) {
    Write-Output ("    path=" + [SwLate]::CallString($comp, "GetPathName"))
  }
}
$cnt = [SwLate]::CallInt($asm, "GetComponentCount", $true)
Write-Output ("components=" + $cnt)

$outAsm = Join-Path $outDir 'zhixi_enclosure.SLDASM'
if (Test-Path $outAsm) { Remove-Item $outAsm -Force }
$rc = [SwLate]::CallInt($asm, "SaveAs3", $outAsm, 0, 1)
Write-Output ("save asm rc=" + $rc)
if (Test-Path $outAsm) { Write-Output ("file ok: " + (Get-Item $outAsm).Length) } else { Write-Output "file MISSING" }
