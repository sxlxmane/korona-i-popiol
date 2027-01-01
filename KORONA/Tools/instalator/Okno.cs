// Instalator „Korona i popiół”: jedno okno w wyglądzie menu gry. Buduje go zbuduj.ps1.
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Windows;
using System.Windows.Automation;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Animation;
using System.Windows.Media.Effects;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

[assembly: AssemblyTitle("Korona i popiół: instalator")]
[assembly: AssemblyProduct("Korona i popiół")]
[assembly: AssemblyVersion("1.0.0.0")]
[assembly: System.Runtime.Versioning.TargetFramework(".NETFramework,Version=v4.7.2")]

static class Styl
{
	static Color K(string s) { return (Color)ColorConverter.ConvertFromString(s); }
	static Brush P(string s) { var b = new SolidColorBrush(K(s)); b.Freeze(); return b; }
	public static readonly Brush Zloto = P("#EECB7C"), Jasny = P("#F1E7D0"), Cichy = P("#BFAF95"), Czerwony = P("#F08C6A"), Najechany = P("#FFF3CE");
	static readonly Uri Baza = new Uri("pack://application:,,,/");
	public static readonly FontFamily Tytulowa = new FontFamily(Baza, "./fonty/#Alegreya SC"), Tekstowa = new FontFamily(Baza, "./fonty/#Crimson Text");
	static readonly Dictionary<string, BitmapSource> Obrazy = new Dictionary<string, BitmapSource>();

	public static BitmapSource Obraz(string n)
	{
		BitmapSource b;
		if (Obrazy.TryGetValue(n, out b)) return b;
		var i = new BitmapImage(); i.BeginInit(); i.UriSource = new Uri(Baza, "obrazy/" + n); i.CacheOption = BitmapCacheOption.OnLoad; i.CreateOptions = BitmapCreateOptions.IgnoreColorProfile; i.EndInit(); i.Freeze();
		return Obrazy[n] = i;
	}

	static readonly Effect Cien = new DropShadowEffect { BlurRadius = 3, ShadowDepth = 1.6, Direction = 270, Opacity = .85, Color = Colors.Black };
	public static TextBlock Napis(string t, double r, Brush k, bool tytul = false)
	{
		return new TextBlock { Text = t, FontSize = r, Foreground = k, FontFamily = tytul ? Tytulowa : Tekstowa, FontWeight = tytul ? FontWeights.ExtraBold : FontWeights.SemiBold, Effect = Cien, VerticalAlignment = VerticalAlignment.Center };
	}
}

/** Obrazek rozciągany jak ramki w grze: rogi zostają, środek się naciąga. */
class Ramka : Decorator
{
	string nazwa; readonly double brzeg; public bool BezSrodka;
	static readonly Dictionary<string, CroppedBitmap[]> Kawalki = new Dictionary<string, CroppedBitmap[]>();
	public Ramka(string n, double b) { nazwa = n; brzeg = b; }
	public string Nazwa { set { if (nazwa != value) { nazwa = value; InvalidateVisual(); } } }

	protected override Size MeasureOverride(Size s) { if (Child != null) { Child.Measure(s); return Child.DesiredSize; } return new Size(); }
	protected override void OnRender(DrawingContext D)
	{
		var O = Styl.Obraz(nazwa + ".png"); int b = (int)brzeg, w = O.PixelWidth, h = O.PixelHeight;
		CroppedBitmap[] C;
		if (!Kawalki.TryGetValue(nazwa + b, out C))
		{
			int m = BezSrodka ? 48 : b;      // rozciągany kawałek bez ćwieków
			int[] x = { 0, m, w - b }, y = { 0, m, h - b }, sz = { b, w - 2 * m, b }, wy = { b, h - 2 * m, b };
			C = Enumerable.Range(0, 9).Select(i => new CroppedBitmap(O, new Int32Rect(x[i % 3], y[i / 3], sz[i % 3], wy[i / 3]))).ToArray();
			Kawalki[nazwa + b] = C;
		}
		double B = Math.Min(brzeg, Math.Min(ActualWidth, ActualHeight) / 2), W = ActualWidth, H = ActualHeight;
		double[] X = { 0, B, W - B, W }, Y = { 0, B, H - B, H };
		for (int i = 0; i < 9; ++i) if (!(BezSrodka && i == 4)) D.DrawImage(C[i], new Rect(new Point(X[i % 3], Y[i / 3]), new Point(X[i % 3 + 1], Y[i / 3 + 1])));
		if (!BezSrodka) return;
		// ćwieki w rogach są szersze niż sama ramka
		for (int i = 0; i < 4; ++i)
		{
			bool p = i % 2 == 1, d = i > 1; var S = new Point(p ? W - 17.5 : 14.5, d ? H - 17.5 : 14.5);
			D.PushClip(new EllipseGeometry(S, 8, 8)); D.DrawImage(new CroppedBitmap(O, new Int32Rect(p ? w - 30 : 0, d ? h - 30 : 0, 30, 30)), new Rect(p ? W - 30 : 0, d ? H - 30 : 0, 30, 30)); D.Pop();
		}
	}
}

