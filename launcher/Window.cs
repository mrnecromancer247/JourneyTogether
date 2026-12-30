using System; using System.Diagnostics; using System.IO; using System.Threading; using System.Threading.Tasks; using System.Windows; using System.Windows.Controls; using System.Windows.Documents; using System.Windows.Input;
using System.Windows.Media; using System.Windows.Media.Effects; using System.Windows.Media.Imaging; using System.Windows.Shapes; using Path = System.IO.Path;

class MainWindow : Window {
    static Brush C(string s) { var b = (Brush)new BrushConverter().ConvertFromString(s); b.Freeze(); return b; }
    static Color K(string s) { return (Color)ColorConverter.ConvertFromString(s); }
    static readonly Brush Light = C("#FFF6E3"), Soft = C("#D9FFF0D8"), Dark = C("#4A1D12");
    readonly TextBlock news = Line(14), save = Line(13), state = Line(14); readonly Button go, upd, open; Core.News found; bool busy;

    static TextBlock Line(double size) { return new TextBlock { FontSize = size, Foreground = Light, TextWrapping = TextWrapping.Wrap, VerticalAlignment = VerticalAlignment.Center }; }
    static Button Push(string text, double size, Thickness pad, Brush back, Brush over) {
        var b = new Button { Content = text, FontSize = size, Padding = pad, Background = back, Foreground = Dark, Cursor = Cursors.Hand, FontWeight = FontWeights.SemiBold };
        var f = new FrameworkElementFactory(typeof(Border)); f.Name = "b"; f.SetValue(Border.CornerRadiusProperty, new CornerRadius(size * .45)); f.SetValue(Border.BackgroundProperty, new TemplateBindingExtension(BackgroundProperty)); f.SetValue(Border.PaddingProperty, new TemplateBindingExtension(PaddingProperty));
        var c = new FrameworkElementFactory(typeof(ContentPresenter)); c.SetValue(HorizontalAlignmentProperty, HorizontalAlignment.Center); c.SetValue(VerticalAlignmentProperty, VerticalAlignment.Center); f.AppendChild(c);
        var t = new ControlTemplate(typeof(Button)) { VisualTree = f };
        foreach (var p in new[] { IsMouseOverProperty, IsKeyboardFocusedProperty }) { var o = new Trigger { Property = p, Value = true }; o.Setters.Add(new Setter(Border.BackgroundProperty, over, "b")); t.Triggers.Add(o); }
        var d = new Trigger { Property = IsEnabledProperty, Value = false }; d.Setters.Add(new Setter(OpacityProperty, .55)); t.Triggers.Add(d); b.Template = t; return b; }
    static TextBlock Link(string text, Action a) { var h = new Hyperlink(new Run(text)) { Foreground = Dark, TextDecorations = null }; h.MouseEnter += (s, e) => h.TextDecorations = TextDecorations.Underline; h.MouseLeave += (s, e) => h.TextDecorations = null; h.Click += (s, e) => a(); return new TextBlock(h) { FontSize = 13, FontWeight = FontWeights.SemiBold, Margin = new Thickness(0, 0, 22, 0) }; }
    static Path_ Shape(string d, Brush b) { return new Path_ { Data = Geometry.Parse(d), Fill = b }; }
    static Brush Down(string a, string b) { return new LinearGradientBrush(K(a), K(b), 90); }

    // The desert: a far mountain with light in its cleft, and dunes. Drawn here, nothing is taken from the game.
    static UIElement Scene() {
        var c = new Canvas { Width = 760, Height = 470, ClipToBounds = true };
        c.Children.Add(new Rectangle { Width = 760, Height = 470, Fill = new LinearGradientBrush(new GradientStopCollection { new GradientStop(K("#8E3B24"), 0), new GradientStop(K("#D9743A"), .38), new GradientStop(K("#F6BE74"), .68), new GradientStop(K("#FBDCA0"), 1) }, 90) });
        var sun = new Ellipse { Width = 420, Height = 420, Fill = new RadialGradientBrush(K("#D0FFF3CF"), K("#00FFE2A8")) }; Canvas.SetLeft(sun, 370); Canvas.SetTop(sun, -40); c.Children.Add(sun);
        c.Children.Add(Shape("M 400,330 L 486,232 L 520,205 L 548,150 L 566,132 L 577,178 L 586,130 L 606,152 L 634,212 L 668,240 L 760,322 L 760,350 L 400,350 Z", Down("#B9633A", "#E9A560")));
        var ray = Shape("M 575,176 L 571,-20 L 584,-20 L 579,176 Z", Down("#30FFFFFF", "#F0FFF8DC")); ray.Effect = new BlurEffect { Radius = 9 }; c.Children.Add(ray);
        c.Children.Add(Shape("M 0,322 C 120,282 240,300 360,318 C 500,338 620,300 760,306 L 760,470 L 0,470 Z", Down("#E79B52", "#CF7436")));
        c.Children.Add(Shape("M 0,372 C 160,392 270,330 420,350 C 560,368 650,352 760,366 L 760,470 L 0,470 Z", Down("#F3B768", "#DB8340")));
        c.Children.Add(Shape("M 0,424 C 180,396 330,430 470,414 C 600,398 680,412 760,402 L 760,470 L 0,470 Z", Down("#FBD08A", "#E99C55"))); return c; }

