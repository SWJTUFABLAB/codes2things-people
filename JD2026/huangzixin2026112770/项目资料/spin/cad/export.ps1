# PowerShell 7. Example: ./export.ps1 -GearOD 12.0 -Fit 0.10 -Stage trial
[CmdletBinding()]
param(
  [Parameter(Mandatory)][ValidateRange(8,15)][double]$GearOD,
  [ValidateRange(-0.6,0.6)][double]$Fit=0.10,
  [ValidateRange(9,13)][double]$GearLength=11,
  [ValidateRange(5,10)][double]$GearStart=8,
  [ValidateRange(0,3)][double]$Tip=1.5,
  [ValidateRange(0.6,3.5)][double]$Thickness=1,
  [ValidateRange(46,58)][double]$DiscOD=50,
  [ValidateSet('trial','assembly')][string]$Stage='trial',
  [string]$OpenSCAD='openscad.com',
  [string]$OutputDir=(Join-Path $PSScriptRoot ('export-'+(Get-Date -Format 'yyyyMMdd-HHmmss')))
)
$ErrorActionPreference='Stop'
$exe=(Get-Command $OpenSCAD -CommandType Application -ErrorAction Stop).Source
if (Test-Path -LiteralPath $OutputDir) { throw 'Choose a fresh OutputDir. Existing files are preserved.' }
$folder=(New-Item -ItemType Directory -Path $OutputDir).FullName
$settings=[ordered]@{gear_od=$GearOD;fit=$Fit;gear_len=$GearLength;gear_z=$GearStart;tip=$Tip;sample_t=$Thickness;sample_d=$DiscOD}
$settings | ConvertTo-Json | Set-Content -Encoding utf8 -LiteralPath (Join-Path $folder 'parameters.json')
$options=@()
foreach($key in $settings.Keys) { $options+=@('-D',("$key="+$settings[$key].ToString([Globalization.CultureInfo]::InvariantCulture))) }
$models=if($Stage -eq 'trial') { 'gauge','collar' } else { 'base','bowl','rotor','collar','disc','ring' }
foreach($name in $models) {
  $file=Join-Path $folder "$name.stl"
  $select='part="'+$name+'"'
  & $exe --export-format binstl -o $file @options -D $select (Join-Path $PSScriptRoot 'Spin.scad')
  if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $file)) { throw "OpenSCAD failed on $name. Do not use this export." }
  Write-Output $file
}
Write-Output 'New geometry only. Check dimensions, fit, clearances and retention again before use.'
