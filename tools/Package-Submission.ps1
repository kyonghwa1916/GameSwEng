[CmdletBinding()]
param([switch]$SkipBuild)

$ErrorActionPreference = 'Stop'
$taskRoot = Split-Path $PSScriptRoot -Parent
$taskBuild = Join-Path $taskRoot 'build'
$taskOutput = Join-Path $taskRoot 'dist\OneMonthNeighbors-Submission'

if (-not $SkipBuild) {
    $taskCmake = Get-Command cmake -ErrorAction SilentlyContinue
    if ($taskCmake) {
        $taskCmakePath = $taskCmake.Source
    } else {
        $taskVswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        $taskVs = & $taskVswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        $taskCmakePath = Join-Path $taskVs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    }
    & $taskCmakePath -S $taskRoot -B $taskBuild -A x64 -T v143
    if ($LASTEXITCODE) { throw 'CMake configuration failed.' }
    & $taskCmakePath --build $taskBuild --config Release --parallel 4
    if ($LASTEXITCODE) { throw 'Release build failed.' }
    & (Join-Path (Split-Path $taskCmakePath) 'ctest.exe') --test-dir $taskBuild -C Release --output-on-failure
    if ($LASTEXITCODE) { throw 'Game logic tests failed.' }
}

$taskExe = Join-Path $taskBuild 'Release\SimpleGame.exe'
if (-not (Test-Path -LiteralPath $taskExe)) { throw 'Release executable is missing.' }
New-Item -ItemType Directory -Path $taskOutput -Force | Out-Null
Copy-Item -LiteralPath $taskExe -Destination (Join-Path $taskOutput 'SimpleGame.exe') -Force
Copy-Item -LiteralPath (Join-Path $taskRoot 'SUBMISSION_README.txt') -Destination (Join-Path $taskOutput 'README.txt') -Force
Copy-Item -LiteralPath (Join-Path $taskRoot 'DEMO_GUIDE.txt') -Destination (Join-Path $taskOutput '시연가이드.txt') -Force
Copy-Item -LiteralPath (Join-Path $taskRoot 'QUALITY_REPORT.txt') -Destination (Join-Path $taskOutput '검증결과.txt') -Force

$taskGlfw = Get-Content -LiteralPath (Join-Path $taskRoot 'third_party\glfw-3.4\LICENSE.md') -Raw
$taskGlew = Get-Content -LiteralPath (Join-Path $taskRoot 'SimpleGame\Dependencies\glew.h') -Raw
$taskGlewNotices = ([regex]::Matches($taskGlew, '(?s)/\*.*?\*/') | Select-Object -First 3 | ForEach-Object { $_.Value }) -join "`r`n`r`n"
Set-Content -LiteralPath (Join-Path $taskOutput 'THIRD_PARTY_NOTICES.txt') -Encoding utf8 -Value ("GLFW 3.4`r`n`r`n" + $taskGlfw + "`r`n`r`nGLEW`r`n`r`n" + $taskGlewNotices)

# Archive only this explicit allowlist. Never include play saves, test progress or logs.
$taskNames = @('SimpleGame.exe', 'README.txt', '시연가이드.txt', '검증결과.txt', 'THIRD_PARTY_NOTICES.txt')
$taskFiles = @($taskNames | ForEach-Object { Join-Path $taskOutput $_ })
$taskScreens = Join-Path $taskOutput 'Screenshots'
$taskHashFiles = @($taskFiles)
if (Test-Path -LiteralPath $taskScreens) {
    $taskFiles += $taskScreens
    $taskHashFiles += @(Get-ChildItem -LiteralPath $taskScreens -File | Select-Object -ExpandProperty FullName)
}
$taskHashes = foreach ($taskFile in $taskHashFiles) {
    $taskRelative = $taskFile.Substring($taskOutput.Length + 1)
    (Get-FileHash -LiteralPath $taskFile -Algorithm SHA256).Hash.ToLowerInvariant() + '  ' + $taskRelative
}
$taskHashPath = Join-Path $taskOutput 'SHA256SUMS.txt'
Set-Content -LiteralPath $taskHashPath -Value $taskHashes -Encoding utf8
$taskFiles += $taskHashPath
$taskZip = Join-Path $taskRoot 'dist\OneMonthNeighbors-Submission.zip'
Compress-Archive -LiteralPath $taskFiles -DestinationPath $taskZip -Force
Write-Output "Submission folder: $taskOutput"
Write-Output "Submission archive: $taskZip"

# A separate source archive includes build inputs, never personal app configuration.
$taskSourceFiles = @(
    'CMakeLists.txt', 'SimpleGame.sln', '.clang-format', 'CODE_STYLE.md',
    'SUBMISSION_README.txt', 'DEMO_GUIDE.txt', 'QUALITY_REPORT.txt', 'MCP_SETUP.txt',
    'SCENE_ARCHITECTURE.md', 'WORLD_MONITORING.md', 'GLFW_MIGRATION.txt',
    'LIFE_EXTENSION_GUIDE.txt', '게임_기획_요약.txt', '프로토타입_안내.txt', 'ART_DIRECTION.md', 'WORLD_CAMERA_GUIDE.md', 'CHARACTER_SCULPT_GUIDE.md', 'CHARACTER_ANIMATION_GUIDE.md'
) | ForEach-Object { Get-Item -LiteralPath (Join-Path $taskRoot $_) }
$taskAllowedExtensions = @('.cpp', '.h', '.inl', '.rc', '.vcxproj', '.filters', '.lib', '.vs', '.fs', '.html', '.css', '.js', '.meshpack')
$taskSourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $taskRoot 'SimpleGame') -Recurse -File |
    Where-Object { $_.Extension -in $taskAllowedExtensions -and $_.FullName -notmatch '\\SimpleGame\\(x64|Debug|Release)\\' -and $_.FullName -notmatch '\\(mesh_cache|performance_logs|world_monitor_logs)\\' })
foreach ($taskSourceFolder in @('third_party\glfw-3.4', 'tests', 'tools')) {
    $taskSourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $taskRoot $taskSourceFolder) -Recurse -File |
        Where-Object { $_.Extension -notin @('.pyc', '.pyo', '.blend1') })
}
Add-Type -AssemblyName System.IO.Compression
$taskSourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $taskRoot 'Art\StylizedVillage') -File |
    Where-Object { $_.Extension -in @('.blend', '.json', '.png') })
Add-Type -AssemblyName System.IO.Compression.FileSystem
$taskSourceZipPath = Join-Path $taskRoot 'dist\OneMonthNeighbors-Source.zip'
$taskSourceStream = [IO.File]::Open($taskSourceZipPath, [IO.FileMode]::Create, [IO.FileAccess]::ReadWrite)
$taskSourceZip = [IO.Compression.ZipArchive]::new($taskSourceStream, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($taskSourceFile in $taskSourceFiles) {
        $taskSourceRelative = $taskSourceFile.FullName.Substring($taskRoot.Length + 1).Replace('\', '/')
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($taskSourceZip, $taskSourceFile.FullName, $taskSourceRelative, [IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally {
    $taskSourceZip.Dispose()
    $taskSourceStream.Dispose()
}
Write-Output "Source archive: $taskSourceZipPath"