class Guzik : Button
{
	readonly Ramka R; readonly TextBlock T; readonly string zwykly;
	static readonly ControlTemplate Goly = (ControlTemplate)XamlReader.Parse("<ControlTemplate TargetType='Button' xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation'><ContentPresenter/></ControlTemplate>");
	public Guzik(string t, double rozmiar, bool glowny, Action a)
	{
		Template = Goly; Cursor = Cursors.Hand; FocusVisualStyle = null; zwykly = glowny ? "przycisk_wybrany" : "przycisk_normal";
		T = Styl.Napis(t, rozmiar, Styl.Jasny, true); T.HorizontalAlignment = HorizontalAlignment.Center; T.Margin = new Thickness(18, 0, 18, 3);
		Content = R = new Ramka(zwykly, 22) { Child = T };
		Click += delegate { a(); };
		IsEnabledChanged += delegate { Odswiez(); }; GotKeyboardFocus += delegate { Odswiez(); }; LostKeyboardFocus += delegate { Odswiez(); };
		Podpis = t;
	}
	public string Podpis { set { T.Text = value; AutomationProperties.SetName(this, value); } }
	void Odswiez()
	{
		bool n = IsMouseOver || (IsKeyboardFocused && InputManager.Current.MostRecentInputDevice is KeyboardDevice);
		R.Nazwa = !IsEnabled ? "przycisk_martwy" : IsPressed ? "przycisk_wcisniety" : n ? "przycisk_hover" : zwykly;
		T.Foreground = !IsEnabled ? Styl.Cichy : n ? Styl.Najechany : Styl.Jasny;
	}
	protected override void OnMouseEnter(MouseEventArgs e) { base.OnMouseEnter(e); Odswiez(); }
	protected override void OnMouseLeave(MouseEventArgs e) { base.OnMouseLeave(e); Odswiez(); }
	protected override void OnIsPressedChanged(DependencyPropertyChangedEventArgs e) { base.OnIsPressedChanged(e); Odswiez(); }

	public static Button Okragly(UIElement srodek, string nazwa, Action a)
	{
		var G = new Button { Template = Goly, Cursor = Cursors.Hand, FocusVisualStyle = null, Width = 36, Height = 36, Content = srodek, Opacity = .85, Focusable = false };
		G.MouseEnter += delegate { G.Opacity = 1; }; G.MouseLeave += delegate { G.Opacity = .85; }; G.Click += delegate { a(); };
		AutomationProperties.SetName(G, nazwa);
		return G;
	}
}

/** Złoty pasek postępu z gry. */
class Pasek : Grid
{
	readonly Ramka Pelny = new Ramka("tor_pelny", 7) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(5, 5, 5, 5) };
	double ile;
	public Pasek() { Height = 26; Children.Add(new Ramka("tor", 11)); Children.Add(Pelny); SizeChanged += delegate { Ile = ile; }; }
	public double Ile { set { ile = Math.Max(0, Math.Min(1, value)); Pelny.Visibility = ile > 0 ? Visibility.Visible : Visibility.Hidden; Pelny.Width = Math.Max(16, (ActualWidth - 10) * ile); } }
}

class Okno : Window
{
	enum Stan { Laczy, BezSieci, Gotowy, Instaluje, Koniec }
	const string Strona = "https://github.com/sxlxmane/korona-i-popiol/releases/", Folder = "KoronaIPopiol", Znacznik = "instalacja.niepelna";
	static readonly Dictionary<string, string> Arg = new Dictionary<string, string>();

