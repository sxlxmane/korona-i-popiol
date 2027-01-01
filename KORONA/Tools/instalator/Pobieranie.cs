// Pobieranie gry z wydania na GitHubie: te same bloki 4 MB co w aktualizacji w grze (KoronaAktualizacja.cpp).
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

class Plik { public string Nazwa; public long Rozmiar, Poczatek; public string[] Skroty; }

class Wydanie
{
	public string Wersja; public long Blok, Paczka, Razem; public List<Plik> Pliki = new List<Plik>();

	static bool DobraNazwa(string n)
	{
		if (string.IsNullOrEmpty(n) || n.IndexOfAny(new[] { '\\', ':', '*', '?', '"', '<', '>', '|' }) >= 0) return false;
		return n.Split('/').All(c => c != "" && !c.EndsWith(".") && !c.EndsWith(" "));      // „.” i „..” też kończą się kropką
	}

	public static Wydanie Wczytaj(string json)
	{
		var O = (Dictionary<string, object>)new JavaScriptSerializer { MaxJsonLength = 64 << 20 }.DeserializeObject(json);
		var W = new Wydanie { Wersja = (string)O["wersja"], Blok = Convert.ToInt64(O["blok"]), Paczka = Convert.ToInt64(O["paczka"]) };
		if (W.Blok < 65536 || W.Blok > (64 << 20) || W.Paczka < W.Blok || W.Paczka % W.Blok != 0) throw new InvalidDataException();
		if (W.Wersja.Length == 0 || W.Wersja.Any(z => !(z >= '0' && z <= '9') && z != '.')) throw new InvalidDataException();      // wersja trafia do adresu
		long gdzie = 0;
		foreach (Dictionary<string, object> P in (object[])O["pliki"])
		{
			var F = new Plik { Nazwa = (string)P["n"], Rozmiar = Convert.ToInt64(P["s"]), Skroty = ((object[])P["h"]).Cast<string>().ToArray(), Poczatek = gdzie };
			if (!DobraNazwa(F.Nazwa) || F.Rozmiar < 0 || F.Skroty.Length != (F.Rozmiar + W.Blok - 1) / W.Blok) throw new InvalidDataException();
			gdzie += F.Skroty.Length * W.Blok; W.Razem += F.Rozmiar; W.Pliki.Add(F);
		}
		if (!W.Pliki.Any(p => p.Nazwa == "KORONA.exe")) throw new InvalidDataException();
		return W;
	}
}

class Klopot : Exception { public Klopot(string t) : base(t) { } }

class Pobieranie
{
	const string Startowy = "KORONA.exe";
	struct Blok { public Plik P; public int Nr; }
	class Ciag { public List<Blok> Bloki = new List<Blok>(); public int Prob; }

	const int Watkow = 6, BlokowNaraz = 16, NajwiecejProb = 6;
	const long NajwiekszaPrzerwa = 1 << 20;      // dopełnienie między plikami, które taniej pobrać niż pytać serwer osobno
	readonly string Zrodlo, Cel; readonly Wydanie W;
	readonly LinkedList<Ciag> Kolejka = new LinkedList<Ciag>();
	readonly HashSet<HttpWebRequest> Czynne = new HashSet<HttpWebRequest>();
	int WToku; long pobrano, sprawdzono; volatile bool stop; volatile string powod;
	public long DoPobrania; public volatile bool Sprawdza = true;
	public long Pobrano { get { return Interlocked.Read(ref pobrano); } }
	public double Sprawdzono { get { return W.Razem > 0 ? (double)Interlocked.Read(ref sprawdzono) / W.Razem : 0; } }

	public Pobieranie(string zrodlo, Wydanie w, string cel) { Zrodlo = zrodlo; W = w; Cel = cel; }

	public static HttpWebRequest Zapytaj(string adres)
	{
		var R = (HttpWebRequest)WebRequest.Create(adres);
		R.UserAgent = "KoronaIPopiol-Instalator"; R.Timeout = 30000; R.ReadWriteTimeout = 30000; R.AllowAutoRedirect = true;
		return R;
	}

	public static Wydanie Najnowsze(string zrodlo)
	{
		using (var O = Zapytaj(zrodlo + "latest/download/manifest.json").GetResponse())
		using (var C = new StreamReader(O.GetResponseStream(), System.Text.Encoding.UTF8)) return Wydanie.Wczytaj(C.ReadToEnd());
	}

	public void Przerwij() { stop = true; lock (Kolejka) { Kolejka.Clear(); foreach (var R in Czynne) { var r = R; ThreadPool.QueueUserWorkItem(_ => { try { r.Abort(); } catch { } }); } Monitor.PulseAll(Kolejka); } }

