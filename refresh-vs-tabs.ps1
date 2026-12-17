param([string]$SolutionName = "BukiSolution.sln")

Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.ComTypes;

public class VsRotHelper {
    [DllImport("ole32.dll")]
    private static extern int GetRunningObjectTable(int reserved, out IRunningObjectTable prot);

    [DllImport("ole32.dll")]
    private static extern int CreateBindCtx(int reserved, out IBindCtx ppbc);

    [DllImport("user32.dll")]
    public static extern bool SetForegroundWindow(IntPtr hWnd);

    [DllImport("user32.dll")]
    public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);

    public static List<object> GetRunningVsInstances() {
        var instances = new List<object>();
        IRunningObjectTable rot;
        IEnumMoniker enumMoniker;
        if (GetRunningObjectTable(0, out rot) == 0) {
            rot.EnumRunning(out enumMoniker);
            enumMoniker.Reset();
            IMoniker[] monikers = new IMoniker[1];
            IntPtr fetched = IntPtr.Zero;
            while (enumMoniker.Next(1, monikers, fetched) == 0) {
                IBindCtx bindCtx;
                CreateBindCtx(0, out bindCtx);
                string displayName;
                monikers[0].GetDisplayName(bindCtx, null, out displayName);
                if (displayName.StartsWith("!VisualStudio.DTE")) {
                    object obj;
                    if (rot.GetObject(monikers[0], out obj) == 0) {
                        instances.Add(obj);
                    }
                }
            }
        }
        return instances;
    }
}
"@

foreach ($dte in [VsRotHelper]::GetRunningVsInstances()) {
    $isTarget = $false
    $hwnd = [IntPtr]::Zero
    try {
        if ($dte.Solution.FullName -like "*$SolutionName") {
            $isTarget = $true
            $hwnd = [IntPtr]$dte.MainWindow.HWnd
        }
    } catch { }

    if (-not $isTarget -or $hwnd -eq [IntPtr]::Zero) { continue }

    # 1. Bring Visual Studio to the foreground so it detects file changes
    try {
        [VsRotHelper]::ShowWindow($hwnd, 9) | Out-Null # SW_RESTORE
        [VsRotHelper]::SetForegroundWindow($hwnd) | Out-Null
        $dte.MainWindow.Activate()
    } catch { }

    # 2. Wait for the "File Modification Detected" modal dialog and click "Reload"
    $vsRoot = [System.Windows.Automation.AutomationElement]::FromHandle($hwnd)
    $dialogCond = New-Object System.Windows.Automation.PropertyCondition(
        [System.Windows.Automation.AutomationElement]::NameProperty,
        "File Modification Detected"
    )
    $reloadCond = New-Object System.Windows.Automation.AndCondition(
        (New-Object System.Windows.Automation.PropertyCondition(
            [System.Windows.Automation.AutomationElement]::ControlTypeProperty,
            [System.Windows.Automation.ControlType]::Button
        )),
        (New-Object System.Windows.Automation.PropertyCondition(
            [System.Windows.Automation.AutomationElement]::NameProperty,
            "Reload"
        ))
    )

    Write-Host "Waiting for 'File Modification Detected' dialog..."
    $clickedReload = $false
    for ($i = 0; $i -lt 30; $i++) { # Poll for up to 6 seconds
        Start-Sleep -Milliseconds 200
        try {
            $dialog = $vsRoot.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $dialogCond)
            if ($dialog -ne $null) {
                $reloadBtn = $dialog.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $reloadCond)
                if ($reloadBtn -ne $null) {
                    $invokePattern = $reloadBtn.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern)
                    $invokePattern.Invoke()
                    $clickedReload = $true
                    Write-Host "Clicked Reload button."
                    break
                }
            }
        } catch { }
    }

    if (-not $clickedReload) {
        Write-Host "No reload dialog detected (already reloaded or auto-reloading)."
    }

    # 3. Wait until Visual Studio finishes reloading the solution and all projects
    Start-Sleep -Milliseconds 500
    $ready = $false
    $attempts = 0
    while (-not $ready -and $attempts -lt 120) {
        Start-Sleep -Milliseconds 300
        $attempts++
        try {
            # Ensure dialog is completely gone
            $dialog = $vsRoot.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $dialogCond)
            if ($dialog -ne $null) { continue }

            # Ensure COM is responsive and solution is open
            if (-not $dte.Solution.IsOpen) { continue }
            $count = $dte.Windows.Count

            # Ensure no project is still in an unloaded/reloading state
            $loading = $false
            foreach ($proj in $dte.Solution.Projects) {
                if ($proj.Kind -eq "{67294A52-A4F0-4D18-9132-25E96F5672FB}") {
                    $loading = $true
                    break
                }
            }

            if (-not $loading) {
                $ready = $true
            }
        } catch {
            # COM is busy mid-reload; keep polling
        }
    }

    if (-not $ready) {
        Write-Warning "Timed out waiting for Visual Studio reload."
        continue
    }

    # Brief pause so VS finishes re-attaching document windows to project items
    Start-Sleep -Milliseconds 600

    # 4. Close and reopen all document tabs cleanly
    try {
        $seenPaths = New-Object 'System.Collections.Generic.HashSet[string]' ([System.StringComparer]::OrdinalIgnoreCase)
        $filesToReopen = New-Object 'System.Collections.Generic.List[string]'
        $activeFile = $null

        if ($dte.ActiveDocument -ne $null) {
            $activeFile = $dte.ActiveDocument.FullName
        }

        for ($i = $dte.Windows.Count; $i -ge 1; $i--) {
            $win = $dte.Windows.Item($i)
            if ($win.Kind -eq "Document" -and $win.Document -ne $null) {
                $doc = $win.Document
                $docPath = $doc.FullName

                if (-not $doc.Saved) {
                    $doc.Save()
                }

                if ($seenPaths.Add($docPath)) {
                    $filesToReopen.Add($docPath)
                }
                $win.Close()
            }
        }

        $filesToReopen.Reverse()

        foreach ($file in $filesToReopen) {
            if (Test-Path $file) {
                $dte.ItemOperations.OpenFile($file) | Out-Null
            }
        }

        if ($activeFile -ne $null -and (Test-Path $activeFile)) {
            $dte.ItemOperations.OpenFile($activeFile) | Out-Null
        }

        Write-Host "Visual Studio tabs refreshed successfully."
    } catch {
        Write-Warning "Could not refresh all tabs: $_"
    }
}
