param()
$here = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$tools = Join-Path $here 'tools'
Add-Type -TypeDefinition (Get-Content (Join-Path $tools 'sw_late.cs') -Raw)
$app = [SwLate]::CreateApp()
Write-Output ("rev=" + [SwLate]::CallString($app, "RevisionNumber"))
$asmPath = Join-Path $here 'solidworks\zhixi_enclosure.SLDASM'
$e = [SwLate+RefInt]::new(0)
$w = [SwLate+RefInt]::new(0)
$doc = [SwLate]::CallDisp($app, "OpenDoc6", $asmPath, 2, 1, "", $e, $w)
Write-Output ("asm doc=" + $doc + " errs=" + $e.Value + " warns=" + $w.Value)
if ($doc -ne [IntPtr]::Zero) {
  Write-Output ("  title=" + [SwLate]::CallString($doc, "GetTitle") + " type=" + [SwLate]::CallInt($doc, "GetType"))
  Write-Output ("  components=" + [SwLate]::CallInt($doc, "GetComponentCount", $true))
}
Get-ChildItem (Join-Path $here 'solidworks') | Select-Object Name, Length, LastWriteTime | Format-Table -AutoSize | Out-String -Width 120
Get-ChildItem (Join-Path $here 'build') | Select-Object Name, Length, LastWriteTime | Format-Table -AutoSize | Out-String -Width 120
