using System.Collections.Generic;
using Microsoft.UI.Windowing;
using Microsoft.UI.Xaml;
using Microsoft.Windows.AppLifecycle;
using Windows.ApplicationModel.Activation;
using Windows.Storage;

namespace FlitzSound.App;

public partial class App : Application
{
    private static App? _current;
    private static readonly object PendingLock = new();
    private static readonly List<AppActivationArguments> Pending =
        new();
    private MainWindow? _window;

    public App()
    {
        _current = this;
        InitializeComponent();
    }

    // A second launch redirected its activation to this instance
    // (Program.DecideRedirection). May arrive on any thread, and
    // possibly before OnLaunched created the window if the second
    // launch raced startup; queue it in that case and let
    // OnLaunched drain the queue. _window is only assigned under
    // PendingLock, so an activation is either queued before the
    // drain or enqueued on the window's dispatcher -- never lost
    // between the two.
    internal static void OnRedirectedActivation(
        AppActivationArguments activation)
    {
        MainWindow? window;
        lock (PendingLock)
        {
            window = _current?._window;
            if (window is null)
            {
                Pending.Add(activation);
                return;
            }
        }
        window.DispatcherQueue.TryEnqueue(
            () => HandleActivation(window, activation));
    }

    protected override void OnLaunched(
        Microsoft.UI.Xaml.LaunchActivatedEventArgs args)
    {
        var window = new MainWindow();
        lock (PendingLock)
        {
            _window = window;
        }
        window.Activate();

        // File activation (the .fls/.flsound and common-format
        // associations in Package.appxmanifest): OnLaunched's
        // args always report Launch in WinUI 3, so the real
        // activation kind comes from the Windows App SDK
        // app-lifecycle API. A second launch while running is
        // redirected here instead of starting a second instance
        // (Program.DecideRedirection); its activation arrives
        // through OnRedirectedActivation above.
        HandleActivation(
            window,
            AppInstance.GetCurrent().GetActivatedEventArgs());
        List<AppActivationArguments> pending;
        lock (PendingLock)
        {
            pending = new List<AppActivationArguments>(Pending);
            Pending.Clear();
        }
        foreach (AppActivationArguments activation in pending)
            HandleActivation(window, activation);
    }

    private static void HandleActivation(
        MainWindow window, AppActivationArguments activation)
    {
        // Plain relaunch (or a file open) brings the running
        // window forward, restoring it if minimized.
        if (window.AppWindow.Presenter is OverlappedPresenter
            { State: OverlappedPresenterState.Minimized } presenter)
            presenter.Restore();
        window.AppWindow.Show();
        window.Activate();
        if (activation.Kind == ExtendedActivationKind.File &&
            activation.Data is IFileActivatedEventArgs fileArgs)
        {
            var files = new List<StorageFile>();
            foreach (IStorageItem item in fileArgs.Files)
            {
                // Filter to the same supported names the picker
                // and drag-and-drop accept: an activation that
                // somehow carries an unsupported file (a mixed
                // Explorer multi-select, a stale association)
                // must not queue it and fail on Play, and an
                // all-unsupported activation leaves any restored
                // queue untouched (files.Count == 0 below).
                if (item is StorageFile file &&
                    TransportLogic.IsSupportedAudioFileName(
                        file.Name, MainWindow.AudioExtensions))
                    files.Add(file);
            }
            if (files.Count > 0)
                _ = window.OpenFilesAsync(files);
        }
    }
}
