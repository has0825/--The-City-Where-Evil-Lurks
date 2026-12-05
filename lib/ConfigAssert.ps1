function Assert-Config {
    param(
        [hashtable]$Config,
        [string]$RootPath = $PSScriptRoot
    )

    if ($null -eq $Config.output) {
        throw 'config.psd1 内に output がありません。'
    }

    foreach ($field in @('zip_name', 'generated_dir')) {
        if ([string]::IsNullOrEmpty($Config.output.$field)) {
            throw "output の必須項目 $field が不足しています。"
        }
    }

    if ($null -eq $Config.works -or $Config.works.Count -eq 0) {
        return
    }

    foreach ($work in $Config.works) {
        if ([string]::IsNullOrEmpty($work.work_folder_name)) {
            throw '作品フォルダ名 (work_folder_name) が不足しています。'
        }

        $hasGit = -not [string]::IsNullOrEmpty($work.git_repository_url)
        $hasLocal = -not [string]::IsNullOrEmpty($work.local_source_path)
        $sourceCount = [int]$hasGit + [int]$hasLocal

        if ($sourceCount -eq 0) {
            throw "作品 '$($work.work_folder_name)' の取得元 (git_repository_url または local_source_path) を指定してください。"
        }
        if ($sourceCount -gt 1) {
            throw "作品 '$($work.work_folder_name)' では Git とローカルパスはどちらか一方だけ指定してください。"
        }

        if ($hasLocal) {
            $localPath = $work.local_source_path
            if (-not [System.IO.Path]::IsPathRooted($localPath)) {
                $localPath = [System.IO.Path]::GetFullPath((Join-Path $RootPath $localPath))
            }
            if (-not (Test-Path $localPath)) {
                throw "local_source_path が存在しません: $localPath"
            }
        }
    }
}
