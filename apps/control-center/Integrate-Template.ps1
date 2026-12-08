[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Project,
    [switch]$Apply
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$projectPath=(Resolve-Path $Project).Path
if ([IO.Path]::GetExtension($projectPath) -ne '.vcxproj') { throw 'Specify the generated C++ WinUI .vcxproj.' }
$dir=Split-Path $projectPath -Parent
$expected=Join-Path $PSScriptRoot 'initZeroControlCenter'
if (-not $dir.StartsWith($expected+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase) -and $dir -ne $expected) { throw "Project must be under $expected." }
$files=@('MainWindow.xaml','MainWindow.xaml.h','MainWindow.xaml.cpp','InitZero.Native.props')
foreach($name in @('App.xaml','MainWindow.idl','pch.h','MainWindow.xaml','MainWindow.xaml.h','MainWindow.xaml.cpp')){
    if(-not (Test-Path -LiteralPath (Join-Path $dir $name) -PathType Leaf)){throw "Missing template file: $name"}
}
if((Get-Content -LiteralPath (Join-Path $dir 'MainWindow.idl') -Raw) -notmatch 'namespace\s+initZeroControlCenter\b'){throw 'Unexpected IDL namespace; use project name initZeroControlCenter.'}
[xml]$xml=Get-Content -LiteralPath $projectPath -Raw
$ns=New-Object System.Xml.XmlNamespaceManager($xml.NameTable)
$ns.AddNamespace('m','http://schemas.microsoft.com/developer/msbuild/2003')
$imports=@($xml.SelectNodes('//m:Import',$ns))
$target=@($imports | Where-Object {$_.Project -match 'Microsoft\.Cpp\.targets$'})
if($target.Count -ne 1){throw 'Cannot identify a unique Microsoft.Cpp.targets import.'}
if($dir -ne $expected){throw 'Use a project directly in apps/control-center/initZeroControlCenter; nested layouts require manual configuration.'}
Write-Host "Template: $projectPath"
Write-Host 'Overlay: MainWindow XAML, header, implementation and native property sheet.'
if(-not $Apply){Write-Host 'Dry run only. Repeat with -Apply to back up and integrate.';return}
$backup=Join-Path $dir ('.initzero-backup-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $backup | Out-Null
$names=@($files)+@([IO.Path]::GetFileName($projectPath))
foreach($name in $names){$p=Join-Path $dir $name;if(Test-Path -LiteralPath $p){Copy-Item -LiteralPath $p -Destination $backup}}
try {
    foreach($name in $files){Copy-Item -LiteralPath (Join-Path (Join-Path $PSScriptRoot 'overlay') $name) -Destination (Join-Path $dir $name) -Force}
    if(-not ($imports | Where-Object {$_.Project -eq 'InitZero.Native.props'})){
        $node=$xml.CreateElement('Import',$xml.DocumentElement.NamespaceURI)
        $node.SetAttribute('Project','InitZero.Native.props')
        [void]$target[0].ParentNode.InsertBefore($node,$target[0])
        $xml.Save($projectPath)
    }
} catch {
    foreach($name in $names){$old=Join-Path $backup $name;$dest=Join-Path $dir $name;if(Test-Path -LiteralPath $old){Copy-Item -LiteralPath $old -Destination $dest -Force}else{Remove-Item -LiteralPath $dest -ErrorAction SilentlyContinue}}
    throw
}
Write-Host "Integrated. Backup: $backup"
Write-Host 'Build the native libraries in the matching configuration, then build the WinUI project in Visual Studio.'