    MainWindow() {
        Title = "JourneyTogether"; Width = 760; SizeToContent = SizeToContent.Height; ResizeMode = ResizeMode.CanMinimize; WindowStartupLocation = WindowStartupLocation.CenterScreen; FontFamily = new FontFamily("Segoe UI"); SnapsToDevicePixels = true; Background = C("#D9743A");
        var g = new Grid { Height = 470, Width = 760 }; g.Children.Add(Scene()); SizeToContent = SizeToContent.WidthAndHeight;
        var top = new StackPanel { Margin = new Thickness(38, 30, 0, 0), Width = 440, HorizontalAlignment = HorizontalAlignment.Left };
        top.Children.Add(new TextBlock { Text = "JourneyTogether", FontFamily = new FontFamily("Segoe UI Light"), FontSize = 42, Foreground = Light }); top.Children.Add(new TextBlock { Text = T.S("sub"), FontSize = 15, Foreground = Soft, Margin = new Thickness(2, 0, 0, 22) });
        var box = new StackPanel(); box.Children.Add(new TextBlock { Text = T.S("version") + " " + Core.Nice(Core.Version), FontSize = 14, FontWeight = FontWeights.SemiBold, Foreground = Light });
        var row = new DockPanel { Margin = new Thickness(0, 6, 0, 10), LastChildFill = true, MinHeight = 30 }; upd = Push(T.S("update"), 14, new Thickness(16, 5, 16, 6), C("#FFE9BE"), C("#FFFFFF")); upd.Visibility = Visibility.Collapsed; upd.Margin = new Thickness(12, 0, 0, 0); upd.Click += (s, e) => Update(); DockPanel.SetDock(upd, Dock.Right); row.Children.Add(upd); row.Children.Add(news); box.Children.Add(row); box.Children.Add(save);
        top.Children.Add(new Border { Background = C("#73431609"), CornerRadius = new CornerRadius(10), Padding = new Thickness(18, 13, 18, 14), Child = box }); g.Children.Add(top);
        var low = new StackPanel { VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(38, 0, 38, 16) };
        state.Foreground = Dark; state.FontWeight = FontWeights.SemiBold; state.TextAlignment = TextAlignment.Center; state.Margin = new Thickness(0, 0, 0, 8); low.Children.Add(state);
        open = Push(T.S("openGame"), 14, new Thickness(16, 5, 16, 6), C("#FFE9BE"), C("#FFFFFF")); open.HorizontalAlignment = HorizontalAlignment.Center; open.Margin = new Thickness(0, 0, 0, 10); open.Visibility = Visibility.Collapsed; low.Children.Add(open);
        go = Push("Launch JourneyTogether", 21, new Thickness(0, 12, 0, 14), C("#FFF6E3"), C("#FFFFFF")); go.Effect = new DropShadowEffect { BlurRadius = 18, ShadowDepth = 3, Opacity = .35, Color = K("#5A2410") }; go.Click += (s, e) => Launch(); low.Children.Add(go);
        var links = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(2, 14, 0, 0) }; links.Children.Add(Link(T.S("saves"), () => Folder(Core.Saves))); links.Children.Add(Link(T.S("logs"), () => Folder(Core.Logs))); links.Children.Add(Link("GitHub", () => Process.Start("https://github.com/" + Core.Repo))); links.Children.Add(Link(T.S("remove"), Remove)); low.Children.Add(links);
        g.Children.Add(low); Content = g; Loaded += (s, e) => Begin(); }

    void Folder(string d) { try { Directory.CreateDirectory(d); Process.Start("explorer.exe", "\"" + d + "\""); } catch (Exception e) { Fail(e); } }
    void Say(string s) { Dispatcher.Invoke(() => state.Text = s); }
    void Fail(Exception e) { WindowState = WindowState.Normal; Activate(); state.Text = e is Fault ? e.Message : Core.Why(e); }
    void Busy(bool on) { busy = on; go.IsEnabled = !on && Core.GameHere; upd.IsEnabled = !on; }
    void ShowSave(bool any) { var l = Core.LastBackup(); DateTime t; save.Text = any && l != null && DateTime.TryParseExact(Path.GetFileName(l), "yyyy-MM-dd_HH-mm-ss", null, 0, out t) ? string.Format(T.S("saved"), t.ToString("yyyy-MM-dd HH:mm")) : T.S("noSave"); }

    async void Begin() {
        Core.Tidy(); if (!Core.GameHere) { go.IsEnabled = false; state.Text = T.S("notHere"); var d = Core.FindGame(); if (d != null) { open.Visibility = Visibility.Visible; open.Click += (s, e) => Folder(d); } }
        else ShowSave(Core.Backup());
        news.Text = T.S("checking");
        try { found = await Task.Run(() => Core.Check()); bool n = found != null && found.Newer; news.Text = n ? string.Format(T.S("newer"), Core.Nice(found.Version)) : T.S("latest"); if (n) upd.Visibility = Visibility.Visible; } catch (Exception e) { Core.Log("update check: " + Core.Why(e)); news.Text = T.S("offline"); }
#if TEST
        Auto();
#endif
    }
    async void Launch() {
        if (busy) return; Busy(true); state.Text = "";
        try { var t = Task.Run(() => Core.Launch(Say)); await t; WindowState = WindowState.Minimized; await Task.Run(() => { while (Core.GameRuns) Thread.Sleep(1000); }); state.Text = ""; WindowState = WindowState.Normal; ShowSave(Core.LastBackup() != null); } catch (Exception e) { Fail(e); }
        Busy(false); }
    async void Update() {
        if (busy) return; Busy(true); state.Text = "";
        try { await Task.Run(() => Core.Update(found, Say)); One.Free(); Process.Start(Core.Exe); Application.Current.Shutdown(); return; } catch (Exception e) { Fail(e); }
        Busy(false); }
    void Remove() {
        if (busy) return; if (!Core.Installed) { state.Text = T.S("removed"); return; } if (state.Text != T.S("removeAsk")) { state.Text = T.S("removeAsk"); return; } // asked first, done at the second click
        try { Core.Remove(); state.Text = T.S("removed"); } catch (Exception e) { Fail(e); } }

