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
        if (-not $taskVs) { throw 'Visual Studio C++ build tools were not found.' }
        $taskCmakePath = Join-Path $taskVs 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    }
    & $taskCmakePath -S $taskRoot -B $taskBuild -A x64 -T v143 -DBUILD_TESTING=ON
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
Copy-Item -LiteralPath (Join-Path $taskRoot 'README.md') -Destination (Join-Path $taskOutput 'README.md') -Force

$taskGlfw = Get-Content -LiteralPath (Join-Path $taskRoot 'third_party\glfw-3.4\LICENSE.md') -Raw
$taskGlew = Get-Content -LiteralPath (Join-Path $taskRoot 'SimpleGame\Dependencies\glew.h') -Raw
$taskGlewNotices = ([regex]::Matches($taskGlew, '(?s)/\*.*?\*/') | Select-Object -First 3 | ForEach-Object { $_.Value }) -join "`r`n`r`n"
Set-Content -LiteralPath (Join-Path $taskOutput 'THIRD_PARTY_NOTICES.txt') -Encoding utf8 -Value ("GLFW 3.4`r`n`r`n" + $taskGlfw + "`r`n`r`nGLEW`r`n`r`n" + $taskGlewNotices)

# Explicit allowlist: never ship saves, caches, historical screenshots or logs.
$taskNames = @('SimpleGame.exe', 'README.md', 'THIRD_PARTY_NOTICES.txt')
$taskFiles = @($taskNames | ForEach-Object { Join-Path $taskOutput $_ })
$taskHashes = foreach ($taskFile in $taskFiles) {
    (Get-FileHash -LiteralPath $taskFile -Algorithm SHA256).Hash.ToLowerInvariant() + '  ' + [IO.Path]::GetFileName($taskFile)
}
$taskHashPath = Join-Path $taskOutput 'SHA256SUMS.txt'
Set-Content -LiteralPath $taskHashPath -Value $taskHashes -Encoding utf8
$taskFiles += $taskHashPath
$taskZip = Join-Path $taskRoot 'dist\OneMonthNeighbors-Submission.zip'
Compress-Archive -LiteralPath $taskFiles -DestinationPath $taskZip -Force
Write-Output "Submission folder: $taskOutput"
Write-Output "Submission archive: $taskZip"

# Reproducible source package; personal settings and obsolete example code are excluded.
$taskRootNames = @('README.md','CMakeLists.txt','SimpleGame.sln','.clang-format','.gitignore',
    'CODE_STYLE.md','MCP_SETUP.txt','SCENE_ARCHITECTURE.md','WORLD_MONITORING.md',
    'LIFE_EXTENSION_GUIDE.txt','ART_DIRECTION.md','WORLD_CAMERA_GUIDE.md',
    'CHARACTER_SCULPT_GUIDE.md','CHARACTER_ANIMATION_GUIDE.md','RENDERING_PERFORMANCE_REPORT.md')
$taskSourceFiles = @($taskRootNames | ForEach-Object { Get-Item -LiteralPath (Join-Path $taskRoot $_) })
$taskExtensions = @('.cpp','.h','.inl','.rc','.vcxproj','.filters','.lib','.html','.css','.js','.meshpack')
$taskSourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $taskRoot 'SimpleGame') -Recurse -File |
    Where-Object { $_.Extension -in $taskExtensions -and
        $_.FullName -notmatch '\\(\.git|x64\\Debug|x64\\Release|Debug|Release|Shaders|mesh_cache|performance_logs|world_monitor_logs)\\' })
foreach ($taskSourceFolder in @('third_party\glfw-3.4','tests','tools')) {
    $taskSourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $taskRoot $taskSourceFolder) -Recurse -File |
        Where-Object { $_.FullName -notmatch '\\(__pycache__|\.git)\\' -and $_.Extension -notin @('.pyc','.pyo','.blend1') })
}
$taskSourceFiles += @(Get-ChildItem -LiteralPath (Join-Path $taskRoot 'Art\StylizedVillage') -File |
    Where-Object { $_.Extension -in @('.blend','.json','.png') })
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$taskSourceZipPath = Join-Path $taskRoot 'dist\OneMonthNeighbors-Source.zip'
$taskSourceStream = [IO.File]::Open($taskSourceZipPath, [IO.FileMode]::Create, [IO.FileAccess]::ReadWrite)
$taskSourceZip = [IO.Compression.ZipArchive]::new($taskSourceStream, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($taskSourceFile in $taskSourceFiles) {
        $taskRelative = $taskSourceFile.FullName.Substring($taskRoot.Length + 1).Replace('\','/')
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($taskSourceZip,$taskSourceFile.FullName,$taskRelative,[IO.Compression.CompressionLevel]::Optimal) | Out-Null
    }
} finally {
    $taskSourceZip.Dispose()
    $taskSourceStream.Dispose()
}
Write-Output "Source archive: $taskSourceZipPath"
