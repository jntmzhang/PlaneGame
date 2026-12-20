Push-Location (Join-Path $PSScriptRoot '..')
try {
    Add-Type -AssemblyName System.Drawing
    Add-Type -Path "$PSScriptRoot/Atlas24.cs" -ReferencedAssemblies System.Drawing
    [Atlas24]::Build()
} finally { Pop-Location }