	readonly Grid Dol = new Grid(), Wybor = new Grid(), Postep = new Grid();
	readonly TextBlock Info = Styl.Napis("", 18, Styl.Cichy), Uwaga = Styl.Napis("", 17, Styl.Cichy), Procent = Styl.Napis("0%", 40, Styl.Zloto, true), Szybkosc = Styl.Napis("", 20, Styl.Jasny), Ile = Styl.Napis("", 17, Styl.Cichy);
	readonly TextBox Gdzie = new TextBox(); readonly Pasek Tor = new Pasek(); readonly Guzik Glowny, Boczny, Przerwij;
	readonly Button Skrot; readonly Image Ptaszek = new Image { Source = Styl.Obraz("galka.png"), Width = 17, Height = 17 };
	readonly string Zrodlo = Strona; readonly DispatcherTimer Zegar = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(200) };
	readonly Queue<KeyValuePair<double, long>> Probki = new Queue<KeyValuePair<double, long>>(); readonly Stopwatch Czas = Stopwatch.StartNew();
	Stan stan; Wydanie W; Pobieranie P; string Cel; bool bSkrot = true, bZamknijPo, bPewny;

	[STAThread]
	static void Main(string[] A)
	{
		ServicePointManager.DefaultConnectionLimit = 16; ServicePointManager.Expect100Continue = false;
		ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12;
		foreach (var a in A) { int i = a.IndexOf('='); if (a.StartsWith("/")) Arg[i < 0 ? a.Substring(1) : a.Substring(1, i - 1)] = i < 0 ? "" : a.Substring(i + 1); }
		bool pierwszy;
		using (new Mutex(true, "KoronaIPopiolInstalator", out pierwszy))
		{
			var App = new Application();
			if (!pierwszy) { MessageBox.Show("Instalator jest już otwarty.", "Korona i popiół"); return; }
			App.Run(new Okno());
		}
	}

	Okno()
	{
		Title = "Korona i popiół: instalator"; Width = 960; Height = 640; WindowStyle = WindowStyle.None; ResizeMode = ResizeMode.CanMinimize; AllowsTransparency = true; Background = Brushes.Transparent;
		WindowStartupLocation = WindowStartupLocation.CenterScreen; Icon = BitmapFrame.Create(new Uri("pack://application:,,,/obrazy/ikona.ico")); UseLayoutRounding = true;
		string z; if (Arg.TryGetValue("zrodlo", out z)) Zrodlo = z;      // próba na własnym komputerze
		// na małych ekranach całe okno się zmniejsza
		double s = Math.Min(1, Math.Min(SystemParameters.WorkArea.Width / 980, SystemParameters.WorkArea.Height / 660));
		Width *= s; Height *= s;

		var R = new Grid { Width = 960, Height = 640 };
		Content = new Viewbox { Child = R };
		var Tlo = new Border { Margin = new Thickness(5), CornerRadius = new CornerRadius(12), Background = new ImageBrush(Styl.Obraz("tlo.jpg")) { Stretch = Stretch.UniformToFill } };
		R.Children.Add(Tlo);
		R.Children.Add(Cieniuj(new LinearGradientBrush(Color.FromArgb(150, 16, 9, 4), Color.FromArgb(0, 16, 9, 4), new Point(0, 0), new Point(.62, 0))));
		R.Children.Add(Cieniuj(new LinearGradientBrush(new GradientStopCollection { new GradientStop(Color.FromArgb(0, 16, 9, 4), .38), new GradientStop(Color.FromArgb(225, 16, 9, 4), .66), new GradientStop(Color.FromArgb(245, 12, 7, 3), 1) }, new Point(0, 0), new Point(0, 1))));
		R.Children.Add(Iskry());
		R.Children.Add(new Ramka("panel", 18) { BezSrodka = true, IsHitTestVisible = false });

		var Tytul = new StackPanel { HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(44, 40, 0, 0), Width = 430 };
		Tytul.Children.Add(new Image { Source = Styl.Obraz("herb.png"), Height = 158 });
		Tytul.Children.Add(new Image { Source = Styl.Obraz("tytul.png"), Width = 430, Margin = new Thickness(0, 2, 0, 0) });
		var Haslo = Styl.Napis("Z popiołów wznieś królestwo", 22, Styl.Jasny); Haslo.HorizontalAlignment = HorizontalAlignment.Center; Haslo.Margin = new Thickness(0, -4, 0, 0); Tytul.Children.Add(Haslo);
		R.Children.Add(Tytul);

		var Rogi = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(0, 24, 24, 0) };
		var Kreska = new Grid(); Kreska.Children.Add(new Image { Source = Styl.Obraz("medalion.png") }); Kreska.Children.Add(new Border { Width = 13, Height = 3, CornerRadius = new CornerRadius(1), Background = Styl.Zloto });
		var Mini = Guzik.Okragly(Kreska, "Zwiń", delegate { WindowState = WindowState.Minimized; }); Mini.Margin = new Thickness(0, 0, 8, 0);
		Rogi.Children.Add(Mini); Rogi.Children.Add(Guzik.Okragly(new Image { Source = Styl.Obraz("med_zamknij.png") }, "Zamknij", Close));
		R.Children.Add(Rogi);

		Dol.Margin = new Thickness(44, 0, 44, 36); Dol.VerticalAlignment = VerticalAlignment.Bottom; Dol.Height = 226;
		Wiersze(Dol, 34, 64, 14, 68, 46);
		Info.Margin = new Thickness(4, 0, 0, 0); Wstaw(Dol, Info, 0);

		Kolumny(Wybor, 1, 12, -200); Wstaw(Dol, Wybor, 1);
		Gdzie.Background = Brushes.Transparent; Gdzie.BorderThickness = new Thickness(0); Gdzie.Foreground = Styl.Jasny; Gdzie.CaretBrush = Styl.Zloto; Gdzie.SelectionBrush = Styl.Zloto; Gdzie.FontFamily = Styl.Tekstowa; Gdzie.FontWeight = FontWeights.Bold; Gdzie.FontSize = 21; Gdzie.VerticalContentAlignment = VerticalAlignment.Center; Gdzie.Margin = new Thickness(16, 0, 16, 2); Gdzie.MaxLength = 200;
		AutomationProperties.SetName(Gdzie, "Folder gry"); Gdzie.TextChanged += delegate { if (stan == Stan.Gotowy) Opisz(); };
		Wybor.Children.Add(new Ramka("pole", 12) { Child = Gdzie, Margin = new Thickness(0, 4, 0, 4) });
		var Zmien = new Guzik("Zmień folder", 21, false, WybierzFolder) { Margin = new Thickness(0, 2, 0, 2) }; Grid.SetColumn(Zmien, 2); Wybor.Children.Add(Zmien);

		Kolumny(Postep, -150, 0, 1); Wstaw(Dol, Postep, 0); Grid.SetRowSpan(Postep, 2);
		Procent.VerticalAlignment = VerticalAlignment.Top; Procent.Margin = new Thickness(2, 2, 0, 0); Postep.Children.Add(Procent);
		var Obok = new StackPanel { Margin = new Thickness(0, 2, 2, 0) }; Grid.SetColumn(Obok, 2); Szybkosc.HorizontalAlignment = Ile.HorizontalAlignment = HorizontalAlignment.Right; Obok.Children.Add(Szybkosc); Obok.Children.Add(Ile); Postep.Children.Add(Obok);
		Tor.VerticalAlignment = VerticalAlignment.Bottom; Grid.SetColumnSpan(Tor, 3); Tor.Margin = new Thickness(0, 0, 0, 4); Postep.Children.Add(Tor);

		var Guziki = new Grid(); Kolumny(Guziki, 1, 0, 0); Wstaw(Dol, Guziki, 3);
		Glowny = new Guzik("Zainstaluj", 30, true, Dalej) { IsDefault = true }; Guziki.Children.Add(Glowny);
		Boczny = new Guzik("Otwórz folder", 21, false, delegate { Process.Start("explorer.exe", "\"" + Cel + "\""); }) { Width = 200, Margin = new Thickness(12, 0, 0, 0) }; Grid.SetColumn(Boczny, 2); Guziki.Children.Add(Boczny);
		Przerwij = new Guzik("Przerwij", 24, false, ZapytajPrzerwij); Grid.SetColumnSpan(Przerwij, 3); Guziki.Children.Add(Przerwij);

		var Stopka = new Grid { Margin = new Thickness(4, 10, 4, 0) }; Kolumny(Stopka, 1, 12, 0); Wstaw(Dol, Stopka, 4);
		Uwaga.TextTrimming = TextTrimming.CharacterEllipsis; Stopka.Children.Add(Uwaga);
		var Pole = new Grid { Width = 26, Height = 26 }; Pole.Children.Add(new Ramka("pole", 9)); Pole.Children.Add(Ptaszek);
		var Rzad = new StackPanel { Orientation = Orientation.Horizontal, Background = Brushes.Transparent }; Rzad.Children.Add(Pole); var Na = Styl.Napis("Skrót na pulpicie", 18, Styl.Jasny); Na.Margin = new Thickness(9, 0, 0, 0); Rzad.Children.Add(Na);
		Skrot = Guzik.Okragly(Rzad, "Skrót na pulpicie", delegate { bSkrot = !bSkrot; Ptaszek.Visibility = bSkrot ? Visibility.Visible : Visibility.Hidden; }); Skrot.Width = double.NaN; Skrot.Height = double.NaN; Grid.SetColumn(Skrot, 2); Stopka.Children.Add(Skrot);
		R.Children.Add(Dol);

		MouseLeftButtonDown += delegate(object o, MouseButtonEventArgs e) { if (e.ButtonState == MouseButtonState.Pressed) DragMove(); };
		Zegar.Tick += delegate { Takt(); };
		string c; Gdzie.Text = Arg.TryGetValue("cel", out c) ? c : Domyslny();
		Loaded += delegate { Polacz(); };
	}

	static UIElement Cieniuj(Brush b) { return new Border { Margin = new Thickness(5), CornerRadius = new CornerRadius(12), Background = b, IsHitTestVisible = false }; }
	static void Wiersze(Grid g, params double[] h) { foreach (var x in h) g.RowDefinitions.Add(new RowDefinition { Height = new GridLength(x) }); }
	static void Kolumny(Grid g, params double[] w) { foreach (var x in w) g.ColumnDefinitions.Add(new ColumnDefinition { Width = x == 1 ? new GridLength(1, GridUnitType.Star) : x == 0 ? GridLength.Auto : new GridLength(Math.Abs(x)) }); }
	static void Wstaw(Grid g, UIElement e, int r) { Grid.SetRow(e, r); g.Children.Add(e); }

	static UIElement Iskry()
	{
		var C = new Canvas { ClipToBounds = true, IsHitTestVisible = false, Margin = new Thickness(8) }; var L = new Random(7);
		for (int i = 0; i < 14; ++i)
		{
			double r = 7 + L.NextDouble() * 9, t = 7 + L.NextDouble() * 8, x = L.NextDouble() * 930;
			var I = new Image { Source = Styl.Obraz("iskra.png"), Width = r, Opacity = 0 }; C.Children.Add(I);
			var od = TimeSpan.FromSeconds(-L.NextDouble() * t); var d = new Duration(TimeSpan.FromSeconds(t));
			I.BeginAnimation(Canvas.TopProperty, new DoubleAnimation(630, 120 + L.NextDouble() * 200, d) { BeginTime = od, RepeatBehavior = RepeatBehavior.Forever });
			I.BeginAnimation(Canvas.LeftProperty, new DoubleAnimation(x, x + 60 + L.NextDouble() * 90, d) { BeginTime = od, RepeatBehavior = RepeatBehavior.Forever });
			var O = new DoubleAnimationUsingKeyFrames { Duration = d, BeginTime = od, RepeatBehavior = RepeatBehavior.Forever };
			foreach (var k in new[] { new[] { 0, 0.0 }, new[] { .2, .9 }, new[] { .6, .7 }, new[] { 1, 0.0 } }) O.KeyFrames.Add(new LinearDoubleKeyFrame(k[1], KeyTime.FromPercent(k[0])));
			I.BeginAnimation(OpacityProperty, O);
		}
		return C;
	}

	static string GB(long b) { return (b / 1e9).ToString("0.0", System.Globalization.CultureInfo.GetCultureInfo("pl-PL")) + " GB"; }
	static void WTle(Action a) { new Thread(() => a()) { IsBackground = true }.Start(); }
	void NaOknie(Action a) { Dispatcher.BeginInvoke(a); }

	void Ustaw(Stan s, string uwaga = "", bool zle = false)
	{
		stan = s; bPewny = false;
		bool p = s == Stan.Instaluje;
		Wybor.Visibility = s == Stan.Koniec || p ? Visibility.Hidden : Visibility.Visible; Info.Visibility = p ? Visibility.Hidden : Visibility.Visible; Postep.Visibility = Przerwij.Visibility = p ? Visibility.Visible : Visibility.Hidden;
		Glowny.Visibility = p ? Visibility.Hidden : Visibility.Visible; Boczny.Visibility = s == Stan.Koniec ? Visibility.Visible : Visibility.Collapsed;
		Skrot.Visibility = s == Stan.Koniec ? Visibility.Hidden : Visibility.Visible;
		Glowny.IsEnabled = s != Stan.Laczy; Glowny.Podpis = s == Stan.Laczy ? "Łączę się…" : s == Stan.BezSieci ? "Spróbuj ponownie" : s == Stan.Koniec ? "Graj" : "Zainstaluj";
		Przerwij.Podpis = "Przerwij"; Powiedz(uwaga, zle);
		Info.FontFamily = s == Stan.Koniec ? Styl.Tytulowa : Styl.Tekstowa; Info.FontSize = s == Stan.Koniec ? 34 : 18; Info.Foreground = s == Stan.Koniec ? Styl.Zloto : Styl.Cichy; Grid.SetRowSpan(Info, s == Stan.Koniec ? 2 : 1);
		if (s == Stan.Laczy || s == Stan.BezSieci) Info.Text = "Gra pobiera się z GitHuba"; else if (s == Stan.Koniec) Info.Text = "Gotowe. Królestwo czeka!"; else if (s == Stan.Gotowy) { Opisz(); if (uwaga != "") Powiedz(uwaga, zle); }
		Zanotuj(s + " " + uwaga);
	}
	void Powiedz(string t, bool zle) { Uwaga.Text = t; Uwaga.ToolTip = t == "" ? null : t; Uwaga.Foreground = zle ? Styl.Czerwony : Styl.Cichy; }

	void Polacz()
	{
		Ustaw(Stan.Laczy);
		WTle(() =>
		{
			Wydanie w = null; string zle = null;
			try { w = Pobieranie.Najnowsze(Zrodlo); }
			catch (WebException e) { zle = e.Response == null ? "Brak połączenia z internetem." : "GitHub nie odpowiada. Spróbuj za chwilę."; }
			catch { zle = "Nie rozumiem odpowiedzi serwera. Spróbuj za chwilę."; }
			NaOknie(() =>
			{
				if (w == null) { Ustaw(Stan.BezSieci, zle, true); return; }
				W = w; Ustaw(Stan.Gotowy);
				if (Arg.ContainsKey("start")) Dalej();
			});
		});
	}

	static string Domyslny()
	{
		try
		{
			var D = DriveInfo.GetDrives().Where(d => d.DriveType == DriveType.Fixed && d.IsReady).ToList(); var S = Path.GetPathRoot(Environment.SystemDirectory);
			var byl = D.Select(d => Path.Combine(d.Name, "Gry", Folder)).FirstOrDefault(f => JestGra(f) || File.Exists(Path.Combine(f, Znacznik))); if (byl != null) return byl;
			var N = D.FirstOrDefault(d => d.Name == S && d.AvailableFreeSpace > 25e9) ?? D.OrderByDescending(d => d.AvailableFreeSpace).First();
			return Path.Combine(N.Name, "Gry", Folder);
		}
		catch { return @"C:\Gry\" + Folder; }
	}
	static bool JestGra(string f) { return File.Exists(Path.Combine(f, "KORONA.exe")) && Directory.Exists(Path.Combine(f, @"KORONA\Content")); }

	void Opisz()
	{
		if (W == null) return;
		string f = Gdzie.Text.Trim(); bool jest = false, czesc = false;
		try { f = Path.GetFullPath(f); jest = JestGra(f); czesc = File.Exists(Path.Combine(f, Znacznik)); } catch { }
		Info.Text = string.Format("Wersja {0}   ·   do pobrania {1}   ·   potrzeba {2} miejsca", W.Wersja, GB(W.Razem), GB(W.Razem + 200000000));
		Glowny.Podpis = czesc ? "Dokończ instalację" : jest ? "Sprawdź i zaktualizuj" : "Zainstaluj";
		Powiedz(czesc ? "Pobieranie ruszy od miejsca, w którym stanęło." : jest ? "Gra już tu jest. Pobiorę tylko to, co się różni." : "", false);
	}

	void WybierzFolder()
	{
		string f = WyborFolderu.Pokaz(this, Gdzie.Text);
		if (f != null) Gdzie.Text = f.TrimEnd('\\').EndsWith(Folder, StringComparison.OrdinalIgnoreCase) || JestGra(f) ? f : Path.Combine(f, Folder);
	}

	void Dalej()
	{
		if (stan == Stan.BezSieci) { Polacz(); return; }
		if (stan == Stan.Koniec) { try { Process.Start(new ProcessStartInfo(Path.Combine(Cel, "KORONA.exe")) { WorkingDirectory = Cel }); Close(); } catch { Powiedz("Nie mogę uruchomić gry. Spróbuj ze skrótu na pulpicie.", true); } return; }
		if (stan != Stan.Gotowy) return;
		string f, zle = Przygotuj(Gdzie.Text.Trim(), out f);
		if (zle != null) { Powiedz(zle, true); Zanotuj("odmowa: " + zle); return; }
		Gdzie.Text = Cel = f; P = new Pobieranie(Zrodlo, W, f);
		Probki.Clear(); Tor.Ile = 0; Procent.Text = "0%"; Szybkosc.Text = "Sprawdzam folder…"; Ile.Text = f; Ustaw(Stan.Instaluje); Zegar.Start();
		var p = P;
		WTle(() =>
		{
			bool ok = false; string klopot = null;
			try { ok = p.Wykonaj(); if (ok) File.Delete(Path.Combine(f, Znacznik)); }
			catch (Klopot e) { klopot = e.Message; } catch (Exception e) { klopot = "Coś poszło nie tak: " + e.Message; }
			NaOknie(() => Skonczone(ok, klopot));
		});
	}

	// sprawdza folder i zakłada go; zwraca powód odmowy albo null
	string Przygotuj(string t, out string f)
	{
		f = null;
		try
		{
			if (t.Length < 3 || t[1] != ':' || t[2] != '\\') return "Podaj pełny folder, na przykład D:\\Gry\\" + Folder + ".";
			f = Path.GetFullPath(t).TrimEnd('\\'); if (f.Length == 2) f += "\\";
			bool nasz = JestGra(f) || File.Exists(Path.Combine(f, Znacznik));
			if (!nasz && Directory.Exists(f) && Directory.EnumerateFileSystemEntries(f).Any()) { f = Path.Combine(f, Folder); nasz = JestGra(f) || File.Exists(Path.Combine(f, Znacznik)); if (!nasz && Directory.Exists(f) && Directory.EnumerateFileSystemEntries(f).Any()) return "W tym folderze są już inne pliki. Wybierz pusty."; }
			if (f.Length > 120) return "Ta ścieżka jest za długa. Wybierz folder bliżej początku dysku.";
			var D = new DriveInfo(f.Substring(0, 1)); if (!D.IsReady) return "Tego dysku nie ma albo nie jest gotowy.";
			long jest = 0; if (nasz) { string g = f; jest = W.Pliki.Sum(p => { var i = new FileInfo(Path.Combine(g, p.Nazwa.Replace('/', '\\'))); return i.Exists ? i.Length : 0; }); }
			long brak = W.Razem - jest + 200000000 - D.AvailableFreeSpace; if (brak > 0) return "Na dysku " + D.Name + " brakuje " + GB(Math.Max(brak, 100000000)) + " miejsca.";
			Directory.CreateDirectory(f); File.WriteAllText(Path.Combine(f, Znacznik), "Instalacja przerwana. Uruchom instalator ponownie.");
			return null;
		}
		catch (UnauthorizedAccessException) { return "Windows nie pozwala zapisywać w tym folderze. Wybierz inny."; }
		catch { return "Nie mogę użyć tego folderu. Wybierz inny."; }
	}

	void Takt()
	{
		if (stan != Stan.Instaluje) { Zegar.Stop(); return; }
		string lg; if (Arg.TryGetValue("proba", out lg) && ++takty % 5 == 0) File.AppendAllText(Path.Combine(lg, "postep.txt"), Czas.Elapsed.TotalSeconds.ToString("0.0") + (P.Sprawdza ? " sprawdza " + P.Sprawdzono : " " + P.Pobrano + "/" + P.DoPobrania) + "\r\n");
		if (P.Sprawdza) { double q = P.Sprawdzono; if (q > .01) Szybkosc.Text = "Sprawdzam folder… " + (int)(q * 100) + "%"; return; }
		long b = P.Pobrano, r = Math.Max(1, P.DoPobrania); double t = Czas.Elapsed.TotalSeconds;
		Probki.Enqueue(new KeyValuePair<double, long>(t, b)); while (Probki.Count > 2 && t - Probki.Peek().Key > 4) Probki.Dequeue();
		double v = Math.Max(0, (b - Probki.Peek().Value) / Math.Max(.3, t - Probki.Peek().Key)), c = Math.Min(1, (double)b / r);
		Tor.Ile = c; Procent.Text = (int)(c * 100) + "%"; Ile.Text = "pobrano " + GB(b) + " z " + GB(r);
		double zost = v > 50000 ? (r - b) / v : -1;
		Szybkosc.Text = v < 50000 ? "czekam na serwer…" : (v / 1e6).ToString(v < 1e7 ? "0.0" : "0", System.Globalization.CultureInfo.GetCultureInfo("pl-PL")) + " MB/s   ·   " + (zost < 60 ? "mniej niż minuta" : "zostało ok. " + Math.Ceiling(zost / 60) + " min");
		if (c > .3 && !bPol) { bPol = true; Zanotuj("polowa " + Szybkosc.Text + " " + Ile.Text); }
	}
	bool bPol; int takty;

	void ZapytajPrzerwij()
	{
		if (!bPewny) { bPewny = true; Przerwij.Podpis = "Na pewno przerwać?"; Powiedz("To, co już pobrane, zostanie. Dokończysz później.", false); return; }
		Przerwij.Podpis = "Przerywam…"; P.Przerwij();
	}

	void Skonczone(bool ok, string klopot)
	{
		Zegar.Stop();
		if (bZamknijPo) { Close(); return; }
		if (!ok) { Ustaw(Stan.Gotowy, klopot ?? "Przerwane. Możesz dokończyć, kiedy chcesz.", klopot != null); return; }
		string uw = "Następne wersje gra pobierze sama.";
		if (bSkrot) try { Skroty.Zrob(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), "Korona i popiół.lnk"), Path.Combine(Cel, "KORONA.exe"), Cel); uw = "Skrót jest na pulpicie. " + uw; } catch { uw = "Nie udało się zrobić skrótu. " + uw; }
		Ustaw(Stan.Koniec, uw);
		if (WindowState == WindowState.Minimized) WindowState = WindowState.Normal;
	}

	protected override void OnClosing(CancelEventArgs e)
	{
		base.OnClosing(e);
		if (stan != Stan.Instaluje || bZamknijPo) return;
		e.Cancel = true;
		if (!bPewny) { ZapytajPrzerwij(); return; }
		bZamknijPo = true; Przerwij.Podpis = "Przerywam…"; P.Przerwij();
	}

	// próby: /proba=folder zapisuje zdjęcie okna i dziennik przy każdej zmianie
	int nr;
	void Zanotuj(string t)
	{
		string f; if (!Arg.TryGetValue("proba", out f)) return;
		File.AppendAllText(Path.Combine(f, "dziennik.txt"), Czas.Elapsed.TotalSeconds.ToString("0.0") + " " + t + "\r\n");
		Dispatcher.BeginInvoke(DispatcherPriority.ContextIdle, new Action(() =>
		{
			var w = (UIElement)((Viewbox)Content).Child; var b = new RenderTargetBitmap(1440, 960, 144, 144, PixelFormats.Pbgra32); b.Render(w);
			var E = new PngBitmapEncoder(); E.Frames.Add(BitmapFrame.Create(b)); using (var s = File.Create(Path.Combine(f, "okno" + nr++ + ".png"))) E.Save(s);
		}));
	}
}

