@{
    output = @{
        zip_name               = 'LE3X_99_氏名_作品'
        generated_dir          = 'Generated'
        project_folder_name    = 'ソースコード'
        executable_folder_name = '実行ファイル'
    }

    works = @(
        @{
            work_folder_name                 = '01_PersonalWork'
            local_source_path                = '.\project'
            # git_repository_url             = 'https://github.com/your-account/your-repo.git'
            # google_drive_file_id           = '1XXXXX_FILE_ID'
            # google_drive_zip_id            = '1YYYYY_ZIP_ID'
            # project_msbuild_target_path    = 'CG-1.sln'
            # project_msbuild_configuration  = 'Release'
            # project_msbuild_platform       = 'x64'
            # project_build_copy_list        = @()
            # project_build_output_relative_path = 'x64\Release'
            # test_executable_name           = 'CG-1.exe'
        }
    )
}