	string Sciezka(Plik p) { return Path.Combine(Cel, p.Nazwa.Replace('/', '\\')); }
	long Dlugosc(Blok b) { return Math.Min(W.Blok, b.P.Rozmiar - b.Nr * W.Blok); }
	static string Skrot(SHA1 h, byte[] b, int n) { return BitConverter.ToString(h.ComputeHash(b, 0, n)).Replace("-", "").ToLowerInvariant(); }

	// bez tego Windows przed każdym zapisem dalej w pliku wypełnia całą przerwę zerami, czyli pisze grę dwa razy
	[DllImport("kernel32.dll", SetLastError = true)] static extern bool DeviceIoControl(Microsoft.Win32.SafeHandles.SafeFileHandle h, uint kod, byte[] we, int ileWe, IntPtr wy, int ileWy, out int zwr, IntPtr o);
	static void Rzadki(FileStream F, bool tak) { int z; DeviceIoControl(F.SafeFileHandle, 0x900C4, new[] { (byte)(tak ? 1 : 0) }, 1, IntPtr.Zero, 0, out z, IntPtr.Zero); }

	static Klopot Dysk(Exception e)
	{
		int k = e.HResult & 0xFFFF;
		if (k == 112 || k == 39) return new Klopot("Zabrakło miejsca na dysku. Zwolnij je i spróbuj ponownie.");
		if (k == 32 || k == 33) return new Klopot("Plik gry jest w użyciu. Zamknij grę i spróbuj ponownie.");
		return new Klopot("Nie mogę zapisywać w tym folderze. Wybierz inny.");
	}

	// zwraca true, gdy wszystko jest na dysku; false po przerwaniu
	public bool Wykonaj()
	{
		var Brak = new List<Blok>[W.Pliki.Count];
		try
		{
			Parallel.For(0, W.Pliki.Count, new ParallelOptions { MaxDegreeOfParallelism = 4 }, i =>
			{
				var P = W.Pliki[i]; var B = Brak[i] = new List<Blok>();
				if (stop) return;
				if (P.Nazwa == Startowy && !File.Exists(Sciezka(P))) { for (int k = 0; k < P.Skroty.Length; ++k) B.Add(new Blok { P = P, Nr = k }); return; }      // powstanie na samym końcu
				Directory.CreateDirectory(Path.GetDirectoryName(Sciezka(P)));
				using (var F = new FileStream(Sciezka(P), FileMode.OpenOrCreate, FileAccess.ReadWrite, FileShare.Read, 1 << 16))
				using (var H = SHA1.Create())
				{
					var D = new byte[W.Blok]; long bylo = F.Length;
					for (int k = 0; k < P.Skroty.Length && !stop; ++k)
					{
						var b = new Blok { P = P, Nr = k }; int n = (int)Dlugosc(b);
						if (k * W.Blok + n > bylo || !Czytaj(F, k * W.Blok, D, n) || Skrot(H, D, n) != P.Skroty[k]) B.Add(b);
						Interlocked.Add(ref sprawdzono, n);
					}
					if (stop) return;
					if (B.Count > 1) Rzadki(F, true);
					if (F.Length != P.Rozmiar) F.SetLength(P.Rozmiar);
				}
			});
		}
		catch (AggregateException e) { throw Dysk(e.Flatten().InnerExceptions[0]); }
		if (stop) return false;
		// program startowy na końcu: dopóki go nie ma, nikt nie uruchomi połowy gry
		var Start = W.Pliki.FindIndex(p => p.Nazwa == Startowy);
		var Ostatnie = Brak[Start]; Brak[Start] = new List<Blok>();
		DoPobrania = Brak.Sum(l => l.Sum(b => Dlugosc(b))) + Ostatnie.Sum(b => Dlugosc(b));
		Sprawdza = false;
		if (!Partia(Brak.SelectMany(l => l))) return false;
		foreach (var l in Brak.Where(l => l.Count > 1)) try { using (var F = new FileStream(Sciezka(l[0].P), FileMode.Open, FileAccess.Write)) Rzadki(F, false); } catch { }
		return Partia(Ostatnie);
	}

	static bool Czytaj(Stream F, long od, byte[] D, int n)
	{
		F.Position = od;
		for (int j = 0; j < n;) { int r = F.Read(D, j, n - j); if (r <= 0) return false; j += r; }
		return true;
	}

	long Gdzie(Blok b) { return b.P.Poczatek + b.Nr * W.Blok; }

