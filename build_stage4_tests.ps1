param(
    [string]$Compiler = 'D:\Program Files\mingw64\bin\g++.exe',
    [string]$Python = 'python'
)
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
$log = New-Object 'System.Collections.Generic.List[string]'

function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    $savedPreference = $ErrorActionPreference
    try {
        # 故障注入测试会有预期的 stderr 诊断；最终以进程退出码判定。
        $ErrorActionPreference = 'Continue'
        $output = @(& $Program @Arguments 2>&1)
        $exitCode = $LASTEXITCODE
    } finally {
        $ErrorActionPreference = $savedPreference
    }
    foreach ($line in $output) {
        $message = $line.ToString()
        Write-Output $message
        $log.Add($message)
    }
    if ($exitCode -ne 0) { throw "Command failed ($exitCode): $Program" }
}

try {
    if (-not (Test-Path -LiteralPath $Compiler)) {
        $Compiler = (Get-Command g++ -ErrorAction Stop).Source
    }
    $Python = (Get-Command $Python -ErrorAction Stop).Source
    New-Item -ItemType Directory -Path 'build' -Force | Out-Null
    Invoke-Checked $Compiler @('--version')
    $flags = @('-std=c++11', '-Wall', '-Wextra', '-pedantic', '-Werror',
        '-finput-charset=UTF-8', '-fexec-charset=UTF-8',
        '-static-libgcc', '-static-libstdc++', '-I.')
    $common = @('paper.cpp', 'loader.cpp', 'editor.cpp', 'storage.cpp',
        'hash.cpp', 'bst.cpp', 'search_service.cpp', 'sort.cpp', 'merge.cpp',
        'stage3_service.cpp', 'graph.cpp', 'graph_bfs.cpp', 'graph_service.cpp')
    Invoke-Checked $Compiler ($flags + @('main.cpp') + $common + @('-o', 'build/app.exe'))
    Invoke-Checked $Compiler ($flags + $common + @('tests/stage4_d_service_test.cpp',
        '-o', 'build/stage4_d_service_test.exe'))
    Invoke-Checked $Compiler ($flags + @('paper.cpp', 'graph_service.cpp',
        'tests/stage4_d_failure_test.cpp', '-o', 'build/stage4_d_failure_test.exe'))
    $log.Add('BUILD: C++11, -Wall -Wextra -pedantic -Werror; all three targets compiled.')

    Invoke-Checked './build/stage4_d_service_test.exe' @()
    Invoke-Checked './build/stage4_d_failure_test.exe' @()
    Invoke-Checked $Python @('tests/stage4_d_flow_test.py', 'build/app.exe')
    Invoke-Checked $Python @('tests/id_flow_test.py', 'build/app.exe')
    Invoke-Checked $Python @('tests/stage3_d_flow_test.py', 'build/app.exe')
    $log.Add('ALL STAGE 4 D CHECKS AND EXISTING MENU REGRESSIONS PASSED.')
    Write-Output 'ALL STAGE 4 D CHECKS AND EXISTING MENU REGRESSIONS PASSED.'
} finally {
    $log | Set-Content -LiteralPath 'tests/stage4_d_test_results.txt' -Encoding UTF8
    Pop-Location
}
