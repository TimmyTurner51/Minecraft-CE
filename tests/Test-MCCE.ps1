param(
    [Parameter(Mandatory)][string]$Rom,
    [Parameter(Mandatory)][string]$Libs,
    [string]$Tester="cemu-autotester"
)
$ErrorActionPreference='Stop'
$game=(Resolve-Path -LiteralPath "$PSScriptRoot\..\bin\MCCE.8xp").Path
$run=New-Item -ItemType Directory -Path (Join-Path ([IO.Path]::GetTempPath()) ("MCCE-"+[guid]::NewGuid().ToString("N")))
foreach($suite in @("seeds","reload","height","movement","mining","crafting","menus","title","paused","pigs")){
    $cfg=Get-Content -Raw -LiteralPath "$PSScriptRoot\$suite.json" | ConvertFrom-Json
    $cfg.rom=(Resolve-Path -LiteralPath $Rom).Path.Replace('\','/')
    $cfg.transfer_files=@((Resolve-Path -LiteralPath $Libs).Path.Replace('\','/'),$game.Replace('\','/'))
    $json=Join-Path $run.FullName "$suite.json"
    [IO.File]::WriteAllText($json, ($cfg | ConvertTo-Json -Depth 8), [Text.UTF8Encoding]::new($false))
    & $Tester $json
    if($LASTEXITCODE -ne 0){throw "$suite failed"}
}


