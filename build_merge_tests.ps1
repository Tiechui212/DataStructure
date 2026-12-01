param([string]$Compiler = 'D:\Program Files\mingw64\bin\g++.exe')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (-not (Test-Path -LiteralPath $Compiler)) { $Compiler = (Get-Command g++ -ErrorAction Stop).Source }
    New-Item -ItemType Directory -Path 'build','tests' -Force | Out-Null
    $mergeCommon = if (Test-Path 'paper.h') { '.' } else { '../../任务1/DataStructure-module-a-data-loader' }
    $mergeData = if (Test-Path 'papers.txt') { 'papers.txt' } else { '../../papers.txt' }
    # Use A's implementation once available; otherwise use the isolated test substitute.
    $mergeSort = if (Test-Path 'sort.cpp') { 'sort.cpp' } else { 'tests/support/sort_contract.cpp' }
    $mergeArgs = @('-std=c++17','-Wall','-Wextra','-pedantic',
        '-finput-charset=UTF-8','-fexec-charset=UTF-8','-static-libgcc','-static-libstdc++',
        '-Wl,--stack,16777216',"-I$mergeCommon",'-I.','merge.cpp',$mergeSort,
        "$mergeCommon/paper.cpp","$mergeCommon/loader.cpp",'tests/merge_test.cpp',
        '-o','build/merge_test.exe')
    & $Compiler @mergeArgs
    if ($LASTEXITCODE -ne 0) { throw 'Merge test compilation failed.' }
    $mergeOutput = & './build/merge_test.exe' $mergeData
    $mergeTestExit = $LASTEXITCODE
    $mergeOutput | Write-Output
    $mergeOutput | Set-Content -LiteralPath 'tests/merge_test_results.txt' -Encoding UTF8
    if ($mergeTestExit -ne 0) { throw 'Merge tests failed.' }
} finally { Pop-Location }
