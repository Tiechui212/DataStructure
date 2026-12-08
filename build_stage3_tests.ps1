param([string]$Compiler = 'g++')

$ErrorActionPreference = 'Stop'
$binary = Join-Path ([System.IO.Path]::GetTempPath()) ('stage3_test_' + [guid]::NewGuid() + '.exe')
$sortObject = [System.IO.Path]::ChangeExtension($binary, '.o')

Push-Location $PSScriptRoot
try {
    $sources = @('tests/stage3_test.cpp', 'sort_benchmark.cpp', 'merge.cpp', 'paper.cpp',
        'loader.cpp', 'search_service.cpp', 'bst.cpp', 'hash.cpp')
    $compilerArgs = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-pedantic',
        '-finput-charset=UTF-8', '-fexec-charset=UTF-8', '-I.')
    if (Test-Path -LiteralPath 'sort.cpp' -PathType Leaf) {
        & $Compiler @compilerArgs '-finstrument-functions' '-c' 'sort.cpp' '-o' $sortObject
        if ($LASTEXITCODE -ne 0) { throw 'Team sorter compilation failed.' }
        $sources += $sortObject
        $compilerArgs += '-DSTAGE3_COUNT_TEAM_SORT'
        $sortSource = 'A (sort.cpp)'
    } else {
        $sources += @('tests/support/sort_contract.cpp', 'tests/support/stage3_sort_reference.cpp')
        $sortSource = 'C reference (A sort.cpp unavailable)'
    }

    $linkArgs = $compilerArgs + @('-static-libgcc', '-static-libstdc++', '-Wl,--stack,16777216') +
        $sources + @('-o', $binary)
    & $Compiler @linkArgs
    if ($LASTEXITCODE -ne 0) { throw 'Stage-three test compilation failed.' }

    $report = @("Sorter under test: $sortSource")
    $report += & $binary 'papers.txt'
    $testExit = $LASTEXITCODE
    $report | Set-Content -LiteralPath 'tests/stage3_test_results.txt' -Encoding UTF8
    $report | Write-Output
    if ($testExit -ne 0) { throw 'Stage-three tests failed.' }
} finally {
    Pop-Location
    foreach ($temporaryFile in @($binary, $sortObject)) {
        if (Test-Path -LiteralPath $temporaryFile -PathType Leaf) {
            Remove-Item -LiteralPath $temporaryFile
        }
    }
}
