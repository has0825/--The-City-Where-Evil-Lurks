function Invoke-PipelineTask {
    param(
        [string]$Message,
        [scriptblock]$Action,
        [string]$ErrorMessage
    )

    Write-Host "    -> $Message" -NoNewline
    try {
        & $Action
        Write-Host ' OK' -ForegroundColor Green
    } catch {
        Write-Host ' 失敗' -ForegroundColor Red
        throw "$ErrorMessage 原因: $($_.Exception.Message)"
    }
}

function Get-SourceFromGit {
    param(
        [string]$RepoUrl,
        [string]$CloneDestPath
    )

    Recreate-Directory -Path $CloneDestPath
    git clone --depth 1 $RepoUrl "$CloneDestPath" 2>&1 | Out-Null
    if ($LASTEXITCODE -ne 0) {
        throw "git clone が終了コード $LASTEXITCODE で失敗しました。"
    }

    $gitDir = Join-Path $CloneDestPath '.git'
    if (Test-Path $gitDir) {
        Remove-Item -Path $gitDir -Recurse -Force | Out-Null
    }
}

function Download-ProgramSpec {
    param(
        [string]$SpecId,
        [string]$WorkPath,
        [string]$PyScriptPath
    )

    python "$PyScriptPath" $SpecId "$WorkPath"
    if ($LASTEXITCODE -ne 0) {
        throw "download_file.py が終了コード $LASTEXITCODE で失敗しました。"
    }
}

function Deploy-ExecutableFromZip {
    param(
        [string]$ZipId,
        [string]$WorkPath,
        [string]$ExecFolder,
        [string]$PyScriptPath
    )

    $tempZipDir = Join-Path $WorkPath 'temp_zip_extract'
    Recreate-Directory -Path $tempZipDir

    python "$PyScriptPath" $ZipId "$tempZipDir"
    if ($LASTEXITCODE -ne 0) {
        throw "download_file.py が終了コード $LASTEXITCODE で失敗しました。"
    }

    $zipFiles = @(Get-ChildItem -Path $tempZipDir -Filter '*.zip')
    if ($zipFiles.Count -ne 1) {
        throw "ZIP ファイルは 1 件である必要があります。検出数: $($zipFiles.Count)"
    }

    $destExecPath = Join-Path $WorkPath $ExecFolder
    Expand-AndFlattenArchive -ZipPath $zipFiles[0].FullName `
        -TempExtractDir (Join-Path $tempZipDir 'extracted') `
        -DestinationDir $destExecPath

    Remove-Item -Path $tempZipDir -Recurse -Force | Out-Null
}

function Deploy-ExecutableFromLocal {
    param(
        [string]$LocalPath,
        [string]$WorkPath,
        [string]$ExecFolder,
        [string]$RootPath
    )

    $resolvedPath = $LocalPath
    if (-not [System.IO.Path]::IsPathRooted($LocalPath)) {
        $resolvedPath = [System.IO.Path]::GetFullPath((Join-Path $RootPath $LocalPath))
    }
    if (-not (Test-Path $resolvedPath)) {
        throw "指定されたローカルパスが見つかりません: $resolvedPath"
    }

    $destExecPath = Join-Path $WorkPath $ExecFolder
    if ((Test-Path $resolvedPath -PathType Leaf) -and ($resolvedPath -like '*.zip')) {
        $tempLocalZipDir = Join-Path $WorkPath 'temp_local_zip_extract'
        Expand-AndFlattenArchive -ZipPath $resolvedPath `
            -TempExtractDir $tempLocalZipDir `
            -DestinationDir $destExecPath
        if (Test-Path $tempLocalZipDir) {
            Remove-Item -Path $tempLocalZipDir -Recurse -Force | Out-Null
        }
    } else {
        Recreate-Directory -Path $destExecPath
        Copy-ItemWithExclude -Source $resolvedPath -Destination $destExecPath
    }
}

