# Runs in the test machine, in the desktop session of its user. Runs the scripts that vm.py sends.
# The machine has no network but the port that QEMU forwards from the host's own loopback address.
param([string]$mode)
if ($mode -eq 'prepare') { # During the installation of Windows, as the system. The user does not exist yet.
  New-Item -ItemType Directory -Force C:\lab | Out-Null; Copy-Item $PSCommandPath C:\lab\agent.ps1
  $action = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument '-NoProfile -ExecutionPolicy Bypass -File C:\lab\agent.ps1 install'
  Register-ScheduledTask -TaskName LabInstall -Action $action -Trigger (New-ScheduledTaskTrigger -AtLogOn) -User SYSTEM `
    -RunLevel Highest -Force *> C:\lab\prepare.log
  exit
}
if ($mode -eq 'install') { # At the first start of the desktop, as the system.
  Start-Transcript C:\lab\install.log
  if (-not (Get-LocalUser lab -ErrorAction SilentlyContinue)) { exit }
  $user = (Get-LocalUser lab).SID.Value # The name alone can also mean the computer.
  Add-LocalGroupMember -SID S-1-5-32-544 -Member $user
  powercfg /change monitor-timeout-ac 0; powercfg /change standby-timeout-ac 0; powercfg /hibernate off
  Set-Service wuauserv -StartupType Disabled
  New-NetFirewallRule -DisplayName 'Lab agent' -Direction Inbound -Protocol TCP -LocalPort 8080 -Action Allow | Out-Null
  $action = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument '-NoProfile -WindowStyle Minimized -ExecutionPolicy Bypass -File C:\lab\agent.ps1'
  $settings = New-ScheduledTaskSettingsSet -ExecutionTimeLimit 0 -AllowStartIfOnBatteries
  Register-ScheduledTask -TaskName LabAgent -Action $action -Trigger (New-ScheduledTaskTrigger -AtLogOn -User $user) `
    -Settings $settings -User $user -RunLevel Highest -Force | Out-Null
  Unregister-ScheduledTask -TaskName LabInstall -Confirm:$false
  Restart-Computer -Force # The user gets the new rights at the next start.
  exit
}
$listener = New-Object System.Net.HttpListener
$listener.Prefixes.Add('http://+:8080/'); $listener.Start()
while ($true) {
  $context = $listener.GetContext(); $request = $context.Request; $response = $context.Response
  try {
    $path = $request.QueryString['path']
    if ($request.HttpMethod -eq 'PUT') {
      New-Item -ItemType Directory -Force (Split-Path $path) | Out-Null
      $file = [IO.File]::Create($path); try { $request.InputStream.CopyTo($file) } finally { $file.Close() }
    } elseif ($request.HttpMethod -eq 'GET' -and $path) {
      $file = [IO.File]::Open($path, 'Open', 'Read', 'ReadWrite'); $response.ContentLength64 = $file.Length
      try { $file.CopyTo($response.OutputStream) } finally { $file.Close() }
    } elseif ($request.HttpMethod -eq 'POST') {
      # With the mark at its start, PowerShell 5 reads the script as UTF-8.
      $text = (New-Object IO.StreamReader($request.InputStream, [Text.Encoding]::UTF8)).ReadToEnd()
      [IO.File]::WriteAllText('C:\lab\run.ps1', "[Console]::OutputEncoding=[Text.Encoding]::UTF8`n" + $text, (New-Object Text.UTF8Encoding($true)))
      [Console]::OutputEncoding = [Text.Encoding]::UTF8
      $output = (powershell -NoProfile -ExecutionPolicy Bypass -File C:\lab\run.ps1 2>&1 | Out-String -Width 300)
      $bytes = [Text.Encoding]::UTF8.GetBytes($output); $response.OutputStream.Write($bytes, 0, $bytes.Length)
    } else { $bytes = [Text.Encoding]::UTF8.GetBytes("ready"); $response.OutputStream.Write($bytes, 0, 5) }
  } catch {
    try { $response.StatusCode = 500; $bytes = [Text.Encoding]::UTF8.GetBytes("$_"); $response.OutputStream.Write($bytes, 0, $bytes.Length) } catch {}
  }
  try { $response.Close() } catch {}
}
