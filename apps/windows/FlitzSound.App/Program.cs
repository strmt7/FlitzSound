using System;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;
using Microsoft.UI.Dispatching;
using Microsoft.UI.Xaml;
using Microsoft.Windows.AppLifecycle;

namespace FlitzSound.App;

// Custom entry point (DISABLE_XAML_GENERATED_MAIN in the csproj)
// so single-instance redirection is decided before any window is
// created: WinUI 3 apps are multi-instanced by default, so without
// this a second launch -- double-clicking another audio file in
// Explorer while playing -- starts a second player window/process
// instead of opening the file in the running one. Pattern follows
// Microsoft Learn, "How to create a single-instanced WinUI app
// with C#" (app-lifecycle API, Windows App SDK 1.6 as pinned).
public static class Program
{
    [STAThread]
    public static int Main(string[] args)
    {
        WinRT.ComWrappersSupport.InitializeComWrappers();
        if (!DecideRedirection())
        {
            Application.Start(p =>
            {
                var context =
                    new DispatcherQueueSynchronizationContext(
                        DispatcherQueue.GetForCurrentThread());
                SynchronizationContext.SetSynchronizationContext(
                    context);
                _ = new App();
            });
        }
        return 0;
    }

    // True when another instance already owns the key and this
    // process redirected its activation to it and must exit
    // without creating a window.
    private static bool DecideRedirection()
    {
        AppActivationArguments activation =
            AppInstance.GetCurrent().GetActivatedEventArgs();
        AppInstance keyInstance =
            AppInstance.FindOrRegisterForKey("FlitzSound");
        if (keyInstance.IsCurrent)
        {
            keyInstance.Activated += (_, args) =>
                App.OnRedirectedActivation(args);
            return false;
        }
        RedirectActivationTo(activation, keyInstance);
        return true;
    }

    // Redirect on a worker thread and wait with
    // CoWaitForMultipleObjects, which pumps COM messages on this
    // STA thread while waiting (a plain Wait would deadlock the
    // redirection); then bring the running instance forward.
    private static void RedirectActivationTo(
        AppActivationArguments activation, AppInstance keyInstance)
    {
        IntPtr redirectEvent =
            CreateEvent(IntPtr.Zero, true, false, null);
        Task.Run(() =>
        {
            keyInstance.RedirectActivationToAsync(activation)
                .AsTask().Wait();
            SetEvent(redirectEvent);
        });
        _ = CoWaitForMultipleObjects(
            0, 0xFFFFFFFF, 1, new[] { redirectEvent }, out _);
        Process process =
            Process.GetProcessById((int)keyInstance.ProcessId);
        SetForegroundWindow(process.MainWindowHandle);
    }

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode)]
    private static extern IntPtr CreateEvent(
        IntPtr eventAttributes, bool manualReset,
        bool initialState, string? name);

    [DllImport("kernel32.dll")]
    private static extern bool SetEvent(IntPtr eventHandle);

    [DllImport("ole32.dll")]
    private static extern uint CoWaitForMultipleObjects(
        uint flags, uint timeoutMs, ulong handleCount,
        IntPtr[] handles, out uint handleIndex);

    [DllImport("user32.dll")]
    private static extern bool SetForegroundWindow(IntPtr window);
}
