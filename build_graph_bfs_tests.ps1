param([string]$Compiler = '')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Path 'build','tests' -Force | Out-Null
    if ($Compiler) {
        $arguments = @('-std=c++11','-Wall','-Wextra','-pedantic',
            '-finput-charset=UTF-8','-fexec-charset=UTF-8','-static-libgcc','-static-libstdc++',
            '-Wl,--stack,16777216','-Itests/support','-I.','graph_bfs.cpp','paper.cpp',
            'tests/support/graph_contract.cpp','tests/b_graph_bfs_test.cpp',
            '-o','build/b_graph_bfs_test.exe')
        & $Compiler @arguments
        if ($LASTEXITCODE -ne 0) { throw 'Graph BFS test compilation failed.' }
    } else {
        $vswhere = 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
        if (-not (Test-Path -LiteralPath $vswhere)) { throw 'No compiler was specified and Visual Studio was not found.' }
        $installation = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (-not $installation) { throw 'Visual Studio C++ tools were not found.' }
        $vcvars = Join-Path $installation 'VC\Auxiliary\Build\vcvars64.bat'
        $command = 'call "' + $vcvars + '" >nul && cl /nologo /std:c++14 /EHsc /W4 /utf-8 /Itests\support /I. graph_bfs.cpp paper.cpp tests\support\graph_contract.cpp tests\b_graph_bfs_test.cpp /Fe:build\b_graph_bfs_test.exe /link /STACK:16777216'
        & cmd.exe /d /c $command
        if ($LASTEXITCODE -ne 0) { throw 'Graph BFS test compilation failed.' }
    }
    $output = & './build/b_graph_bfs_test.exe'
    $testExit = $LASTEXITCODE
    $output | Write-Output
    $output | Set-Content -LiteralPath 'tests/graph_bfs_test_results.txt' -Encoding UTF8
    if ($testExit -ne 0) { throw 'Graph BFS tests failed.' }
} finally {
    Pop-Location
}