function Invoke-MSBuildAndDeploy {
    param(
        [hashtable]$Work,
        [int]$WorkIndex,
        [string]$WorkPath,
        [string]$ProjFolder,
        [string]$ExecFolder,
        [string]$IntermediateBaseDir
    )

    $interWorkPath = Join-Path $IntermediateBaseDir ("work_{0:00}" -f $WorkIndex)
    $interProjPath = Join-Path $interWorkPath 'Source'
    $destProjPath = Join-Path $WorkPath $ProjFolder

    Recreate-Directory -Path $destProjPath
    Copy-ItemWithExclude -Source $interProjPath -Destination $destProjPath

    $msbuildPath = Find-MSBuildPath
    $msbuildTarget = Join-Path $interProjPath $Work.project_msbuild_target_path
    if (-not (Test-Path $msbuildTarget)) {
        throw "ビルド対象が見つかりません: $msbuildTarget"
    }

    $configName = if ($Work.project_msbuild_configuration) {
        $Work.project_msbuild_configuration
    } else {
        'Release'
    }

    $logFilePath = Join-Path $interWorkPath 'msbuild.log'
    $msbuildArgs = @(
        "`"$msbuildTarget`"",
        '/t:Build',
        "/p:Configuration=$configName",
        '/v:normal',
        '/nr:false',
        '/fl',
        "/flp:LogFile=`"$logFilePath`";Verbosity=normal"
    )
    if ($Work.project_msbuild_platform) {
        $msbuildArgs += "/p:Platform=`"$($Work.project_msbuild_platform)`""
    }

    & $msbuildPath $msbuildArgs *>$null
    if ($LASTEXITCODE -ne 0) {
        throw "MSBuild が終了コード $LASTEXITCODE で失敗しました。ログ: $logFilePath"
    }

    $destExecPath = Join-Path $WorkPath $ExecFolder
    Recreate-Directory -Path $destExecPath

    $copyList = $Work.project_build_copy_list
    if ($copyList -and $copyList.Count -gt 0) {
        foreach ($relItem in $copyList) {
            if ([string]::IsNullOrEmpty($relItem)) { continue }
            $resolvedSource = Join-Path $interProjPath $relItem
            if (-not (Test-Path $resolvedSource)) {
                throw "コピー対象が見つかりません: $resolvedSource"
            }
            Copy-ItemWithExclude -Source $resolvedSource `
                -Destination (Join-Path $destExecPath (Split-Path $resolvedSource -Leaf))
        }
    } else {
        $outputPathRel = $Work.project_build_output_relative_path
        if ([string]::IsNullOrEmpty($outputPathRel)) {
            throw '出力フォルダの設定 (project_build_output_relative_path) が必要です。'
        }
        $resolvedOutput = Join-Path $interProjPath $outputPathRel
        if (-not (Test-Path $resolvedOutput)) {
            throw "出力フォルダが見つかりません: $resolvedOutput"
        }
        Copy-ItemWithExclude -Source $resolvedOutput -Destination $destExecPath
    }
}

function Test-ExecutableSmoke {
    param(
        [string]$WorkPath,
        [string]$ExecFolder,
        [string]$TestExecutableName,
        [int]$WaitSeconds = 3
    )

    $execDir = Join-Path $WorkPath $ExecFolder
    if (-not (Test-Path $execDir)) { return }

    if (-not [string]::IsNullOrEmpty($TestExecutableName)) {
        $exePath = Join-Path $execDir $TestExecutableName
    } else {
        $exeFiles = @(Get-ChildItem -Path $execDir -Filter '*.exe' -File)
        $exePath = if ($exeFiles.Count -gt 0) { $exeFiles[0].FullName } else { $null }
    }

    if ($null -eq $exePath -or -not (Test-Path $exePath)) { return }

    $process = $null
    try {
        if (Get-Command Unblock-File -ErrorAction SilentlyContinue) {
            Unblock-File -Path $exePath -ErrorAction SilentlyContinue
        }

        $process = Start-Process -FilePath $exePath `
            -WorkingDirectory $execDir -PassThru -WindowStyle Minimized `
            -ErrorAction Stop

        Start-Sleep -Seconds $WaitSeconds

        if ($process.HasExited -and $process.ExitCode -ne 0) {
            throw "起動直後に終了コード $($process.ExitCode) でクラッシュしました。"
        }
    } finally {
        if ($null -ne $process -and -not $process.HasExited) {
            $process.Kill()
        }
    }
}
