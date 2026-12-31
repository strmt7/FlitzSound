using System.Collections.Generic;
using Microsoft.UI.Xaml;
using Microsoft.Windows.AppLifecycle;
using Windows.ApplicationModel.Activation;
using Windows.Storage;

namespace FlitzSound.App;

public partial class App : Application
{
    private Window? _window;

    public App()
    {
        InitializeComponent();
    }

    protected override void OnLaunched(
        Microsoft.UI.Xaml.LaunchActivatedEventArgs args)
    {
        var window = new MainWindow();
        _window = window;
        window.Activate();

        // File activation (the .fls/.flsound and common-format
        // associations in Package.appxmanifest): OnLaunched's
        // args always report Launch in WinUI 3, so the real
        // activation kind comes
        // from the Windows App SDK app-lifecycle API. Only the
        // initial activation is handled; a second launch while
        // running starts a second instance (instance redirection
        // is future work, not claimed).
        AppActivationArguments activation =
            AppInstance.GetCurrent().GetActivatedEventArgs();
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
