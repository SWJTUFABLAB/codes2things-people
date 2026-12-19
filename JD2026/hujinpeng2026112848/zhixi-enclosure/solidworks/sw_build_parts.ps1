$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$tools = Join-Path $here 'tools'
$outDir = Join-Path $here 'solidworks'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
Add-Type -TypeDefinition (Get-Content (Join-Path $tools 'sw_late.cs') -Raw)

$app = [SwLate]::CreateApp()
Write-Output ("rev=" + [SwLate]::CallString($app, "RevisionNumber"))

$parts = @('body', 'rear_cover', 'screen_retainer', 'speaker_retainer')
foreach ($n in $parts) {
  $src = Join-Path $here ("build\" + $n + ".step")
  $out = Join-Path $outDir ($n + ".SLDPRT")
  if (Test-Path $out) { Remove-Item $out -Force }
  Write-Output ("=== " + $n)
  try {
    $imp = [SwLate]::CallDisp($app, "GetImportFileData", $src)
    $e = [SwLate+RefInt]::new(0)
    $doc = [SwLate]::CallDisp($app, "LoadFile4", $src, "", $imp, $e)
    Write-Output ("  doc=" + $doc + " errs=" + $e.Value)
    if ($doc -ne [IntPtr]::Zero) {
      Write-Output ("  title=" + [SwLate]::CallString($doc, "GetTitle") + " type=" + [SwLate]::CallInt($doc, "GetType"))
      $rc = [SwLate]::CallInt($doc, "SaveAs3", $out, 0, 1)
      Write-Output ("  save rc=" + $rc)
      if (Test-Path $out) { Write-Output ("  file ok: " + (Get-Item $out).Length + " bytes") } else { Write-Output "  file MISSING" }
    }
  } catch {
    Write-Output ("  ERROR: " + $_.Exception.Message)
  }
}
Write-Output ("toggle691=" + [SwLate]::CallBool($app, "GetUserPreferenceToggle", 691))
[SwLate]::CallVoid($app, "SetUserPreferenceToggle", 691, $true)
Write-Output ("toggle691 restored=" + [SwLate]::CallBool($app, "GetUserPreferenceToggle", 691))
