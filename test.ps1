function Measure-FreesideBuild {
    param(
        [int]$Jobs = 0
    )

    $buildArgs = @(
        "--build", "build",
        "--config", "Development",
        "--target", "RHI_D3D12",
        "--clean-first",
        "--parallel"
    )

    if ($Jobs -gt 0) {
        $buildArgs += "$Jobs"
    }

    $time = Measure-Command {
        cmake @buildArgs | Out-Host

        if ($LASTEXITCODE -ne 0) {
            throw "Build failed."
        }
    }

    [PSCustomObject]@{
        Jobs = if ($Jobs -eq 0) { "Default" } else { $Jobs }
        Seconds = [math]::Round($time.TotalSeconds, 4)
    }
}

$results = foreach ($jobs in @(1, 4, 0, 0, 1, 4, 4, 0, 1)) {
    Measure-FreesideBuild -Jobs $jobs
}

$results | Format-Table