/** Zwykłe okno Windows do wyboru folderu. */
static class WyborFolderu
{
	[ComImport, Guid("DC1C5A9C-E88A-4dde-A5A1-60F82A20AEF7")] class Dialog { }
	[ComImport, Guid("42f85136-db7e-439c-85f1-e4075d135fc8"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
	interface IFileDialog
	{
		[PreserveSig] int Show(IntPtr w);
		void SetFileTypes(uint n, IntPtr t); void SetFileTypeIndex(uint i); void GetFileTypeIndex(out uint i); void Advise(IntPtr e, out uint c); void Unadvise(uint c);
		void SetOptions(uint o); void GetOptions(out uint o); void SetDefaultFolder(IShellItem i); void SetFolder(IShellItem i); void GetFolder(out IShellItem i); void GetCurrentSelection(out IShellItem i);
		void SetFileName([MarshalAs(UnmanagedType.LPWStr)] string n); void GetFileName([MarshalAs(UnmanagedType.LPWStr)] out string n);
		void SetTitle([MarshalAs(UnmanagedType.LPWStr)] string t); void SetOkButtonLabel([MarshalAs(UnmanagedType.LPWStr)] string t); void SetFileNameLabel([MarshalAs(UnmanagedType.LPWStr)] string t);
		void GetResult(out IShellItem i);
	}
	[ComImport, Guid("43826D1E-E718-42EE-BC55-A1E261C37BFE"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
	interface IShellItem { void BindToHandler(IntPtr c, ref Guid b, ref Guid r, out IntPtr p); void GetParent(out IShellItem i); void GetDisplayName(uint t, [MarshalAs(UnmanagedType.LPWStr)] out string n); }
	[DllImport("shell32.dll", CharSet = CharSet.Unicode, PreserveSig = false)] static extern void SHCreateItemFromParsingName(string n, IntPtr c, ref Guid r, out IShellItem i);

	public static string Pokaz(Window w, string skad)
	{
		var D = (IFileDialog)new Dialog(); uint o; D.GetOptions(out o); D.SetOptions(o | 0x20 | 0x40);      // foldery, tylko z dysku
		D.SetTitle("Gdzie zainstalować grę?"); D.SetOkButtonLabel("Wybierz");
		try { string f = skad; while (f != null && !Directory.Exists(f)) f = Path.GetDirectoryName(f); if (f != null) { var g = typeof(IShellItem).GUID; IShellItem i; SHCreateItemFromParsingName(f, IntPtr.Zero, ref g, out i); D.SetFolder(i); } } catch { }
		if (D.Show(new System.Windows.Interop.WindowInteropHelper(w).Handle) != 0) return null;
		IShellItem R; string n; D.GetResult(out R); R.GetDisplayName(0x80058000, out n); return n;
	}
}

static class Skroty
{
	[ComImport, Guid("00021401-0000-0000-C000-000000000046")] class Lacze { }
	[ComImport, Guid("000214F9-0000-0000-C000-000000000046"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
	interface IShellLinkW
	{
		void GetPath(IntPtr f, int n, IntPtr d, uint k); void GetIDList(out IntPtr p); void SetIDList(IntPtr p); void GetDescription(IntPtr n, int c); void SetDescription([MarshalAs(UnmanagedType.LPWStr)] string n);
		void GetWorkingDirectory(IntPtr d, int c); void SetWorkingDirectory([MarshalAs(UnmanagedType.LPWStr)] string d); void GetArguments(IntPtr a, int c); void SetArguments([MarshalAs(UnmanagedType.LPWStr)] string a);
		void GetHotkey(out short h); void SetHotkey(short h); void GetShowCmd(out int s); void SetShowCmd(int s); void GetIconLocation(IntPtr p, int c, out int i); void SetIconLocation([MarshalAs(UnmanagedType.LPWStr)] string p, int i);
		void SetRelativePath([MarshalAs(UnmanagedType.LPWStr)] string p, uint r); void Resolve(IntPtr w, uint f); void SetPath([MarshalAs(UnmanagedType.LPWStr)] string f);
	}
	public static void Zrob(string lnk, string cel, string folder)
	{
		var L = (IShellLinkW)new Lacze(); L.SetPath(cel); L.SetWorkingDirectory(folder); L.SetIconLocation(cel, 0); L.SetDescription("Korona i popiół");
		((System.Runtime.InteropServices.ComTypes.IPersistFile)L).Save(lnk, true);
	}
}
