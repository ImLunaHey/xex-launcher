$ErrorActionPreference = "Stop"

$taskName = "XEX Dashboard Interactive Xenia"
$action = New-ScheduledTaskAction `
    -Execute "C:\xenia-test\app\xenia.exe" `
    -Argument "--log_file=C:\xenia-test\launcher-visible.log C:\xenia-test\title\default.xex" `
    -WorkingDirectory "C:\xenia-test"
$principal = New-ScheduledTaskPrincipal `
    -UserId "xexdev" `
    -LogonType Interactive `
    -RunLevel Limited

Unregister-ScheduledTask -TaskName $taskName -Confirm:$false -ErrorAction SilentlyContinue
Register-ScheduledTask -TaskName $taskName -Action $action -Principal $principal | Out-Null
Start-ScheduledTask -TaskName $taskName

$deadline = (Get-Date).AddSeconds(15)
do {
    Start-Sleep -Milliseconds 250
    $xenia = Get-Process -Name "xenia" -ErrorAction SilentlyContinue |
        Select-Object -First 1
} while ($null -eq $xenia -and (Get-Date) -lt $deadline)

if ($null -eq $xenia) {
    throw "Xenia did not start in the interactive Windows session"
}

$xenia | Select-Object ProcessName, Id, SessionId, Responding, StartTime, Path |
    Format-List
Unregister-ScheduledTask -TaskName $taskName -Confirm:$false
