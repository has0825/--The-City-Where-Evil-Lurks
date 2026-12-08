<#
.SYNOPSIS
    ポートフォリオ収集・整理・ビルド・検証を自動化する PowerShell パイプラインスクリプト。
.DESCRIPTION
    1. Python / Git の存在確認と requirements.txt による依存ライブラリの自動セットアップを行います。
    2. config.psd1 および lib/ モジュールが配置されている場合、作品のソース取得・資料ダウンロード・MSBuild ビルド・成果物配置・スモークテストを実行します。
.NOTES
    動作前提条件:
      - Windows PowerShell 5.1 以上 (本ファイルは BOM 付き UTF-8 で保存)
      - Python 3.x (pip 利用可能) および Git が PATH に通っていること
      - MSBuild を使用する場合は Visual Studio / Build Tools が導入されていること
    実行権限 (実行ポリシー):
      スクリプトの実行がブロックされる場合は、以下のいずれかで実行してください。
        Set-ExecutionPolicy -ExecutionPolicy RemoteSigned -Scope CurrentUser
      または単発実行:
        powershell -ExecutionPolicy Bypass -File .\PortfolioPipeline.ps1
#>
param(
    [string]$TargetWork = $null,
    [switch]$SkipDownload,
    [switch]$SkipBuild,
    [switch]$SkipSmokeTest,
    [switch]$KeepIntermediate
)

$ErrorActionPreference = 'Stop'
$requirementsFileName = 'requirements.txt'
$configFileName = 'config.psd1'

Write-Host '--- 環境確認を開始します ---'

# Step 1. Python の確認
Write-Host 'Step 1: Python の確認中...'
try {
    $pythonVersion = python --version 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "Python の実行に失敗しました (終了コード: $LASTEXITCODE)"
    }
    Write-Host "OK: $pythonVersion"
} catch {
    Write-Host "失敗: Python が見つかりません ($($_.Exception.Message))" -ForegroundColor Red
    Read-Host '終了するには Enter キーを押してください...'
    exit 1
}

# Step 2. Git の確認
Write-Host 'Step 2: Git の確認中...'
try {
    $gitVersion = git --version 2>&1
    if ($LASTEXITCODE -ne 0) {
        throw "Git の実行に失敗しました (終了コード: $LASTEXITCODE)"
    }
    Write-Host "OK: $gitVersion"
} catch {
    Write-Host "失敗: Git が見つかりません ($($_.Exception.Message))" -ForegroundColor Red
    Read-Host '終了するには Enter キーを押してください...'
    exit 1
}

# Step 3. 依存ライブラリの準備
Write-Host 'Step 3: 依存ライブラリの確認中...'
try {
    $reqFile = Join-Path $PSScriptRoot $requirementsFileName
    if (-not (Test-Path $reqFile)) {
        throw "$requirementsFileName が見つかりません。"
    }

    $oldEAP = $ErrorActionPreference
    $ErrorActionPreference = 'SilentlyContinue'
    python -c "import googleapiclient, google_auth_oauthlib" 2>$null
    $ErrorActionPreference = $oldEAP
    $installed = ($LASTEXITCODE -eq 0)

    if (-not $installed) {
        Write-Host '未導入: インストールを開始します'
        python -m pip install -r $reqFile --upgrade --no-warn-script-location 2>&1 | Out-Null
        if ($LASTEXITCODE -ne 0) {
            throw "pip install が終了コード $LASTEXITCODE で失敗しました。"
        }
        $ErrorActionPreference = 'SilentlyContinue'
        python -c "import googleapiclient, google_auth_oauthlib" 2>$null
        $ErrorActionPreference = $oldEAP
        if ($LASTEXITCODE -ne 0) {
            throw 'インストール後もライブラリのインポートに失敗しました。'
        }
        Write-Host 'インストール完了'
    } else {
        Write-Host '導入済み'
    }
} catch {
    Write-Host "失敗: $($_.Exception.Message)" -ForegroundColor Red
    Read-Host '終了するには Enter キーを押してください...'
    exit 1
}