	bool Partia(IEnumerable<Blok> Bloki)
	{
		Ciag C = null;
		foreach (var b in Bloki)
		{
			if (C != null)
			{
				var o = C.Bloki[C.Bloki.Count - 1]; long przerwa = Gdzie(b) - Gdzie(o) - Dlugosc(o);
				if (C.Bloki.Count >= BlokowNaraz || przerwa > NajwiekszaPrzerwa || Gdzie(b) / W.Paczka != Gdzie(o) / W.Paczka) C = null;
			}
			if (C == null) { C = new Ciag(); Kolejka.AddLast(C); }
			C.Bloki.Add(b);
		}
		var T = Enumerable.Range(0, Math.Min(Watkow, Kolejka.Count)).Select(_ => new Thread(Praca) { IsBackground = true }).ToList();
		T.ForEach(t => t.Start()); T.ForEach(t => t.Join());
		if (powod != null) throw new Klopot(powod);
		return !stop;
	}

	void Praca()
	{
		using (var H = SHA1.Create())
			while (true)
			{
				Ciag C;
				lock (Kolejka)
				{
					while (Kolejka.Count == 0 && WToku > 0 && !stop) Monitor.Wait(Kolejka);
					if (stop || Kolejka.Count == 0) { Monitor.PulseAll(Kolejka); return; }
					C = Kolejka.First.Value; Kolejka.RemoveFirst(); ++WToku;
				}
				int bylo = C.Bloki.Count, czekaj = 0;
				try { Pobierz(C, H); }
				catch (Klopot e) { Zawiodlo(e.Message); }
				catch (Exception)
				{
					if (!stop)
					{
						C.Prob = C.Bloki.Count < bylo ? 1 : C.Prob + 1;      // liczą się tylko próby bez postępu
						if (C.Prob >= NajwiecejProb) Zawiodlo("Połączenie się urwało. Spróbuj ponownie: to, co już pobrane, zostaje.");
						else czekaj = 1000 * C.Prob;
					}
				}
				if (czekaj > 0) Thread.Sleep(czekaj);
				lock (Kolejka) { --WToku; if (!stop && C.Bloki.Count > 0) Kolejka.AddLast(C); Monitor.PulseAll(Kolejka); }
			}
	}

	void Zawiodlo(string t) { if (powod == null) powod = t; Przerwij(); }

	void Pobierz(Ciag C, SHA1 H)
	{
		long poz = Gdzie(C.Bloki[0]), pocz = poz / W.Paczka * W.Paczka; var Ost = C.Bloki[C.Bloki.Count - 1];
		var R = Zapytaj(string.Format("{0}download/v{1}/paczka_{2:00}.bin", Zrodlo, W.Wersja, poz / W.Paczka));
		R.AddRange(poz - pocz, Gdzie(Ost) + Dlugosc(Ost) - 1 - pocz);
		lock (Kolejka) { if (stop) return; Czynne.Add(R); }
		long liczone = 0;
		try
		{
			using (var O = (HttpWebResponse)R.GetResponse())
			using (var S = O.GetResponseStream())
			{
				if (O.StatusCode != HttpStatusCode.PartialContent) throw new IOException();
				var D = new byte[W.Blok];
				while (C.Bloki.Count > 0)
				{
					var b = C.Bloki[0]; int n = (int)Dlugosc(b);
					for (long pomin = Gdzie(b) - poz; pomin > 0;) { int r = S.Read(D, 0, (int)Math.Min(pomin, D.Length)); if (r <= 0) throw new IOException(); pomin -= r; }
					for (int j = 0; j < n;)
					{
						int r = S.Read(D, j, Math.Min(n - j, 1 << 17)); if (r <= 0 || stop) throw new IOException();
						j += r; liczone += r; Interlocked.Add(ref pobrano, r);
					}
					if (Skrot(H, D, n) != b.P.Skroty[b.Nr]) throw new IOException();
					try { using (var F = new FileStream(Sciezka(b.P), FileMode.OpenOrCreate, FileAccess.Write, FileShare.ReadWrite, 4096)) { if (F.Length != b.P.Rozmiar) F.SetLength(b.P.Rozmiar); F.Position = b.Nr * W.Blok; F.Write(D, 0, n); } }
					catch (Exception e) { throw Dysk(e); }
					liczone = 0; poz = Gdzie(b) + n; C.Bloki.RemoveAt(0);
				}
			}
		}
		finally { Interlocked.Add(ref pobrano, -liczone); lock (Kolejka) Czynne.Remove(R); }
	}
}
