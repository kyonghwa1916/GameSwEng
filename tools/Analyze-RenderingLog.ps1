[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$FramesPath,

    [string]$OutputPath,

    [ValidateRange(0, 3600)]
    [double]$WarmupSeconds = 2,

    [ValidateRange(-1, 4)]
    [int]$District = -1
)

# Analyze existing logs only. This script does not launch or build the game.
$ErrorActionPreference = 'Stop'
$culture = [Globalization.CultureInfo]::InvariantCulture
$source = (Resolve-Path -LiteralPath $FramesPath).Path

if (-not $OutputPath)
{
    $OutputPath = [IO.Path]::ChangeExtension($source, '.analysis.md')
}

if ([IO.Path]::GetFullPath($OutputPath) -eq $source)
{
    throw 'The output path must differ from the source CSV.'
}

function Number([string]$Value)
{
    return [double]::Parse($Value, [Globalization.CultureInfo]::InvariantCulture)
}

function Format-Number([double]$Value)
{
    return $Value.ToString('F3', [Globalization.CultureInfo]::InvariantCulture)
}

$intervals = [Collections.Generic.List[double]]::new()
$draws = [Collections.Generic.List[double]]::new()
$sums = @{}
$fields = @(
    'world_cpu_ms', 'post_cpu_ms', 'overlay_cpu_ms', 'swap_cpu_ms',
    'world_batches', 'overlay_batches', 'post_draws', 'rectangles',
    'mesh_instances', 'upload_bytes', 'flush_end', 'flush_text',
    'flush_capacity', 'glyph_list_calls'
)
foreach ($field in $fields)
{
    $sums[$field] = 0.0
}

$stateCounts = @{}
$firstTime = $null
$firstRow = $null
$lastRow = $null
$skipped = 0
$frameMismatch = 0
$uploadMismatch = 0
$intervalTotal = 0.0
$drawTotal = 0.0
$capacityFrames = 0
$growthFrames = 0
$previousBuilds = $null

Import-Csv -LiteralPath $source -Encoding UTF8 | ForEach-Object {
    $row = $_
    if ([string]::IsNullOrWhiteSpace($row.height))
    {
        $skipped++
    }
    else
    {
        $elapsed = Number $row.elapsed_s
        if ($null -eq $firstTime) { $firstTime = $elapsed }
        $builds = Number $row.cache_builds_total
        $grew = $null -ne $previousBuilds -and $builds -gt $previousBuilds
        $previousBuilds = $builds

        if ($elapsed - $firstTime -ge $WarmupSeconds -and
            ($District -lt 0 -or [int]$row.district -eq $District))
        {
            if ($null -eq $firstRow) { $firstRow = $row }
            $lastRow = $row
            $interval = Number $row.frame_interval_ms
            $drawCount = Number $row.draw_calls
            $intervals.Add($interval)
            $draws.Add($drawCount)
            $intervalTotal += $interval
            $drawTotal += $drawCount
            foreach ($field in $fields)
            {
                $sums[$field] += Number $row.$field
            }

            if ($drawCount -ne ((Number $row.world_batches) +
                                 (Number $row.overlay_batches) + (Number $row.post_draws)))
            {
                $frameMismatch++
            }
            if ((Number $row.upload_bytes) -ne (28 * (Number $row.rectangles)))
            {
                $uploadMismatch++
            }
            if ((Number $row.flush_capacity) -gt 0) { $capacityFrames++ }
            if ($grew) { $growthFrames++ }

            $state = 'map={0}, tutorial={1}, rain={2}, post={3}, memory={4}, size={5}x{6}' -f
                $row.district, $row.tutorial, $row.rain, $row.post_fx, $row.memory,
                $row.width, $row.height
            if (-not $stateCounts.ContainsKey($state)) { $stateCounts[$state] = 0 }
            $stateCounts[$state]++
        }
    }
}

$count = $intervals.Count
if ($count -eq 0 -or $intervalTotal -le 0)
{
    throw 'No measurable frames. Check the CSV, warmup duration, and district filter.'
}

