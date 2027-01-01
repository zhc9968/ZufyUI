param(
    [Parameter(Mandatory = $true)]
    [string]$OutputPath,
    [string]$ProcessName = "ZufyUI"
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using System.Threading;

public static class ZufyNativeWindowCapture
{
    private struct RECT { public int Left, Top, Right, Bottom; }

    [DllImport("user32.dll")]
    private static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);

    [DllImport("user32.dll")]
    private static extern bool GetWindowRect(IntPtr hwnd, out RECT rect);

    [DllImport("user32.dll")]
    private static extern bool SetForegroundWindow(IntPtr hwnd);

    [DllImport("user32.dll")]
    private static extern bool ShowWindowAsync(IntPtr hwnd, int command);

    [DllImport("user32.dll")]
    private static extern bool SetCursorPos(int x, int y);

    [DllImport("user32.dll")]
    private static extern int GetSystemMetrics(int index);

    public static string Capture(IntPtr hwnd, string outputPath)
    {
        // PER_MONITOR_AWARE_V2: GetWindowRect and CopyFromScreen must use
        // physical pixels rather than the 200% DPI virtualized 1000x700 size.
        SetThreadDpiAwarenessContext(new IntPtr(-4));
        ShowWindowAsync(hwnd, 9);
        SetForegroundWindow(hwnd);

        RECT rect;
        if (!GetWindowRect(hwnd, out rect))
            throw new InvalidOperationException("GetWindowRect failed");

        int width = rect.Right - rect.Left;
        int height = rect.Bottom - rect.Top;
        if (width <= 0 || height <= 0)
            throw new InvalidOperationException("Invalid window bounds");

        // Capture without the pointer overlay inside the window.
        int screenW = GetSystemMetrics(0);
        int screenH = GetSystemMetrics(1);
        int pointerX = Math.Max(0, screenW - 2);
        int pointerY = Math.Max(0, screenH - 2);
        if (pointerX >= rect.Left && pointerX < rect.Right &&
            pointerY >= rect.Top && pointerY < rect.Bottom)
        {
            pointerX = Math.Max(0, rect.Left - 4);
            pointerY = Math.Max(0, rect.Top - 4);
        }
        SetCursorPos(pointerX, pointerY);
        Thread.Sleep(250);

        if (!GetWindowRect(hwnd, out rect))
            throw new InvalidOperationException("GetWindowRect failed after foreground");
        width = rect.Right - rect.Left;
        height = rect.Bottom - rect.Top;

        string directory = Path.GetDirectoryName(Path.GetFullPath(outputPath));
        if (!string.IsNullOrEmpty(directory))
            Directory.CreateDirectory(directory);

        using (Bitmap bitmap = new Bitmap(width, height, PixelFormat.Format32bppArgb))
        using (Graphics graphics = Graphics.FromImage(bitmap))
        {
            graphics.CopyFromScreen(rect.Left, rect.Top, 0, 0,
                new Size(width, height), CopyPixelOperation.SourceCopy);
            bitmap.Save(outputPath, ImageFormat.Png);
        }
        return width + "x" + height;
    }
}
'@ -ReferencedAssemblies System.Drawing

$process = Get-Process -Name $ProcessName -ErrorAction Stop | Select-Object -First 1
if ($process.MainWindowHandle -eq [IntPtr]::Zero) {
    throw "Process '$ProcessName' has no main window"
}

$destination = [IO.Path]::GetFullPath($OutputPath)
$size = [ZufyNativeWindowCapture]::Capture($process.MainWindowHandle, $destination)
Write-Output "captured $destination ($size)"
