// SPDX-License-Identifier: GPL-3.0-only
using System;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Globalization;

internal sealed class Trial {
    internal const string Header = "timestamp_utc,editor,scenario,mode,ready_ms,play_ms,ai_ms,total_ms,process_count,working_set_mib,samples";
    static readonly CultureInfo Inv = CultureInfo.InvariantCulture;
    readonly string editor, tag, mode, utc;
    long ready = -1, play = -1, ai = -1, last = 0, peakBytes;
    int peakCount, samples;

    internal int Step { get; private set; }
    internal bool Done { get { return Step == 5; } }

    internal static bool ValidTag(string tag) {
        return Regex.IsMatch(tag, @"\A[A-Za-z0-9][A-Za-z0-9._-]{0,47}\z");
    }

    internal Trial(string editor, string scenario, string mode) {
        if (!ValidTag(scenario)) throw new ArgumentException("Scénario incorrect");
        if (editor != "Roblox Studio" && editor != "Rustudio" && editor != "BloodStudio")
            throw new ArgumentException("Éditeur inconnu");
        this.editor = editor;
        this.tag = scenario;
        this.mode = mode;
        utc = DateTime.UtcNow.ToString("yyyy-MM-dd'T'HH:mm:ss.fff'Z'", Inv);
        switch (mode) {
            case "full": case "ready": Step = 0; break;
            case "play": Step = 2; break;
            case "ai": Step = 4; break;
            default: throw new ArgumentException("Mode inconnu");
        }
    }

    internal void Sample(int count, long bytes) {
        if (Done || count < 1 || bytes <= 0) return;
        peakBytes = Math.Max(peakBytes, bytes);
        peakCount = Math.Max(peakCount, count);
        samples++;
    }

    internal void Mark(long elapsed) {
        if (Done || elapsed < last) throw new InvalidOperationException("Marqueur invalide");
        long dt = elapsed - last;
        switch (Step) {
            case 0: ready = dt; break;
            case 2: play = dt; break;
            case 4: ai = dt; break;
        }
        last = elapsed;
        Step = mode == "full" ? Step + 1 : 5;
    }

    static string Number(long value) { return value < 0 ? "" : value.ToString(Inv); }

    internal string Row() {
        if (!Done) throw new InvalidOperationException("Essai incomplet");
        return String.Join(",", utc, editor, tag, mode, Number(ready), Number(play), Number(ai),
            Number(last), samples == 0 ? "" : Number(peakCount),
            samples == 0 ? "" : (peakBytes / 1048576.0).ToString("F2", Inv), Number(samples));
    }

    internal void Save(string path) {
        string row = Row();
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        var utf8 = new UTF8Encoding(false);
        using (var stream = new FileStream(path, FileMode.OpenOrCreate, FileAccess.ReadWrite, FileShare.Read)) {
            bool fresh = stream.Length == 0;
            if (!fresh) {
                using (var reader = new StreamReader(stream, utf8, true, 1024, true)) {
                    if (reader.ReadLine() != Header)
                        throw new InvalidDataException("Le fichier CSV existant a un format différent.");
                }
                stream.Seek(-1, SeekOrigin.End);
                if (stream.ReadByte() != 10)
                    throw new InvalidDataException("La dernière ligne du CSV est incomplète.");
            }
            using (var writer = new StreamWriter(stream, utf8)) {
                if (fresh) writer.WriteLine(Header);
                writer.WriteLine(row);
            }
        }
    }
}
