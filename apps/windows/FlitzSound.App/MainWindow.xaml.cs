using Microsoft.UI.Xaml;

namespace FlitzSound.App;

public sealed partial class MainWindow : Window
{
    private bool _playing;

    public MainWindow()
    {
        InitializeComponent();
        ExtendsContentIntoTitleBar = true;
    }

    private void OnPlayPauseClicked(object sender, RoutedEventArgs e)
    {
        // Playback pipeline lands in milestone M3 (docs/ROADMAP.md).
        _playing = !_playing;
        PlayPauseButton.Content = _playing ? "Pause" : "Play";
    }
}