#if TEST
    // JTL_DO: update or launch; JTL_SHOT: picture of the window, then the end
    async void Auto() {
        var d = Environment.GetEnvironmentVariable("JTL_DO"); if (d == "update" && upd.Visibility == Visibility.Visible) { Update(); await Task.Delay(1500); } if (d == "launch") { Launch(); await Task.Delay(1000); while (busy) await Task.Delay(200); } if (d == "remove") Core.Remove();
        await Task.Delay(400); var f = Environment.GetEnvironmentVariable("JTL_SHOT"); if (f == null) return; var v = (FrameworkElement)Content; var r = new RenderTargetBitmap((int)v.ActualWidth, (int)v.ActualHeight, 96, 96, PixelFormats.Pbgra32); r.Render(v); var p = new PngBitmapEncoder(); p.Frames.Add(BitmapFrame.Create(r)); using (var o = File.Create(f)) p.Save(o);
        File.WriteAllText(f + ".txt", news.Text + " | " + save.Text + " | " + state.Text + " | go " + go.IsEnabled); Application.Current.Shutdown(); }
#endif
    static class One { static Mutex m; public static bool Take() { bool mine; m = new Mutex(true, "Local\\JourneyTogether.launcher", out mine); return mine; } public static void Free() { m.ReleaseMutex(); m.Dispose(); } }
    public static void Run() {
        var en = System.Globalization.CultureInfo.GetCultureInfo("en-US"); System.Globalization.CultureInfo.DefaultThreadCurrentUICulture = en; Thread.CurrentThread.CurrentUICulture = en; // messages of .NET in English too
        if (!One.Take()) return; new Application().Run(new MainWindow()); }
    class Path_ : Shape { public Geometry Data; protected override Geometry DefiningGeometry { get { return Data; } } }
}
static class Program { [STAThread] static void Main() { MainWindow.Run(); } }