Write-Host '--- 環境確認と準備が完了しました ---'

# ライブラリの読み込み (単体実行時は環境確認のみで正常終了)
$libDir = Join-Path $PSScriptRoot 'lib'
$configPath = Join-Path $PSScriptRoot $configFileName
if (-not (Test-Path $libDir) -and -not (Test-Path $configPath)) {
    Write-Host '補足: lib フォルダおよび config.psd1 が未配置のため、環境確認のみで処理を終了します。' -ForegroundColor Yellow
    exit 0
}

$requiredLibs = @('ConfigAssert.ps1', 'FileUtils.ps1', 'BuildUtils.ps1', 'PipelineTasks.ps1')
foreach ($libFile in $requiredLibs) {
    $libPath = Join-Path $libDir $libFile
    if (-not (Test-Path $libPath)) {
        Write-Host "エラーが発生しました: 必須ライブラリが見つかりません ($libPath)" -ForegroundColor Red
        Read-Host '終了するには Enter キーを押してください...'
        exit 1
    }
    . $libPath
}
$pyDownloadScript = Join-Path $libDir 'download_file.py'

$pipelineSucceeded = $false
$intermediateDir = Join-Path $PSScriptRoot 'Intermediate'

try {
    # 設定の読み込みと検証
    if (-not (Test-Path $configPath)) {
        throw "$configFileName が見つかりません。"
    }
    $config = Import-PowerShellDataFile -Path $configPath
    Assert-Config -Config $config -RootPath $PSScriptRoot

    $zipName = $config.output.zip_name
    $generatedDir = Join-Path $PSScriptRoot $config.output.generated_dir
    $workDir = Join-Path $generatedDir $zipName

    # 収集用フォルダの準備
    try {
        Recreate-Directory -Path $intermediateDir
        if (-not (Test-Path $workDir)) {
            New-Item -Path $workDir -ItemType Directory -Force | Out-Null
        }
    } catch {
        throw "収集用フォルダの準備に失敗しました。原因: $($_.Exception.Message)"
    }

    if ($null -eq $config.works -or $config.works.Count -eq 0) {
        Write-Host '警告: config.psd1 に処理対象の作品 (works) が定義されていません。' -ForegroundColor Yellow
        $pipelineSucceeded = $true
        return
    }

    $matchedTarget = $false
    $workIndex = 1

    foreach ($work in $config.works) {
        if ([string]::IsNullOrEmpty($work.work_folder_name)) { continue }
        if (-not [string]::IsNullOrEmpty($TargetWork) `
            -and $work.work_folder_name -ne $TargetWork) {
            continue
        }

        $matchedTarget = $true
        Write-Host "`n=== 作品処理開始: $($work.work_folder_name) ===" -ForegroundColor Cyan

        $workPath = Join-Path $workDir $work.work_folder_name
        if (-not (Test-Path $workPath)) {
            New-Item -Path $workPath -ItemType Directory -Force | Out-Null
        }

        $projFolder = if ([string]::IsNullOrEmpty($config.output.project_folder_name)) {
            'ソースコード'
        } else {
            $config.output.project_folder_name
        }
        $execFolder = if ([string]::IsNullOrEmpty($config.output.executable_folder_name)) {
            '実行ファイル'
        } else {
            $config.output.executable_folder_name
        }

        $interWorkPath = Join-Path $intermediateDir ("work_{0:00}" -f $workIndex)
        $interProjPath = Join-Path $interWorkPath 'Source'
        $destProjPath = Join-Path $workPath $projFolder

        # 1. ソースコードの取得 (Git または ローカル)
        if (-not [string]::IsNullOrEmpty($work.git_repository_url)) {
            Invoke-PipelineTask -Message 'Git リポジトリをクローン中...' `
                -Action { Get-SourceFromGit -RepoUrl $work.git_repository_url -CloneDestPath $interProjPath } `
                -ErrorMessage "作品 '$($work.work_folder_name)' の Git 取得に失敗しました。"
        } elseif (-not [string]::IsNullOrEmpty($work.local_source_path)) {
            $resolvedLocal = $work.local_source_path
            if (-not [System.IO.Path]::IsPathRooted($resolvedLocal)) {
                $resolvedLocal = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot $resolvedLocal))
            }
            Invoke-PipelineTask -Message 'ローカルソースをステージング中...' `
                -Action {
                    Recreate-Directory -Path $interProjPath
                    Copy-ItemWithExclude -Source $resolvedLocal -Destination $interProjPath
                } `
                -ErrorMessage "作品 '$($work.work_folder_name)' のローカル取得に失敗しました。"
        }

        # 2. Google Drive からの説明資料ダウンロード
        if ($work.google_drive_file_id -and -not $SkipDownload) {
            Invoke-PipelineTask -Message '説明資料をダウンロード中...' `
                -Action {
                    Download-ProgramSpec -SpecId $work.google_drive_file_id `
                        -WorkPath $workPath -PyScriptPath $pyDownloadScript
                } `
                -ErrorMessage "作品 '$($work.work_folder_name)' の資料ダウンロードに失敗しました。"
        }

        # 3. ビルドおよび成果物・実行ファイルの配置
        if ($work.project_msbuild_target_path -and -not $SkipBuild) {
            Invoke-PipelineTask -Message 'MSBuild でビルドと成果物配置を実行中...' `
                -Action {
                    Invoke-MSBuildAndDeploy -Work $work -WorkIndex $workIndex `
                        -WorkPath $workPath -ProjFolder $projFolder `
                        -ExecFolder $execFolder -IntermediateBaseDir $intermediateDir
                } `
                -ErrorMessage "作品 '$($work.work_folder_name)' のビルドに失敗しました。"
        } else {
            Invoke-PipelineTask -Message 'ソースコードを成果物フォルダへ配置中...' `
                -Action {
                    Recreate-Directory -Path $destProjPath
                    Copy-ItemWithExclude -Source $interProjPath -Destination $destProjPath
                } `
                -ErrorMessage "作品 '$($work.work_folder_name)' のソース配置に失敗しました。"

            if ($work.google_drive_zip_id -and -not $SkipDownload) {
                Invoke-PipelineTask -Message '実行ファイル ZIP をダウンロード・展開中...' `
                    -Action {
                        Deploy-ExecutableFromZip -ZipId $work.google_drive_zip_id `
                            -WorkPath $workPath -ExecFolder $execFolder -PyScriptPath $pyDownloadScript
                    } `
                    -ErrorMessage "作品 '$($work.work_folder_name)' の実行ファイル ZIP 配置に失敗しました。"
            }
        }

        # 4. スモークテスト
        if (-not $SkipSmokeTest) {
            Invoke-PipelineTask -Message '実行ファイルのスモークテストを実行中...' `
                -Action {
                    Test-ExecutableSmoke -WorkPath $workPath -ExecFolder $execFolder `
                        -TestExecutableName $work.test_executable_name
                } `
                -ErrorMessage "作品 '$($work.work_folder_name)' のスモークテストに失敗しました。"
        }

        $workIndex++
    }

    if (-not [string]::IsNullOrEmpty($TargetWork) -and -not $matchedTarget) {
        throw "対象作品 '$TargetWork' が設定にありません。"
    }

    $pipelineSucceeded = $true
    Write-Host "`n--- すべての処理が正常に完了しました ---" -ForegroundColor Green
} catch {
    Write-Host "`nエラーが発生しました: $($_.Exception.Message)" -ForegroundColor Red
    Read-Host '終了するには Enter キーを押してください...'
    exit 1
} finally {
    if ($pipelineSucceeded -and -not $KeepIntermediate -and (Test-Path $intermediateDir)) {
        Remove-Item -Path $intermediateDir -Recurse -Force -ErrorAction SilentlyContinue | Out-Null
    }
}