$intervals.Sort()
$draws.Sort()
$p50 = $intervals[[int][Math]::Ceiling($count * 0.50) - 1]
$p95 = $intervals[[int][Math]::Ceiling($count * 0.95) - 1]
$p99 = $intervals[[int][Math]::Ceiling($count * 0.99) - 1]
$report = [Collections.Generic.List[string]]::new()
$report.Add('# 렌더링 로그 분석')
$report.Add('')
$report.Add("- 입력: $source")
$report.Add("- 생성: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
$report.Add("- 워밍업 제외: $WarmupSeconds 초 / 지역 필터: $District (-1=전체)")
$report.Add("- 분석 프레임: $count / 불완전 행 제외: $skipped")
$report.Add('')
$report.Add('## 프레임 및 드로우콜')
$report.Add('')
$report.Add('| 항목 | 값 |')
$report.Add('|---|---:|')
$report.Add("| 평균 FPS (프레임 수 / 프레임 간격 합계) | $(Format-Number ($count * 1000 / $intervalTotal)) |")
$report.Add("| 프레임 간격 p50 / p95 / p99 (ms) | $(Format-Number $p50) / $(Format-Number $p95) / $(Format-Number $p99) |")
$report.Add("| 드로우콜 평균 / 최소 / 최대 | $(Format-Number ($drawTotal / $count)) / $($draws[0]) / $($draws[$count - 1]) |")
foreach ($field in $fields)
{
    $report.Add("| $field (프레임 평균) | $(Format-Number ($sums[$field] / $count)) |")
}
$oldEquivalent = ($sums['rectangles'] + $sums['post_draws']) / $count
$report.Add('')
$report.Add("동일 사각형을 개별 호출로 그렸을 때의 환산 호출 수: $(Format-Number $oldEquivalent)/프레임.")
$report.Add('이 값은 기존 버전 실측이 아니라 현재 제출된 사각형 수를 기준으로 계산한 비교값이다.')
$report.Add('')
$report.Add('## 로그 일관성 및 캐시')
$report.Add('')
$report.Add("- 호출 합계 불일치 프레임: $frameMismatch")
$report.Add("- 전송량 불일치 프레임(사각형 수 × 28바이트): $uploadMismatch")
$report.Add("- 배치 용량에 도달한 프레임: $capacityFrames")
$report.Add("- 분석 구간에서 캐시 생성 누적값이 증가한 프레임: $growthFrames")
$report.Add("- 세션 누적 로드 / 생성 / 오류: $($lastRow.cache_loads_total) / $($lastRow.cache_builds_total) / $($lastRow.cache_failures_total)")
$report.Add("- 마지막 CPU 메시 페이로드 바이트: $($lastRow.cache_resident_bytes)")
$report.Add('')
$report.Add('## 렌더링 상태 분포')
$report.Add('')
foreach ($state in ($stateCounts.Keys | Sort-Object))
{
    $report.Add("- $state : $($stateCounts[$state]) 프레임")
}
$report.Add('')
$report.Add('상태가 다른 프레임을 섞은 평균은 직접적인 전후 비교에 쓰지 않는다. 같은 저장·위치·해상도·옵션으로 재측정한다.')
$report.Add('시간은 CPU 벽시계 기반이다. GPU 시간, VRAM, 1% low FPS는 측정하지 않는다. p99 프레임 간격은 1% low FPS와 다른 통계다.')
$report.Add('swap_cpu_ms에는 표시 동기화 대기가 포함될 수 있으며, 인스턴스 업로드 대기는 해당 렌더 단계 시간에 포함될 수 있다.')
$report.Add('로그 기록 비용은 다음 프레임 간격에 포함된다. 첫 실행 캐시 생성과 두 번째 실행 캐시 로드를 분리해서 비교한다.')

[IO.File]::WriteAllLines([IO.Path]::GetFullPath($OutputPath), $report, [Text.UTF8Encoding]::new($true))
Write-Output "분석 보고서: $([IO.Path]::GetFullPath($OutputPath))"
