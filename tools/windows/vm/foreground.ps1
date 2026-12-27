# Which window takes the keyboard in the test machine: vm.py run - < tools/windows/vm/foreground.ps1
Add-Type @'
using System; using System.Runtime.InteropServices; using System.Text;
public static class W {
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr w, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr w, out uint p);
}
'@
$w = [W]::GetForegroundWindow(); $s = New-Object Text.StringBuilder 256; [void][W]::GetWindowText($w, $s, 256)
$p = 0; [void][W]::GetWindowThreadProcessId($w, [ref]$p)
"foreground: '$s' of $((Get-Process -Id $p).Name)"
