function Recreate-Directory {
    param([string]$Path)

    if (Test-Path $Path) {
        Remove-Item -Path $Path -Recurse -Force | Out-Null
    }
    New-Item -Path $Path -ItemType Directory -Force | Out-Null
}

function Copy-ItemWithExclude {
    param(
        [string]$Source,
        [string]$Destination
    )

    if (Test-Path $Source -PathType Leaf) {
        $parentDir = Split-Path $Destination -Parent
        if (-not (Test-Path $parentDir)) {
            New-Item -Path $parentDir -ItemType Directory -Force | Out-Null
        }
        Copy-Item -Path $Source -Destination $Destination -Force
        return
    }

    if (-not (Test-Path $Destination)) {
        New-Item -Path $Destination -ItemType Directory -Force | Out-Null
    }

    $sourceNormalized = (Get-Item $Source).FullName
    $sourceLen = $sourceNormalized.Length

    $items = Get-ChildItem -Path $sourceNormalized -Recurse -Force
    foreach ($item in $items) {
        $relPath = $item.FullName.Substring($sourceLen).TrimStart('\')
        if ([string]::IsNullOrEmpty($relPath)) { continue }

        $parts = $relPath -split '\\'
        $exclude = $false
        foreach ($part in $parts) {
            if ($part -match '^\..*' -or $part -eq 'desktop.ini' `
                -or $part -eq 'Thumbs.db' -or $part -eq '__MACOSX' `
                -or $part -like '*.pdb') {
                $exclude = $true
                break
            }
        }
        if ($exclude) { continue }

        $targetPath = Join-Path $Destination $relPath
        if ($item.PSIsContainer) {
            if (-not (Test-Path $targetPath)) {
                New-Item -Path $targetPath -ItemType Directory -Force | Out-Null
            }
        } else {
            $parentDir = Split-Path $targetPath -Parent
            if (-not (Test-Path $parentDir)) {
                New-Item -Path $parentDir -ItemType Directory -Force | Out-Null
            }
            Copy-Item -Path $item.FullName -Destination $targetPath -Force
        }
    }
}

function Expand-AndFlattenArchive {
    param(
        [string]$ZipPath,
        [string]$TempExtractDir,
        [string]$DestinationDir
    )

    Recreate-Directory -Path $TempExtractDir
    Expand-Archive -Path $ZipPath -DestinationPath $TempExtractDir -Force

    $topItems = Get-ChildItem -Path $TempExtractDir -Force | Where-Object { $_.Name -ne '__MACOSX' }
    $copySource = $TempExtractDir
    if ($topItems.Count -eq 1 -and $topItems[0].PSIsContainer) {
        $copySource = $topItems[0].FullName
    }

    Recreate-Directory -Path $DestinationDir
    Copy-ItemWithExclude -Source $copySource -Destination $DestinationDir
}
