#!/usr/bin/env bash
# Install and start the game from the Windows package in the test machine of vm.py.
#
#   tools/windows/vm/test.sh copy DISC.iso VC_REDIST.exe   put the package, the disc and Microsoft's installer there
#   tools/windows/vm/test.sh first                         without the Visual C++ libraries: the starter must say so
#   tools/windows/vm/test.sh install                       install them, then copy the disc and make the game
#   tools/windows/vm/test.sh state                         processes, files and logs
#   tools/windows/vm/test.sh play [ARGUMENTS]              start the finished game
#
# Pictures go to out/vm/test. Look at them: exit codes are not enough. The machine has no graphics card,
# so the game draws with the processor and is slow.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../../.."
vm=tools/windows/vm/vm.py; mkdir -p out/vm/test
shot() { $vm shot "out/vm/test/$1.png"; }
start() { $vm run "Start-Process C:\\test\\StrangeMachine-windows-x64.exe ${1:-}"; }
case ${1:-} in
  copy)
    $vm put out/win/StrangeMachine-windows-x64.exe 'C:\test\StrangeMachine-windows-x64.exe'
    $vm put "$3" 'C:\test\vc_redist.x64.exe'
    $vm put "$2" 'C:\test\my disc.iso'
    $vm run 'Get-ChildItem C:\test | Format-Table Name,Length' ;;
  first) start; sleep 6; shot first ;;
  install)
    $vm run 'Get-Process StrangeMachine* -ErrorAction SilentlyContinue | Stop-Process
      $p = Start-Process -Wait -PassThru C:\test\vc_redist.x64.exe "/install /quiet /norestart"; "libraries: $($p.ExitCode)"'
    start "-ArgumentList '\"C:\\test\\my disc.iso\"'"; sleep 8; shot install ;;
  state)
    $vm run '$d = "$env:LOCALAPPDATA\strange-machine"
      Get-Process | ? Name -match "strange|clang|rexglue|lld" | Group-Object Name | Format-Table Name,Count
      Get-ChildItem $d,$d\program -ErrorAction SilentlyContinue | Format-Table FullName,Length
      (Get-ChildItem $d\program\build\*.o -ErrorAction SilentlyContinue).Count
      Get-ChildItem $d\logs -ErrorAction SilentlyContinue | % { "== $($_.Name)"; Get-Content $_.FullName -Tail 12 }'
    shot "state-$(date +%H%M%S)" ;;
  play) shift; start "${*:+-ArgumentList $*}" ;;
  *) sed -n '2,12p' "$0"; exit 2 ;;
esac
